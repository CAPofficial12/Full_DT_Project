#include <Filter.h>

M7 P = {1e-4, 0   , 0  , 0  , 0  , 0  , 0,
          0  ,1e-4, 0  , 0  , 0  , 0  , 0,
          0  ,  0  ,1e-4, 0  , 0  , 0  , 0,
          0  ,  0  ,  0  ,1e-4, 0  , 0  , 0,
          0  ,  0  ,  0  ,  0  ,4e-6, 0  , 0,
          0  ,  0  ,  0  ,  0  ,  0  ,4e-6, 0,
          0  ,  0  ,  0  ,  0  ,  0  ,  0  ,4e-6
};
f G_REF;
f nisSum = 0; 
ll nisCount = 0;

float ax = 0.0f, ay = 0.0f, az = 0.0f, vx = 0.0f, vy = 0.0f, vz = 0.0f;
float gx = 0.0f, gy = 0.0f, gz = 0.0f, angle_x = 0.0f, angle_y = 0.0f, angle_z = 0.0f;


void Output(V7 C, vector<f> a, Angles b, Angles comp){
  for(ll i = 0; i < 14; i++){
    Serial.print(a[i], 6);
    Serial.print(", ");
  }

  for(ll i = 0; i < 7; i++){
    Serial.print(C(i), 6);
    Serial.print(", ");
  }
  Serial.print(b.roll,6);
  Serial.print(",");
  Serial.print(b.pitch,6);
  Serial.print(",");
  Serial.print(b.yaw,6);
  Serial.print(",");
  Serial.print(comp.roll,6);
  Serial.print(",");
  Serial.print(comp.pitch,6);
  Serial.print(",");
  Serial.println(comp.yaw,6);
}



V7 IMU_setup(){
    Serial.begin(115200);
    Wire.begin(14, 27);

    Serial.println("Adafruit MPU6050 test!");

    // Try to initialize!
    while (!mpu.begin()) {
        Serial.println("Failed to find MPU6050 chip");
    }
    Serial.println("MPU6050 Found!");

    //Sets IMU up
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ); 
    mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
    mpu.setGyroRange(MPU6050_RANGE_500_DEG);
    mpu.setFilterBandwidth(MPU6050_BAND_260_HZ);

    Serial.println("Accelerometer range set to += 8G");
    Serial.println("Gyro range set to +- 250 deg/s");
    Serial.println("Filter bandwidth set to 260Hz");

    Serial.println("Time,e.X_Vel,e.Y_Vel,e.Z_Vel,rAccel_X,rAccel_Y,rAccel_Z,e.X_Angle,e.Y_Angle,e.Z_Angle,rGyro_X,rGyro_Y,rGyro_Z,rTemp_C,E.qw,E.qx,E.qy,E.qz,E.bgx,E.bgy,E.bgz,EKF_Roll,EKF_Pitch,EKF_Yaw, Comp_Roll, Comp_Pitch, Comp_Yaw");
    vector<vector<f>> data;
    for (ll i = 0; i < 200; i++){
        data.push_back(data_collection());
    }

    V7 X = initial_readings(data);
    setReference(X);

    Angles a = update(X);
    Angles comp = Complementary_Filter();
    Output(X, data[199], a, comp);

    return X;
}

vector<f> data_collection(){

  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  vx += a.acceleration.x * interval;
  vy += a.acceleration.y * interval;
  vz += (a.acceleration.z - 9.81) * interval;

  angle_x += (g.gyro.x * 57.2958) * interval;
  angle_y += (g.gyro.y * 57.2958) * interval;
  angle_z += (g.gyro.z * 57.2958) * interval;
  
  vector<f> measurements = {
    micros() / 1000000.0f,
    vx,
    vy,
    vz,
    a.acceleration.x,
    a.acceleration.y,
    a.acceleration.z,
    angle_x,
    angle_y,
    angle_z,
    g.gyro.x,
    g.gyro.y,
    g.gyro.z,
    temp.temperature};
  return measurements;
}

void normaliseQuaternionAndCovariance(Quat& q, M7& P) {

    // Calculate the original quaternion magnitude
    f r = sqrt(q.w*q.w + q.x*q.x +
               q.y*q.y + q.z*q.z);

    // Prevent division by zero
    if (r < 1e-9f) return;

    // Normalise the quaternion
    q.normalize();

    // Construct the normalised quaternion vector
    BLA::Matrix<4,1> qn = {
        q.w, q.x, q.y, q.z
    };

    // Calculate the quaternion normalisation Jacobian
    BLA::Matrix<4,4> I4 = BLA::Eye<4,4>();

    BLA::Matrix<4,4> Jn =
        (I4 - qn * ~qn) * (1.0f/r);

    // Extend the Jacobian to the full 7-state system
    M7 J = BLA::Eye<7,7>();

    J.Submatrix<4,4>(0,0) = Jn;

    // Transform the covariance
    P = J * P * ~J;

    // Remove numerical asymmetry
    P = 0.5f * (P + ~P);
}


V7 initial_readings(vector<vector<f>>& data) {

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

    
    G_REF =  sqrt((~aMean * aMean)(0)); //Calculates the length of aMean to get the magnitude of a vector representing 1G        
    V3 an = aMean / G_REF; //Normalises the vector 


    f roll0  = atan2(an(1), an(2)); //Calculates roll
    f pitch0 = asin(constrain(-an(0), -1.0, 1.0)); //Calculate Pitch
    f cr = cos(roll0/2), sr = sin(roll0/2), cp = cos(pitch0/2), sp = sin(pitch0/2); //Calculates the half angle sin and cosinew because rotation is calculated by multiplying twice (qvq^-1)
    Quat q = {cr*cp, sr*cp, cr*sp, -sr*sp};   // Gives the current rotation qwaternion (assuming yaw = 0 becuase yaw cannot be caluclated from gravity)
    q.normalize(); //Normailse the rotation quaternions

    V7 X = {q.w, q.x, q.y, q.z, gMean(0), gMean(1), gMean(2)}; //Makes the 7 state Vector ()
    
    P = {1e-4, 0   , 0  , 0  , 0  , 0  , 0,
          0  ,1e-4, 0  , 0  , 0  , 0  , 0,
          0  ,  0  ,1e-4, 0  , 0  , 0  , 0,
          0  ,  0  ,  0  ,1e-4, 0  , 0  , 0,
          0  ,  0  ,  0  ,  0  ,4e-6, 0  , 0,
          0  ,  0  ,  0  ,  0  ,  0  ,4e-6, 0,
          0  ,  0  ,  0  ,  0  ,  0  ,  0  ,4e-6
    };
    return X;
}

V7 Filter(V7 X, f dt, vector<f>& data){

    // Measure's the filter's uncertaity with variance acrtoss the diagonal with 0s on all the other values becuase we do not know the relationship

    const M7 I = BLA::Eye<7, 7>(); //Creates an Identity Matrix

    if (data.size() < 14 || dt <= 0 || dt > DT_MAX) {    //Makes sure that there is enough data present in the row
        return X;
    }

        //Creates Matricies for accelereation measurement, gyroscopic measurement and bias-corrected gyrosopic values
    V3 acc = V3(data[AX_COL], data[AX_COL+1], data[AX_COL+2]);
    V3 gyr = V3(data[GX_COL], data[GX_COL+1], data[GX_COL+2]) * GYRO_TO_RAD;
    V3 w = gyr - X.Submatrix<3,1>(4,0); //3 Elemnts starting at 4
    Quat q = {X(0), X(1), X(2), X(3)};
    f q0 = q.w, q1 = q.x, q2 = q.y, q3 = q.z;   //Just initallising new variables for the quaternion values
    f h = dt / 2.0; //Half time step (just for efficiency sake becuase it comes up oftenly)

    // Jacobian measureing the change in colum j effect onto row i in one time step(same as normal jacobian f(i) -> j)
    // The jacobian comes from the equation q_new = q + h · q ⊗ (0, w) which is then expanded and differentated to get the Jacobian
    M7 F = { 1,      -w(0)*h, -w(1)*h, -w(2)*h,  q1*h,  q2*h,  q3*h,
         w(0)*h, 1,        w(2)*h, -w(1)*h, -q0*h,  q3*h, -q2*h,
         w(1)*h, -w(2)*h, 1,        w(0)*h, -q3*h, -q0*h,  q1*h,
         w(2)*h,  w(1)*h, -w(0)*h, 1,        q2*h, -q1*h, -q0*h,
         0,0,0,0, 1,0,0,
         0,0,0,0, 0,1,0,
         0,0,0,0, 0,0,1};

    // Sources of noise (3 gyro, 3 bias)for 7 states so G is a 7x6 matrix gryo does not affct bias and bias doesnt affect gyro nois so they are kept seperate
    M7x6 G = {0.5f * q1, 0.5f * q2, 0.5f * q3, 0,0,0,
        -0.5f * q0, 0.5f * q3,-0.5f * q2, 0,0,0,
        -0.5f * q3,-0.5f * q0, 0.5f * q1, 0,0,0,
         0.5f * q2,-0.5f * q1,-0.5f * q0, 0,0,0,
         0,0,0, 1,0,0,
         0,0,0, 0,1,0,
         0,0,0, 0,0,1};

    //Carries out Euler integration by usin the equation: q_new = q + h · q ⊗ (0, w)
    Quat Omega = {0, w(0), w(1), w(2)};
    Quat qd = q * Omega;
    q = q + qd * h;  //Calculates the orentation prediction
    q.normalize();

        //Save the new values
    q0 = q.w; q1 = q.x; q2 = q.y; q3 = q.z;
    X.Submatrix<4, 1>(0, 0) = BLA::Matrix<4,1>{q0, q1, q2, q3};

    // Qc is the strength of each noise source. Since the sources are independen, the matri is diagonal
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
         Qrate(k,k) = SCALE_ERR*SCALE_ERR * w(k)*w(k);
    }
        

    Qd += Gg * Qrate * ~Gg * dt * dt;    //This is calculates the noise from the rate error so it is multiplied by dt twice

    M7 Pp = F * P * ~F + Qd; // Calculates uncertainty the next step, by mutiplying by Euler Jacobian and adding the new noise covariance
    normaliseQuaternionAndCovariance(q, Pp);

    // Measurement
    f a_mag =  sqrt((~acc * acc)(0)); //Calcuates the overall acceleration

    if (a_mag < 1e-9) { // Makes sure that th acceleration is acceptable
        P=Pp;
        return X;
    }else{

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
        f s2  = R0 + R_LIN + K_DEV*dev*dev + K_W*((~w * w)(0));   // Cleans up the reading because centripital forces can mess un linear accelerraio readings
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
        
        //This updates the uncertainties 
        M7 IKH = I - K * H;
        P = IKH * Pp * ~IKH + K * R * ~K; //This is hewta is trying to be minimised, Jospeh form isued to accept any K value
        normaliseQuaternionAndCovariance(q, P);

        X.Submatrix<4, 1>(0,0) = BLA::Matrix<4, 1>{q0, q1, q2, q3};
        P = 0.5f * (P + ~P); //Remved asymettries

        nisSum += nis; nisCount++;
    }

    return X;
}

void setReference(const V7& X, bool levelReference) {
    setReference(fromState(X), levelReference);
}

void setReference(const Quat& q, bool levelReference) {
    f psi = headingRad(q);
    tiltRef_ = levelReference ? Quat{1, 0, 0, 0} : removeHeading(q, psi);
    psiPrev_ = psi;
    psiRel_  = 0.0f;
    ready_   = true;
}
// Call on EVERY filter output, in order: heading is unwrapped step by step.
// If no reference was set, the first call sets it.
Angles update(const V7& X) { 
    return update(fromState(X)); 
}

Angles update(const Quat& q) {
    if (!ready_) setReference(q);
    // Heading, unwrapped so it continues past +-180 degrees
    f psi = headingRad(q);
    f d = psi - psiPrev_;
    if (d >  PI_F) d -= 2.0f * PI_F;
    if (d < -PI_F) d += 2.0f * PI_F;
    psiRel_ += d;
    psiPrev_ = psi;
    // Tilt: rotation from the reference tilt to the current tilt, as a rotation
    // vector (axis * angle) about the board's own X and Y axes
    Quat r = conj(tiltRef_) * removeHeading(q, psi);
    if (r.w < 0) r = r * -1.0f;                       // shortest rotation
    f s = sqrtf(r.x * r.x + r.y * r.y + r.z * r.z);
    f k = (s < 1e-6f) ? 2.0f : 2.0f * atan2f(s, r.w) / s;
    return { r.x * k * RAD2DEG,              // yaw   (about X)
             r.y * k * RAD2DEG,              // roll  (about Y)
             psiRel_ * RAD2DEG };            // pitch (about Z)
}

Angles Complementary_Filter() {
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);
    f ax = a.acceleration.x, ay = a.acceleration.y, az = a.acceleration.z;
    f gx = g.gyro.x, gy = g.gyro.y, gz = g.gyro.z;

    float alpha = 0.98;

    float theta_accel = atan2(ay, ax);
    float theta_gx = gx * alpha + theta_accel * (1 - alpha);
  
    theta_accel = atan2(az, ay);
    float theta_gy = gy * alpha + theta_accel * (1 - alpha);

    theta_accel = atan2(az, ax);
    float theta_gz = gz * alpha + theta_accel * (1 - alpha);

    Angles angles = {theta_gx, theta_gy, theta_gz};
    return angles;
}