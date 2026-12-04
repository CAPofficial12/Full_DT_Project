#include <Kalman.h>

// Opens and saves data from CSV to program
vector<vector<f>> Open(const string& s) {
    ifstream file(s);
    vector<vector<f>> grid;
    string line;
    getline(file, line);
    while (getline(file, line)) {
        stringstream ss(line);
        string cell;
        vector<f> row;
        while (getline(ss, cell, ',')) {
            try { row.push_back(cell.empty() ? 0.0 : stod(cell)); }
            catch (...) { row.push_back(0.0); }
        }
        grid.push_back(row);
    }
    return grid;
}

int main() {

    //Makes sure that there is enough data in the file
    vector<vector<f>> data = Open("Measured File.csv");
    if (data.size() <= (size_t)N_INIT + 1) { 
        cerr << "Not enough data\n"; 
        return 1; 
    }

    //Initallises Acceleration and Gyroscopic mean to 0
    V3 aMean; aMean.Fill(0);
    V3 gMean; gMean.Fill(0);
    
    //Calcaulates Mean for the first N_INIT values to get inital estimate
    for (int i = 0; i < N_INIT; i++) {
        aMean += V3(data[i][AX_COL], data[i][AX_COL+1], data[i][AX_COL+2]);
        gMean += V3(data[i][GX_COL], data[i][GX_COL+1], data[i][GX_COL+2]);
    }
    aMean = aMean * (1.0f/N_INIT);
    gMean = gMean * (GYRO_TO_RAD/N_INIT);

    
    const f G_REF =  sqrt((~aMean * aMean)(0)); //Calculates the length of aMean to get the magnitude of a vector representing 1G        
    V3 an = aMean / G_REF; //Normalises the vector 


    f roll0  = atan2(an(1), an(2)); //Calculates roll
    f pitch0 = asin(constrain(-an(0), -1.0, 1.0)); //Calculate Pitch
    f cr = cos(roll0/2), sr = sin(roll0/2), cp = cos(pitch0/2), sp = sin(pitch0/2); //Calculates the half angle sin and cosinew because rotation is calculated by multiplying twice (qvq^-1)
    Quat q = {cr*cp, sr*cp, cr*sp, -sr*sp};   // Gives the current rotation qwaternion (assuming yaw = 0 becuase yaw cannot be caluclated from gravity)
    q.normalize(); //Normailse the rotation quaternions

    V3 h0 = { 2*(q.x*q.z - q.w*q.y),
        2*(q.w*q.x + q.y*q.z),
        q.w*q.w - q.x*q.x
            - q.y*q.y + q.z*q.z};

    V7 X = {q.w, q.x, q.y, q.z, gMean(0), gMean(1), gMean(2)}; //Makes the 7 state Vector ()

    // Measure's the filter's uncertaity with variance acrtoss the diagonal with 0s on all the other values becuase we do not know the relationship

    M7 P; P.Fill(0);
    float diagValues[7] = {1e-4, 1e-4, 1e-4, 1e-4, 4e-6, 4e-6, 4e-6};
    for (int i = 0; i < 7; i++) {
        P(i, i) = diagValues[i];
    }

    const M7 I = BLA::Eye<7, 7>(); //Creates an Identity Matrix


    // Opens the output file and creastes the columns for the data values
    ofstream file("EKF output.csv");
    file << "Step,Time,Roll,Pitch,Yaw,BiasX,BiasY,BiasZ,NIS,Roll_Acc,Pitch_Acc\n";

    f nisSum = 0; ll nisCount = 0; //Normalised Innovation Squared Values

    for (size_t i = N_INIT; i < data.size(); i++) { //Loops through the current data
        
        f dt = data[i][T_COL] - data[i-1][T_COL];   //Caluclates the time difference between measurements

        if (data[i].size() < 13 || dt <= 0 || dt > DT_MAX) {    //Makes sure that there is enough data present in the row
            continue;
        }

        //Creates Matricies for accelereation measurement, gyroscopic measurement and bias-corrected gyrosopic values
        V3 acc = V3(data[i][AX_COL], data[i][AX_COL+1], data[i][AX_COL+2]);
        V3 gyr = V3(data[i][GX_COL], data[i][GX_COL+1], data[i][GX_COL+2]) * GYRO_TO_RAD;
        V3 ω = gyr - X.Submatrix<3,1>(4,0); //3 Elemnts starting at 4

        f q0 = q.w, q1 = q.x, q2 = q.y, q3 = q.z;   //Just initallising new variables for the quaternion values
        f h = dt / 2.0; //Half time step (just for efficiency sake becuase it comes up oftenly)

        // Jacobian measureing the change in colum j effect onto row i in one time step (same as normal jacobian f(i) -> j)
        // The jacobian comes from the equation q_new = q + h · q ⊗ (0, w) which is then expanded and differentated to get the Jacobian
        M7 F = { 1,      -ω(0)*h, -ω(1)*h, -ω(2)*h,  q1*h,  q2*h,  q3*h,
             ω(0)*h, 1,        ω(2)*h, -ω(1)*h, -q0*h,  q3*h, -q2*h,
             ω(1)*h, -ω(2)*h, 1,        ω(0)*h, -q3*h, -q0*h,  q1*h,
             ω(2)*h,  ω(1)*h, -ω(0)*h, 1,        q2*h, -q1*h, -q0*h,
             0,0,0,0, 1,0,0,
             0,0,0,0, 0,1,0,
             0,0,0,0, 0,0,1};
        
        //Carries out Euler integration by usin the equation: q_new = q + h · q ⊗ (0, w)
        Quat Omega = {0, ω(0), ω(1), ω(2)};
        Quat qd = q * Omega;
        q = q + qd * h;  //Calculates the orentation prediction
        q.normalize();

        //Save the new values
        q0 = q.w; q1 = q.x; q2 = q.y; q3 = q.z;
        X.Submatrix<4, 1>(0, 0) = BLA::Matrix<4,1>{q0, q1, q2, q3};

        // Sources of noise (3 gyro, 3 bias)for 7 states so G is a 7x6 matrix gryo does not affct bias and bias doesnt affect gyro nois so they are kept seperate
        M7x6 G = {0.5f * q1, 0.5f * q2, 0.5f * q3, 0,0,0,
            -0.5f * q0, 0.5f * q3,-0.5f * q2, 0,0,0,
            -0.5f * q3,-0.5f * q0, 0.5f * q1, 0,0,0,
             0.5f * q2,-0.5f * q1,-0.5f * q0, 0,0,0,
             0,0,0, 1,0,0,
             0,0,0, 0,1,0,
             0,0,0, 0,0,1};

        // Qc os the strength of each noise source. Since the sources are independen, the matri is diagonal
        M6x6 Qc;
        Qc.Fill(0);

        for (int k = 0; k < 3; k++) {
            Qc(k,k) = QG[k]; 
            Qc(k+3,k+3) = QB[k] * QB_MULT; 
        }

        // This maps the noise strength onto the 7 state space by using sandwich form
        M7 Qd = G * Qc * ~G * dt;

        //Gg is the gyroscoping noise coupling
        M7x3 Gg = G.Submatrix<7,3>(0,0);
        M3 Qrate; Qrate.Fill(0);

        //The Qrate is diagonal because the axis are independednt, this makes the error scale with angular velocity
        for (int k = 0; k < 3; k++){
             Qrate(k,k) = SCALE_ERR*SCALE_ERR * ω(k)*ω(k);
        }
        

        Qd += Gg * Qrate * ~Gg * dt * dt;    //This is calculates the noise from the rate error so it is multiplied by dt twice

        M7 Pp = F * P * ~F + Qd; // Calculates uncertainty the next step, by mutiplying by Euler Jacobian and adding the new noise covariance

        // Measurement
        f a_mag =  sqrt((~acc * acc)(0)); //Calcuates the overall acceleration

        if (a_mag < 1e-9) { // Makes sure that th acceleration is acceptable
            P=Pp;
            continue;
        }

        V3 z = acc / a_mag; // Caluclates the normalised accelerations, giving the contribution of each axis

        // Calculates the Prediction of the acceleration if the orientation estimate is correct
        V3 hm = {2*(q1*q3 - q0*q2),
              2*(q0*q1 + q2*q3),
              q0*q0 - q1*q1 - q2*q2 + q3*q3};
        V3 residual = z - hm;   //Caclulates error (residual) from expected to truth

        //Jacobian of hm to show how each value would change for a change in the 7 state space
        M3x7 H = { -2*q2,  2*q3, -2*q0,  2*q1, 0,0,0,
              2*q1,  2*q0,  2*q3,  2*q2, 0,0,0,
              2*q0, -2*q1, -2*q2,  2*q3, 0,0,0};

        f dev = fabs(a_mag - G_REF) / G_REF;    //Calculates the magnitude from 1G (fabs is kust floating absoulutre value)
        f s2  = R0 + R_LIN + K_DEV*dev*dev + K_W*((~ω * ω)(0));   // Cleans up the reading because centripital forces can mess un linear accelerraio readings
        M3 R  = s2 * BLA::Eye<3, 3>();    //Calculates the expected noise variance of the accelerometer

        M3 S = H * Pp * ~H + R;  //Innovation covariance multiplied by the jacobian with tthe noise added to calculates how much the value could be off and adds the predicted accelerometer noise
        float nis = (~residual * BLA::Inverse(S) * residual)(0); //Should be around 3 as that is the number of measurements, it calculates the measuremnet error relative to uncertainty
        if (nis > NIS_LIMIT) {                 // soften instead of rejecting
            R *= nis / NIS_LIMIT;
            S = H * Pp * ~H + R;
        }

        M7x3 K = Pp * ~H * BLA::Inverse(S);    //Caclculates how much of the residual is caused by the model instead of the IMU by making a 7x3 matrix
        X += K * residual;  //Adds K * residual to the state space
        
        //Saves all of the values
        q = {X(0), X(1), X(2), X(3)};
        q.normalize();
        q0 = q.w; q1 = q.x; q2 = q.y; q3 = q.z;
        X.Submatrix<4, 1>(0,0) = BLA::Matrix<4, 1>{q0, q1, q2, q3};

        //This updates the uncertainties 
        M7 IKH = I - K * H;
        P = IKH * Pp * ~IKH + K * R * ~K; //This is hewta is trying to be minimised, Jospeh form isued to accept any K value
        P = 0.5f * (P + ~P); //Remved asymettries

        nisSum += nis; nisCount++;

        f Roll  = atan2(2*(q0*q1 + q2*q3), 1 - 2*(q1*q1 + q2*q2));
        f Pitch = asin(constrain(2*(q0*q2 - q3*q1), -1.0, 1.0));
        f Yaw   = atan2(2*(q0*q3 + q1*q2), 1 - 2*(q2*q2 + q3*q3));


        f roll_acc = atan2(acc(1), acc(2));

        f pitch_acc = atan2(
            -acc(0),
            sqrt(acc(1)*acc(1) + acc(2)*acc(2))
        );


        file << i << "," << data[i][T_COL] << ","
             << Roll*GYRO_TO_DEG << "," << Pitch*GYRO_TO_DEG << "," << Yaw*GYRO_TO_DEG << ","
             << X(4) << "," << X(5) << "," << X(6) << "," << nis << "," << roll_acc << "," << pitch_acc << "\n";
    }
    return 0;
}