
#include <Wire.h>

// ==========================================
// I2C CONFIGURATION
// ==========================================

#define SDA_PIN 21
#define SCL_PIN 22

void setup() {

  Serial.begin(115200);

  delay(1000);

  Serial.println();
  Serial.println("================================");
  Serial.println("       ESP32 I2C SCANNER");
  Serial.println("================================");

  Wire.begin(SDA_PIN, SCL_PIN);

  Serial.println("SDA : GPIO 21");
  Serial.println("SCL : GPIO 22");

  Serial.println("--------------------------------");
  Serial.println("Scanning I2C devices...");
  Serial.println("--------------------------------");
}

void loop() {

  byte error;
  int deviceCount = 0;

  Serial.println();
  Serial.println("Scanning...");

  for (byte address = 1; address < 127; address++) {

    Wire.beginTransmission(address);

    error = Wire.endTransmission();

    if (error == 0) {

      Serial.print("I2C device found at address 0x");

      if (address < 16) {
        Serial.print("0");
      }

      Serial.println(address, HEX);

      deviceCount++;
    }

    else if (error == 4) {

      Serial.print("Unknown error at 0x");
      Serial.println(address, HEX);
    }
  }

  Serial.println("--------------------------------");

  if (deviceCount == 0) {

    Serial.println("No I2C devices found!");

  } else {

    Serial.print("Total devices found: ");
    Serial.println(deviceCount);
  }

  Serial.println("================================");

  delay(3000);
}
