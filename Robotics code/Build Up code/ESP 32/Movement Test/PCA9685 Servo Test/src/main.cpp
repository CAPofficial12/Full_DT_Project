#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver();

#define US_MIN 500
#define US_MAX 2500
#define SERVO_FREQ 50

int angleToMicroseconds(int theta) {
  theta = constrain(theta, 0, 270);
  return map(theta, 0, 270, US_MIN, US_MAX);
}

void setup() {
  Serial.begin(115200);
  Serial.println("PCA9685 DS3218 Test Begin...");
  Wire.begin();
  pwm.begin();
  pwm.setOscillatorFrequency(27000000);
  pwm.setPWMFreq(SERVO_FREQ);
  delay(100);
}

void loop() {
  pwm.writeMicroseconds(15, angleToMicroseconds(0));
  pwm.writeMicroseconds(14, angleToMicroseconds(270-0));
  delay(1000);

  pwm.writeMicroseconds(15, angleToMicroseconds(270));
  pwm.writeMicroseconds(14, angleToMicroseconds(270-270));
  delay(2000);

  pwm.writeMicroseconds(15, angleToMicroseconds(0));
  pwm.writeMicroseconds(14, angleToMicroseconds(270-0));
  delay(1000);
}
