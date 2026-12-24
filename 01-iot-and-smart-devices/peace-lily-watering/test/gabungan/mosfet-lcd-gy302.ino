
#include <Arduino.h>
#include <Wire.h>
#include <BH1750.h>
#include <LiquidCrystal_I2C.h>

// ==============================
// PIN CONFIGURATION
// ==============================

#define SDA_PIN          21
#define SCL_PIN          22

#define RELAY_LED        16
#define MOSFET_LED_PIN   25

#define RELAY_ON         LOW
#define RELAY_OFF        HIGH

// ==============================
// LCD CONFIGURATION
// ==============================

#define LCD_ADDRESS      0x27
#define LCD_COLUMNS      16
#define LCD_ROWS         2

LiquidCrystal_I2C lcd(
  LCD_ADDRESS,
  LCD_COLUMNS,
  LCD_ROWS
);

// ==============================
// PWM CONFIGURATION
// ==============================

#define PWM_FREQ         1000
#define PWM_RESOLUTION   8
#define PWM_MAX          255

// ==============================
// TIMING
// ==============================

const unsigned long SENSOR_INTERVAL = 500;
const unsigned long FADE_INTERVAL   = 30;

// ==============================
// SENSOR
// ==============================

BH1750 lightMeter;

// ==============================
// VARIABLES
// ==============================

float lux = 0;

int currentBrightness = 0;
int targetBrightness = 0;

unsigned long lastSensorRead = 0;
unsigned long lastFadeUpdate = 0;

// ==============================
// BRIGHTNESS MAPPING
// ==============================

int calculateBrightness(float luxValue) {

  if (luxValue <= 50) {
    return 255;
  }

  if (luxValue <= 100) {
    return map((int)(luxValue * 10), 500, 1000, 255, 230);
  }

  if (luxValue <= 200) {
    return map((int)luxValue, 100, 200, 230, 191);
  }

  if (luxValue <= 300) {
    return map((int)luxValue, 200, 300, 191, 153);
  }

  if (luxValue <= 500) {
    return map((int)luxValue, 300, 500, 153, 102);
  }

  if (luxValue <= 750) {
    return map((int)luxValue, 500, 750, 102, 51);
  }

  if (luxValue <= 1000) {
    return map((int)luxValue, 750, 1000, 51, 0);
  }

  return 0;
}

// ==============================
// LCD UPDATE
// ==============================

void updateLCD() {

  int brightnessPercent =
    (currentBrightness * 100) / PWM_MAX;

  // BARIS 1: SYSTEM + MODE
  lcd.setCursor(0, 0);
  lcd.print("SMART FARM AUTO");

  // BARIS 2: LUX + BRIGHTNESS
  lcd.setCursor(0, 1);

  char lcdLine[17];

  snprintf(
    lcdLine,
    sizeof(lcdLine),
    "%4.0f Lux %3d%%",
    lux,
    brightnessPercent
  );

  lcd.print(lcdLine);

  // Bersihkan sisa karakter
  int lineLength = strlen(lcdLine);

  for (int i = lineLength; i < 16; i++) {
    lcd.print(" ");
  }
}

// ==============================
// SETUP
// ==============================

void setup() {

  Serial.begin(115200);

  Wire.begin(SDA_PIN, SCL_PIN);

  // LCD INITIALIZATION
  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("SMART FARM");
  lcd.setCursor(0, 1);
  lcd.print("Initializing...");

  // RELAY
  pinMode(RELAY_LED, OUTPUT);
  digitalWrite(RELAY_LED, RELAY_OFF);

  // MOSFET PWM
  bool pwmReady = ledcAttach(
    MOSFET_LED_PIN,
    PWM_FREQ,
    PWM_RESOLUTION
  );

  ledcWrite(MOSFET_LED_PIN, 0);

  if (!pwmReady) {

    Serial.println("ERROR: PWM initialization failed!");

    lcd.clear();
    lcd.print("PWM ERROR!");

    while (true) delay(1000);
  }

  // BH1750
  if (!lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE)) {

    Serial.println("ERROR: GY-302 tidak terdeteksi!");

    lcd.clear();
    lcd.print("GY-302 ERROR!");

    while (true) delay(1000);
  }

  // AKTIFKAN SUPPLY LED
  digitalWrite(RELAY_LED, RELAY_ON);

  delay(500);

  lcd.clear();

  Serial.println("\n==================================");
  Serial.println("    SMART FARM AUTO LIGHTING");
  Serial.println("==================================");
  Serial.println("BH1750       : OK");
  Serial.println("LCD 0x27     : OK");
  Serial.println("RELAY GPIO16 : ON");
  Serial.println("MOSFET GPIO25: READY");
  Serial.println("==================================");

  updateLCD();
}

// ==============================
// MAIN LOOP
// ==============================

void loop() {

  unsigned long now = millis();

  // --------------------------------
  // 1. READ LUX SENSOR
  // --------------------------------

  if (now - lastSensorRead >= SENSOR_INTERVAL) {

    lastSensorRead = now;

    float newLux = lightMeter.readLightLevel();

    if (newLux < 0) {
      Serial.println("ERROR: BH1750 read failed!");
      return;
    }

    lux = newLux;

    targetBrightness = calculateBrightness(lux);

    Serial.println("\n----------------------------------");
    Serial.printf("Light Intensity : %.2f lux\n", lux);

    Serial.printf(
      "Target Brightness : %d%%\n",
      (targetBrightness * 100) / PWM_MAX
    );
  }

  // --------------------------------
  // 2. SMOOTH BRIGHTNESS TRANSITION
  // --------------------------------

  if (now - lastFadeUpdate >= FADE_INTERVAL) {

    lastFadeUpdate = now;

    if (currentBrightness < targetBrightness) {

      currentBrightness += 5;

      if (currentBrightness > targetBrightness) {
        currentBrightness = targetBrightness;
      }

    } else if (currentBrightness > targetBrightness) {

      currentBrightness -= 5;

      if (currentBrightness < targetBrightness) {
        currentBrightness = targetBrightness;
      }
    }

    // APPLY PWM
    ledcWrite(MOSFET_LED_PIN, currentBrightness);

    // LIVE SERIAL MONITOR
    Serial.printf(
      "Current Brightness: %3d%% | PWM: %3d/%d | Target: %3d%%\n",
      (currentBrightness * 100) / PWM_MAX,
      currentBrightness,
      PWM_MAX,
      (targetBrightness * 100) / PWM_MAX
    );
  }

  // --------------------------------
  // 3. LCD UPDATE
  // --------------------------------

  static unsigned long lastLCDUpdate = 0;

  if (now - lastLCDUpdate >= 500) {

    lastLCDUpdate = now;

    updateLCD();
  }
}
