#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ==============================
// I2C CONFIGURATION
// ==============================

#define SDA_PIN       21
#define SCL_PIN       22
#define LCD_ADDRESS   0x27

LiquidCrystal_I2C lcd(LCD_ADDRESS, 16, 2);

// ==============================
// PIN CONFIGURATION
// ==============================

#define RELAY_LED       16
#define MOSFET_LED_PIN  25

#define RELAY_ON        LOW
#define RELAY_OFF       HIGH

// ==============================
// PWM CONFIGURATION
// ==============================

#define PWM_FREQ        1000
#define PWM_RESOLUTION  8
#define PWM_MAX         255

// ==============================
// VARIABLES
// ==============================

int brightness = 0;
int direction = 1;

int duty = 0;

unsigned long lastLCDUpdate = 0;

const unsigned long LCD_INTERVAL = 200;

// ==============================
// SETUP
// ==============================

void setup() {

  Serial.begin(115200);

  // I2C
  Wire.begin(SDA_PIN, SCL_PIN);

  // LCD
  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("SMART FARM");
  lcd.setCursor(0, 1);
  lcd.print("Initializing...");

  // Relay
  pinMode(RELAY_LED, OUTPUT);
  digitalWrite(RELAY_LED, RELAY_OFF);

  // MOSFET PWM
  bool pwmReady = ledcAttach(
    MOSFET_LED_PIN,
    PWM_FREQ,
    PWM_RESOLUTION
  );

  ledcWrite(MOSFET_LED_PIN, 0);

  Serial.println("\n================================");
  Serial.println(" SMART FARM LED PWM SYSTEM");
  Serial.println("================================");

  if (!pwmReady) {
    Serial.println("ERROR: PWM initialization failed!");

    lcd.clear();
    lcd.print("PWM ERROR!");

    while (true) delay(1000);
  }

  // Aktifkan supply LED
  digitalWrite(RELAY_LED, RELAY_ON);

  delay(1000);

  lcd.clear();

  Serial.println("LCD         : OK");
  Serial.println("RELAY       : ON");
  Serial.println("MOSFET PWM  : READY");
  Serial.println("SYSTEM      : RUNNING");
}

// ==============================
// MAIN LOOP
// ==============================

void loop() {

  // Hitung PWM
  duty = map(
    brightness,
    0,
    100,
    0,
    PWM_MAX
  );

  // Terapkan PWM
  ledcWrite(MOSFET_LED_PIN, duty);

  // ============================
  // SERIAL MONITOR
  // ============================

  Serial.printf(
    "Brightness: %3d%% | PWM: %3d/%d | Direction: %s\n",
    brightness,
    duty,
    PWM_MAX,
    direction == 1 ? "UP" : "DOWN"
  );

  // ============================
  // LCD UPDATE
  // ============================

  if (millis() - lastLCDUpdate >= LCD_INTERVAL) {

    lastLCDUpdate = millis();

    // Baris pertama
    lcd.setCursor(0, 0);
    lcd.print("LED Brightness  ");

    // Baris kedua
    char lcdBuffer[17];

    snprintf(
      lcdBuffer,
      sizeof(lcdBuffer),
      "%3d%% PWM:%3d %s",
      brightness,
      duty,
      direction == 1 ? "UP" : "DN"
    );

    lcd.setCursor(0, 1);
    lcd.print(lcdBuffer);
  }

  // ============================
  // BRIGHTNESS CONTROL
  // ============================

  brightness += direction;

  if (brightness >= 100) {
    brightness = 100;
    direction = -1;
  }

  if (brightness <= 0) {
    brightness = 0;
    direction = 1;
  }

  delay(100);
}
