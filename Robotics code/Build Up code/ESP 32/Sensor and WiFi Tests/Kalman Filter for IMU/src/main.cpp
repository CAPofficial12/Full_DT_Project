#include <Arduino.h>
#include <BasicLinearAlgebra.h>
using namespace BLA;

//Variables and Arrays
Matrix<3, 1, float> accel = {0.0f, 0.0f, 0.0f};
Matrix<3, 1, float> gyro = {0.0f, 0.0f, 0.0f};
float interval;

// put function declarations here:
int Complementary_Filter(int, int, int, int, int, int);

void setup() {
  float time = micros();
  // put your setup code here, to run once:

  interval = time - micros();
}

void loop() {
  // put your main code here, to run repeatedly:
}

// put function definitions here:
int Complementary_Filter(int ax, int ay, int az, int gx, int gy, int gz) {
  float alpha = 0.98;
  float theta_accel = atan2(ay, ax);
  float theta_gx = gy * alpha + theta_accel * (1 - alpha);
  return theta_gx;
}

