#ifndef FILTER_H
#define FILTER_H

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
using namespace std;
using V3 = BLA::Matrix<3,1, f>;
using M3 = BLA::Matrix<3,3, f>;
using V7 = BLA::Matrix<7,1, f>;
using M7 = BLA::Matrix<7,7, f>;
using M7x6 = BLA::Matrix<7,6, f>;
using M7x3 = BLA::Matrix<7,3, f>;
using M6x6 = BLA::Matrix<6,6, f>;
using M3x7 = BLA::Matrix<3,7, f>;

//Converting from Quaternion to Cardano Angles
struct Angles {
    f yaw;     // about forward X
    f roll;    // about left Y
    f pitch;   // about vertical Z
};

struct Quat {
    f w, x, y, z;

    void normalize() {
        f n = std::sqrt(w*w + x*x + y*y + z*z);
        if (n > 0.0) { 
            w /= n; 
            x /= n; 
            y /= n; 
            z /= n; 
        }
    }

    Quat operator*(const Quat& r) const {
        return {
            w*r.w - x*r.x - y*r.y - z*r.z,
            w*r.x + x*r.w + y*r.z - z*r.y,
            w*r.y - x*r.z + y*r.w + z*r.x,
            w*r.z + x*r.y - y*r.x + z*r.w
        };
    }

    Quat operator*(f r) const {
        return {
            w*r,
            x*r,
            y*r,
            z*r,
        };
    }

    Quat operator+(const Quat& r) const {
        return {
            w + r.w,
            x + r.x, 
            y + r.y,
            z + r.z, 
        };
    }
};

inline Quat conj(const Quat& q) {
    return {q.w, -q.x, -q.y, -q.z}; 
}

inline Quat fromState(const V7& X) {
    Quat q = {X(0), X(1), X(2), X(3)};
    q.normalize();
    return q;
}

inline f headingRad(const Quat& q) {
    return atan2f(2.0f * (q.w * q.z + q.x * q.y),
                1.0f - 2.0f * (q.y * q.y + q.z * q.z));
}

inline Quat removeHeading(const Quat& q, f psi) {
    Quat qh = {cosf(psi / 2.0f), 0.0f, 0.0f, sinf(psi / 2.0f)};
    Quat r = conj(qh) * q;
    r.normalize();
    return r;
}

const f    PI_F = 3.14159265358;
const int  T_COL = 0, AX_COL = 4, GX_COL = 10;
const f    GYRO_TO_RAD = 1.0;       // M_PI/180.0 if the CSV gyro is deg/s
const f    GYRO_TO_DEG = 180/PI;
const int  N_INIT = 150;            // robot must be STILL for the first ~2 s
const f    DT_MAX = 0.25;           // skip steps after dropped samples

// Paste the Python output here
const f QG[3] = {1.140232e-06, 5.143748e-07, 1.260859e-06};
const f QB[3] = {1.688069e-12, 7.694239e-15, 1.116544e-11};
const f R0    = 1.078841e-04;

// Tuning scalars (adjust using NIS)
const f QB_MULT   = 1.0;    // multiplies bias process noise
const f SCALE_ERR = 0.02;   // gyro scale/cross-axis error fraction (0.01-0.03)
const f R_LIN     = 1e-3;   // lateral-acceleration term, ~(a_rms/g)^2/3
const f K_DEV     = 5.0;    // weight on | |a|-g |/g
const f K_W       = 0.01;   // weight on |omega|^2 (centripetal / gyroscopic)
const f NIS_LIMIT = 7.81;   // chi-square, 3 dof, 95%

extern M7 P;
extern f G_REF;
extern f nisSum; 
extern ll nisCount; //Normalised Innovation Squared Values

extern Adafruit_MPU6050 mpu;
extern float interval;
extern float ax, ay, az, vx, vy, vz;
extern float gx, gy, gz, angle_x, angle_y, angle_z;

const f RAD2DEG = 57.29577951f;

extern Quat tiltRef_;
extern f    psiPrev_;
extern f    psiRel_ ;
extern bool ready_  ;
extern ll time_p, time_c;


V7 Filter(V7 X, f dt, vector<f>& data);
V7 initial_readings(vector<vector<f>>& data); 
void normaliseQuaternionAndCovariance(Quat& q, M7& P);
void setReference(const V7& X, bool levelReference = false);
void setReference(const Quat& q, bool levelReference = false);
Angles update(const V7& X);
Angles update(const Quat& q);
V7 IMU_setup();
Angles Complementary_Filter();
void Output(V7 C, vector<f> a, Angles b, Angles comp);
vector<f> data_collection();

#endif