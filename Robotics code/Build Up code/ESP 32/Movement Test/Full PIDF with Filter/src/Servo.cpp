#include <Servo.h>

void Servo_Setup() {
  Serial.begin(115200);
  Serial.println("PCA9685 DS3218 Test Begin...");
  Wire.begin(22,21);
  pwm.begin();
  pwm.setOscillatorFrequency(27000000);
  pwm.setPWMFreq(SERVO_FREQ);
  delay(100);
}

int angleToMicroseconds(int theta, int min_angle, int max_angle) {
  theta = constrain(theta, min_angle, max_angle);
  return map(theta, min_angle, max_angle, US_MIN, US_MAX);
}

void Top_Right(ll angle){
    pwm.writeMicroseconds(15, angleToMicroseconds(angle, -90, 90));
}

void Top_Left(ll angle){
    pwm.writeMicroseconds(15, angleToMicroseconds(-1*angle, -90, 90));
}

void Bottom_Right(ll angle){
    pwm.writeMicroseconds(15, angleToMicroseconds(angle, -135, 135));
}

void Bottom_Left(ll angle){
    pwm.writeMicroseconds(15, angleToMicroseconds(-1*angle, -135, 135));
}
