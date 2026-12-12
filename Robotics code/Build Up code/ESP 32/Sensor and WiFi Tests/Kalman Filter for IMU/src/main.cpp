#include <Arduino.h>
#include <Filter.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>

Adafruit_MPU6050 mpu;
float interval = 0;

Quat tiltRef_ = {1, 0, 0, 0};
f    psiPrev_ = 0.0f;
f    psiRel_  = 0.0f;
bool ready_   = false;
ll time_p, time_c;
V7 X;

void setup(void) {
  X = IMU_setup();
}

void loop() {
  time_c = micros();
  interval = (time_c - time_p) / 1000000.0;
  time_p = time_c;

  vector<f> reading = data_collection();
  X = Filter(X, interval, reading);
  Angles an = update(X);
  Angles comp = Complementary_Filter();
  Output(X, reading, an, comp);
}