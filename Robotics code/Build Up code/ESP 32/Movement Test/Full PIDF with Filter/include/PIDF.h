#ifndef PIDF_H

#include <BasicLinearAlgebra.h>
#include <cmath>
#include <string>
#include <vector>
#include <iostream>
#include <sstream>
#include <fstream>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

using f  = float;
using ll = long long;

inline f time_c = 0, time_p = 0;
inline f LastError = 0;
inline f integral_tilt = 0, integral_position = 0;

inline f Kp_tilt = 1.0;
inline f Ki_tilt = 1.0;
inline f Kd_tilt = 1.0;
inline f Kf_tilt = 1.0;

inline f Kp_position = 1.0;
inline f Ki_position = 1.0;
inline f Kd_position = 1.0;
inline f Kf_position = 1.0;

float Balancing_Loop(f target, f state);
float Position_Loop(f target, f state);
float PIDF_Loop(f target, f state, f integral, f Kp, f Kd, f Ki, f Kf);

#endif