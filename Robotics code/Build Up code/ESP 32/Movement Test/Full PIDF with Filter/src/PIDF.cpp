#include <PIDF.h>

float Balancing_Loop(f target, f state){
    time_c = micros();
    f dt = time_c - time_p;
    time_p = time_c;

    f error = target - state;
    f derivative = error / dt;
    integral_tilt += error * dt; 
    
    f output = Kp_tilt * error + Ki_tilt * integral_tilt + Kd_tilt * derivative + Kf_tilt;
    LastError = error;

    return output;
}

float Position_Loop(f target, f state){
    time_c = micros();
    f dt = time_c - time_p;
    time_p = time_c;

    f error = target - state;
    f derivative = error / dt;
    integral_position += error * dt; 
    
    f output = Kp_position * error + Ki_position * integral_position + Kd_position * derivative + Kf_position;
    LastError = error;
    
    return output;
}

float PIDF_Loop(f target, f state, f integral, f Kp, f Kd, f Ki, f Kf){
    time_c = micros();
    f dt = time_c - time_p;
    time_p = time_c;

    f error = target - state;
    f derivative = error / dt;
    integral += error * dt; 
    
    f output = Kp * error + Ki * integral + Kd * derivative + Kf;
    LastError = error;
    
    return output;
}
