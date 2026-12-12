#include <Arduino.h>
#include <IMU.h>
#include <PIDF.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>

Adafruit_MPU6050 mpu;
float interval = 0;
float ax = 0, ay = 0, az = 0, vx = 0, vy = 0, vz = 0;
float gx = 0, gy = 0, gz = 0, angle_x = 0, angle_y = 0, angle_z = 0;

Quat tiltRef_ = {1, 0, 0, 0};
f    psiPrev_ = 0.0f;
f    psiRel_  = 0.0f;
bool ready_   = false;

unsigned long time_p, time_c;
V7 X;

vector<f> data_collection();
void Output(V7 C, vector<f> a, Angles b);

void setup(void) {
  IMU_set
}

void loop() {
  time_c = micros();
  interval = (time_c - time_p) / 1000000.0;
  time_p = time_c;

  vector<f> reading = data_collection();
  X = Filter(X, interval, reading);
  Angles an = update(X);
  
  
}

void Output(V7 C, vector<f> a, Angles b){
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
  Serial.println(b.yaw,6);
}
