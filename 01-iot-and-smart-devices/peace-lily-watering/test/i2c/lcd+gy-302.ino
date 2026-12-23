
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <BH1750.h>

// I2C ESP32
#define SDA_PIN 21
#define SCL_PIN 22

// Alamat I2C
#define LCD_ADDRESS 0x27

LiquidCrystal_I2C lcd(LCD_ADDRESS, 16, 2);
BH1750 lightMeter;

void setup() {
  Serial.begin(115200);

  Wire.begin(SDA_PIN, SCL_PIN);

  // Inisialisasi LCD
  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("ESP32 I2C TEST");
  lcd.setCursor(0, 1);
  lcd.print("Initializing...");
  
  // Inisialisasi GY-302
  if (lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE)) {
    Serial.println("GY-302: OK");
  } else {
    Serial.println("GY-302: ERROR");
    lcd.clear();
    lcd.print("GY-302 ERROR!");
    while (true) {
      delay(1000);
    }
  }

  delay(2000);
  lcd.clear();

  Serial.println("LCD  : 0x27");
  Serial.println("GY302: 0x23");
  Serial.println("--------------------");
}

void loop() {
  float lux = lightMeter.readLightLevel();

  // Serial Monitor
  Serial.print("Light Intensity: ");
  Serial.print(lux);
  Serial.println(" lux");

  // LCD baris pertama
  lcd.setCursor(0, 0);
  lcd.print("LIGHT SENSOR    ");

  // LCD baris kedua
  lcd.setCursor(0, 1);
  lcd.print("Lux: ");

  if (lux >= 10000) {
    lcd.print("OVER RANGE");
  } else {
    lcd.print(lux, 1);
    lcd.print(" lux   ");
  }

  delay(1000);
}
