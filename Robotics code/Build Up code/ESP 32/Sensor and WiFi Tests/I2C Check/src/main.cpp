#include <Arduino.h>
#include <Wire.h>

void setup() {
  Serial.begin(115200);
  delay(1000);
  Wire.begin(21, 22);
  Serial.println("\nScanning I2C bus...");
}

void loop() {
  byte error, address;
  bool found = false;

  for (address = 1; address < 127; address++) {
    Wire.beginTransmission(address);
    error = Wire.endTransmission();

    if (error == 0) {
      found = true;
      Serial.print("Device found at address 0x");
      Serial.println(address, HEX);

      // Read WHO_AM_I register (0x75)
      Wire.beginTransmission(address);
      Wire.write(0x75);
      Wire.endTransmission(false);
      Wire.requestFrom(address, (uint8_t)1);
      if (Wire.available()) {
        byte whoAmI = Wire.read();
        Serial.print("WHO_AM_I register: 0x");
        Serial.println(whoAmI, HEX);
      }
    }
  }

  if (!found) {
    Serial.println("No I2C devices found. Check SDA/SCL wiring.");
  }
  delay(2000);
}
