#ifndef KALMAN_H
#define KALMAN_H

#include <BasicLinearAlgebra.h>
#include <cmath>
#include <string>
#include <vector>
#include <iostream>
#include <sstream>
#include <fstream>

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

const f    PI_F = 3.14159265358;
const int  T_COL = 0, AX_COL = 4, GX_COL = 10;
const f    GYRO_TO_RAD = 1.0;       // M_PI/180.0 if the CSV gyro is deg/s
const f    GYRO_TO_DEG = 180/PI;
const int  N_INIT = 150;            // robot must be STILL for the first ~2 s
const f    DT_MAX = 0.25;           // skip steps after dropped samples

// Paste the Python output here
const f QG[3] = {3.113216e-07, 4.812177e-08, 4.058982e-07};
const f QB[3] = {1.000000e-13, 2.225717e-10, 9.690053e-10};
const f R0    = 2.359467e-05;

// Tuning scalars (adjust using NIS)
const f QB_MULT   = 1.0;    // multiplies bias process noise
const f SCALE_ERR = 0.02;   // gyro scale/cross-axis error fraction (0.01-0.03)
const f R_LIN     = 1e-3;   // lateral-acceleration term, ~(a_rms/g)^2/3
const f K_DEV     = 5.0;    // weight on | |a|-g |/g
const f K_W       = 0.01;   // weight on |omega|^2 (centripetal / gyroscopic)
const f NIS_LIMIT = 7.81;   // chi-square, 3 dof, 95%

M7 P = {1e-4, 0   , 0  , 0  , 0  , 0  , 0,
          0  ,1e-4, 0  , 0  , 0  , 0  , 0,
          0  ,  0  ,1e-4, 0  , 0  , 0  , 0,
          0  ,  0  ,  0  ,1e-4, 0  , 0  , 0,
          0  ,  0  ,  0  ,  0  ,4e-6, 0  , 0,
          0  ,  0  ,  0  ,  0  ,  0  ,4e-6, 0,
          0  ,  0  ,  0  ,  0  ,  0  ,  0  ,4e-6
};
f G_REF;
f nisSum = 0; ll nisCount = 0; //Normalised Innovation Squared Values


vector<vector<f>> Open(const string& s);
#endif