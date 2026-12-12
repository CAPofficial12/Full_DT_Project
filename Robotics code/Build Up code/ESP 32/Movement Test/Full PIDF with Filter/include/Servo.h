#ifndef SERVO_H
#define SERVO_H

using ll = long long int;

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver();

#define US_MIN 500
#define US_MAX 2500
#define SERVO_FREQ 50

#endif