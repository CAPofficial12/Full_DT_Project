#include <Arduino.h>
#include <ESP32Servo.h>
#include <esp_timer.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>

using f = float;

//Setting up IMU
Adafruit_MPU6050 mpu;
struct Measurements {f ax; f ay; f az; f gx; f gy; f gz;};
f time_p, time_c, interval;
f ax, ay, az;
f gx, gy, gz;

// Setting Up Servos
Servo BottomLeft;
Servo BottomRight;
Servo TopLeft;
Servo TopRight;

const int BottomLeftPin = 23;
const int BottomRightPin = 22;
const int TopLeftPin = 21;
const int TopRightPin = 20;

//Setting up motors
#define enA 1
#define enB 2
#define in1 3
#define in2 4
#define in3 5
#define in4 6

//Set up PIDF
unsigned long start = 0;
f lastError = 0;

f Kp = 0;
f Ki = 0;
f Kd = 0;
f Kf = 0;
f integral = 0;

//Forward decalertion of functions
void Platform(int angle);
void Top(int angle);
f PIDF(int target, int current);
int IMU_TILT();
void motors(int PWM);
void gyro_setup();

void setup() {
  gyro_setup();

  // Sets up timers
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);


  //Sets up Servo frequency
  BottomLeft.setPeriodHertz(50);
  BottomRight.setPeriodHertz(50);
  TopLeft.setPeriodHertz(50);
  TopRight.setPeriodHertz(50);

  //Attaches Servos to their repective mins and configures frequency
  BottomLeft.attach(BottomLeftPin, 500, 2500);
  BottomRight.attach(BottomRightPin, 500, 2500); 
  TopLeft.attach(TopLeftPin, 500, 2500);
  TopRight.attach(TopRightPin, 500, 2500); 

  ledcSetup(enA,1000,8);
  ledcSetup(enB,1000,8);

  //Setup Motor intial direction
  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);
  pinMode(in3, OUTPUT);
  pinMode(in4, OUTPUT);
  
  digitalWrite(in1, LOW);
  digitalWrite(in2, HIGH);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
  
  start = micros();
}

void loop() {
  Platform(45); // TODO: Test which angles work best
  Top(90);

  Measurements tilt = recording();
  f power = PIDF(0.0f, tilt.gz);
  motors(power);
}

void Platform(int angle){
  BottomLeft.write(angle);
  BottomRight.write(180 - angle);
}

void Top(int angle){
  TopLeft.write(angle);
  TopRight.write(180 - angle);
}

f PIDF(f target, f current){
  f dt = (micros() - start)/1000000.0;
  dt = max(dt, 1e-7f);
  
  f error = target - current;

  f derivative = (error - lastError) / dt;

  integral += error *dt;
  integral = max(min(integral, 5.0f), -5.0f);

  f output = Kp * error + Ki * integral + Kd * derivative + Kf;
  lastError = error;
  start = micros();

  return output;
}

Measurements recording(){
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);
  Measurements values = {a.acceleration.x, a.acceleration.y, a.acceleration.z, g.gyro.x, g.gyro.y, g.gyro.z};
  return values;
}

void motors(f PWM){

  //Caps PWM at 1
  PWM = constrain(PWM, -1.0f, 1.0f);
  PWM *= 255;

  //Control Motor Direction
  if(PWM > 0){
    digitalWrite(in1, LOW);
    digitalWrite(in2, HIGH);
    digitalWrite(in3, LOW);
    digitalWrite(in4, HIGH);
  } else if (PWM < 0){
      digitalWrite(in1, HIGH);
      digitalWrite(in2, LOW);
      digitalWrite(in3, HIGH);
      digitalWrite(in4, LOW);
  } else{
    digitalWrite(in1, LOW);
    digitalWrite(in2, LOW);
    digitalWrite(in3, LOW);
    digitalWrite(in4, LOW);
  }

  //Sets motor speed to TT motors
  ledcWrite(enA, abs(PWM));
  ledcWrite(enB, abs(PWM));
}

void gyro_setup(){
  Serial.begin(115200);
  Wire.begin(14, 27);


  Serial.println("Adafruit MPU6050 test!");

  // Try to initialize!
  while (!mpu.begin()) {
    Serial.println("Failed to find MPU6050 chip");
  }

  Serial.println("MPU6050 Found!");

  //Sets the ccelerometer Range
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);

  //Checks what the range is set to
  Serial.print("Accelerometer range set to: ");
  switch (mpu.getAccelerometerRange()) {
    case MPU6050_RANGE_2_G:
      Serial.println("+-2G");
      break;
    case MPU6050_RANGE_4_G:
      Serial.println("+-4G");
      break;
    case MPU6050_RANGE_8_G:
      Serial.println("+-8G");
      break;
    case MPU6050_RANGE_16_G:
      Serial.println("+-16G");
      break;
  }

  //Sets Gyro range
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);

  //Checks what the gyro range is
  Serial.print("Gyro range set to: ");
  switch (mpu.getGyroRange()) {
    case MPU6050_RANGE_250_DEG:
      Serial.println("+- 250 deg/s");
      break;
    case MPU6050_RANGE_500_DEG:
      Serial.println("+- 500 deg/s");
      break;
    case MPU6050_RANGE_1000_DEG:
      Serial.println("+- 1000 deg/s");
      break;
    case MPU6050_RANGE_2000_DEG:
      Serial.println("+- 2000 deg/s");
      break;
  }

  //Sets filter
  mpu.setFilterBandwidth(MPU6050_BAND_260_HZ);

  //Check Filter bandwidth
  Serial.print("Filter bandwidth set to: ");
  switch (mpu.getFilterBandwidth()) {
  case MPU6050_BAND_260_HZ:
    Serial.println("260 Hz");
    break;
  case MPU6050_BAND_184_HZ:
    Serial.println("184 Hz");
    break;
  case MPU6050_BAND_94_HZ:
    Serial.println("94 Hz");
    break;
  case MPU6050_BAND_44_HZ:
    Serial.println("44 Hz");
    break;
  case MPU6050_BAND_21_HZ:
    Serial.println("21 Hz");
    break;
  case MPU6050_BAND_10_HZ:
    Serial.println("10 Hz");
    break;
  case MPU6050_BAND_5_HZ:
    Serial.println("5 Hz");
    break;
  }

  Serial.println("");
  interval = 0;
}