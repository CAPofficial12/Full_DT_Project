#include <Arduino.h>
#include <Adafruit_MPU6050.h>
#include <Wire.h>

Adafruit_MPU6050 mpu;

unsigned long time_p = 0;
float vx = 0, vy = 0, vz = 0;
float angle_x = 0, angle_y = 0, angle_z = 0;

void setup(void) {
  Serial.begin(115200);
  delay(1000); // Gives Serial Monitor time to connect after ESP32 reset
  Wire.begin(25, 26);

  while (!mpu.begin()) {
    Serial.println("WAITING FOR MPU6050...");
    delay(500);
  }

  Serial.println("Time_s,X_Vel,Y_Vel,Z_Vel,Accel_X,Accel_Y,Accel_Z,X_Angle,Y_Angle,Z_Angle,Gyro_X,Gyro_Y,Gyro_Z,Temp_C");
  time_p = micros();
}

void loop() {
  unsigned long time_c = micros();
  float interval = (time_c - time_p) / 1000000.0;
  time_p = time_c;

  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  vx += a.acceleration.x * interval;
  vy += a.acceleration.y * interval;
  vz += (a.acceleration.z - 9.81) * interval;

  angle_x += (g.gyro.x * 57.2958) * interval;
  angle_y += (g.gyro.y * 57.2958) * interval;
  angle_z += (g.gyro.z * 57.2958) * interval;

  Serial.print((double)time_c / 1000000.0, 4); Serial.print(",");
  Serial.print(vx); Serial.print(",");
  Serial.print(vy); Serial.print(",");
  Serial.print(vz); Serial.print(",");
  Serial.print(a.acceleration.x); Serial.print(",");
  Serial.print(a.acceleration.y); Serial.print(",");
  Serial.print(a.acceleration.z); Serial.print(",");
  Serial.print(angle_x); Serial.print(",");
  Serial.print(angle_y); Serial.print(",");
  Serial.print(angle_z); Serial.print(",");
  Serial.print(g.gyro.x); Serial.print(",");
  Serial.print(g.gyro.y); Serial.print(",");
  Serial.print(g.gyro.z); Serial.print(",");
  Serial.println(temp.temperature);

  delay(10);
}
