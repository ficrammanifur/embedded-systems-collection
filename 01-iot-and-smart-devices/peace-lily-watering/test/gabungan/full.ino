// =====================================================================
// SMART FARM - INTEGRATED SYSTEM
// ESP32 + BH1750 + LCD I2C + Soil Moisture + Water Level + DHT22 + Relay
// =====================================================================
// PIN MAP:
//   I2C SDA          : GPIO 21
//   I2C SCL          : GPIO 22
//   LCD I2C          : 0x27 (16x2)
//   BH1750           : I2C (0x23)
//   MOSFET LED       : GPIO 25 (PWM)
//   Relay LED Strip  : GPIO 16
//   Relay Pump 1     : GPIO 27 (Aquarium -> Flowers)
//   Relay Pump 2     : GPIO 26 (Plant Tank -> Aquarium)
//   Relay Fan        : GPIO 17
//   Soil Moisture    : GPIO 34 (ADC1)
//   Water Level      : GPIO 35 (ADC1)
//   DHT22            : GPIO 4
// =====================================================================

#include <Arduino.h>
#include <Wire.h>
#include <BH1750.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

// ==============================
// PIN CONFIGURATION
// ==============================

#define SDA_PIN          21
#define SCL_PIN          22

#define MOSFET_LED_PIN   25

#define RELAY_LED        16
#define RELAY_PUMP_1     27
#define RELAY_PUMP_2     26
#define RELAY_FAN        17

#define RELAY_ON         LOW
#define RELAY_OFF        HIGH

#define SOIL_PIN         34
#define WATER_PIN        35
#define DHT_PIN          4
#define DHT_TYPE         DHT22

// ==============================
// LCD CONFIGURATION
// ==============================

#define LCD_ADDRESS      0x27
#define LCD_COLUMNS      16
#define LCD_ROWS         2

LiquidCrystal_I2C lcd(LCD_ADDRESS, LCD_COLUMNS, LCD_ROWS);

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
const unsigned long LCD_INTERVAL    = 500;
const unsigned long DHT_INTERVAL    = 2000;

// ==============================
// SENSOR OBJECTS
// ==============================

BH1750 lightMeter;
DHT dht(DHT_PIN, DHT_TYPE);

// ==============================
// SOIL MOISTURE CALIBRATION
// ==============================

#define VOLT_DRY  2.453
#define VOLT_WET  1.440
#define DRY_LIMIT  2.40
#define WET_LIMIT  1.60

// ==============================
// WATER LEVEL CALIBRATION
// ==============================

#define ADC_MAX  4095.0
#define ADC_VREF 3.3
#define SAMPLE_COUNT 20

const float waterVoltageTable[] = {
  0.000, 1.088, 1.318, 1.380, 1.608
};

const float waterPercentTable[] = {
  0, 25, 50, 75, 100
};

const int CALIBRATION_POINTS = 5;

#define WATER_LOW_LIMIT  20.0
#define WATER_HIGH_LIMIT 80.0

// ==============================
// VARIABLES
// ==============================

float lux = 0;
int currentBrightness = 0;
int targetBrightness = 0;

float soilVoltage = 0;
float soilMoisture = 0;
String soilStatus = "N/A";

float waterVoltage = 0;
float waterLevel = 0;
String waterStatus = "N/A";

float temperature = 0;
float humidity = 0;

unsigned long lastSensorRead = 0;
unsigned long lastFadeUpdate = 0;
unsigned long lastLCDUpdate = 0;
unsigned long lastDHTRead   = 0;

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
// SOIL MOISTURE FUNCTIONS
// ==============================

void readSoilMoisture() {

  int adcValue = analogRead(SOIL_PIN);

  soilVoltage = (adcValue / 4095.0) * 3.3;

  soilMoisture = ((VOLT_DRY - soilVoltage) /
                  (VOLT_DRY - VOLT_WET)) * 100.0;

  soilMoisture = constrain(soilMoisture, 0, 100);

  if (soilVoltage >= DRY_LIMIT) {
    soilStatus = "KERING";
  }
  else if (soilVoltage <= WET_LIMIT) {
    soilStatus = "BASAH";
  }
  else {
    soilStatus = "NORMAL";
  }
}

// ==============================
// WATER LEVEL FUNCTIONS
// ==============================

int bacaADCWater() {

  long total = 0;

  for (int i = 0; i < SAMPLE_COUNT; i++) {
    total += analogRead(WATER_PIN);
    delay(5);
  }

  return total / SAMPLE_COUNT;
}

float adcToVoltage(int adc) {
  return (adc / ADC_MAX) * ADC_VREF;
}

float hitungWaterLevel(float voltage) {

  if (voltage <= waterVoltageTable[0]) {
    return 0;
  }

  if (voltage >= waterVoltageTable[CALIBRATION_POINTS - 1]) {
    return 100;
  }

  for (int i = 0; i < CALIBRATION_POINTS - 1; i++) {

    if (voltage >= waterVoltageTable[i] &&
        voltage <= waterVoltageTable[i + 1]) {

      float percent =
        waterPercentTable[i] +
        (voltage - waterVoltageTable[i]) *
        (waterPercentTable[i + 1] - waterPercentTable[i]) /
        (waterVoltageTable[i + 1] - waterVoltageTable[i]);

      return percent;
    }
  }

  return 0;
}

String statusWater(float percent) {

  if (percent <= 0.1) {
    return "KOSONG";
  }
  else if (percent <= WATER_LOW_LIMIT) {
    return "RENDAH";
  }
  else if (percent >= WATER_HIGH_LIMIT) {
    return "PENUH";
  }
  else {
    return "NORMAL";
  }
}

void readWaterLevel() {

  int adcValue = bacaADCWater();
  waterVoltage = adcToVoltage(adcValue);
  waterLevel = hitungWaterLevel(waterVoltage);
  waterStatus = statusWater(waterLevel);
}

// ==============================
// DHT22 FUNCTIONS
// ==============================

void readDHT() {

  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (isnan(h) || isnan(t)) {
    Serial.println("ERROR: Gagal membaca DHT22!");
    return;
  }

  humidity = h;
  temperature = t;
}

// ==============================
// LCD UPDATE
// ==============================

void updateLCD() {

  int brightnessPercent = (currentBrightness * 100) / PWM_MAX;

  // Baris 1: Lux + Brightness
  lcd.setCursor(0, 0);
  char line1[17];
  snprintf(line1, sizeof(line1), "L:%4.0f B:%3d%%", lux, brightnessPercent);
  lcd.print(line1);
  for (int i = strlen(line1); i < 16; i++) lcd.print(" ");

  // Baris 2: Soil + Water
  lcd.setCursor(0, 1);
  char line2[17];
  snprintf(line2, sizeof(line2), "S:%3.0f%% W:%3.0f%%", soilMoisture, waterLevel);
  lcd.print(line2);
  for (int i = strlen(line2); i < 16; i++) lcd.print(" ");
}

// ==============================
// SETUP
// ==============================

void setup() {

  Serial.begin(115200);

  Wire.begin(SDA_PIN, SCL_PIN);

  // LCD INIT
  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("SMART FARM");
  lcd.setCursor(0, 1);
  lcd.print("Initializing...");

  // RELAY INIT
  pinMode(RELAY_LED, OUTPUT);
  pinMode(RELAY_PUMP_1, OUTPUT);
  pinMode(RELAY_PUMP_2, OUTPUT);
  pinMode(RELAY_FAN, OUTPUT);

  digitalWrite(RELAY_LED, RELAY_OFF);
  digitalWrite(RELAY_PUMP_1, RELAY_OFF);
  digitalWrite(RELAY_PUMP_2, RELAY_OFF);
  digitalWrite(RELAY_FAN, RELAY_OFF);

  // MOSFET PWM
  bool pwmReady = ledcAttach(MOSFET_LED_PIN, PWM_FREQ, PWM_RESOLUTION);
  ledcWrite(MOSFET_LED_PIN, 0);

  if (!pwmReady) {
    Serial.println("ERROR: PWM initialization failed!");
    lcd.clear();
    lcd.print("PWM ERROR!");
    while (true) delay(1000);
  }

  // ADC CONFIG
  analogReadResolution(12);
  analogSetPinAttenuation(SOIL_PIN, ADC_11db);
  analogSetPinAttenuation(WATER_PIN, ADC_11db);

  // BH1750
  if (!lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE)) {
    Serial.println("ERROR: GY-302 tidak terdeteksi!");
    lcd.clear();
    lcd.print("GY-302 ERROR!");
    while (true) delay(1000);
  }

  // DHT22
  dht.begin();

  // Aktifkan supply LED
  digitalWrite(RELAY_LED, RELAY_ON);

  delay(500);
  lcd.clear();

  Serial.println("\n==================================");
  Serial.println("    SMART FARM INTEGRATED SYSTEM");
  Serial.println("==================================");
  Serial.println("BH1750       : OK");
  Serial.println("LCD 0x27     : OK");
  Serial.println("DHT22 GPIO4  : OK");
  Serial.println("SOIL GPIO34  : OK");
  Serial.println("WATER GPIO35 : OK");
  Serial.println("RELAY LED16  : ON");
  Serial.println("MOSFET GPIO25: READY");
  Serial.println("RELAY PUMP1  : OFF");
  Serial.println("RELAY PUMP2  : OFF");
  Serial.println("RELAY FAN17  : OFF");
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
    } else {
      lux = newLux;
      targetBrightness = calculateBrightness(lux);
    }
  }

  // --------------------------------
  // 2. READ SOIL + WATER
  // --------------------------------

  readSoilMoisture();
  readWaterLevel();

  // --------------------------------
  // 3. READ DHT22 (setiap 2 detik)
  // --------------------------------

  if (now - lastDHTRead >= DHT_INTERVAL) {
    lastDHTRead = now;
    readDHT();
  }

  // --------------------------------
  // 4. SMOOTH BRIGHTNESS TRANSITION
  // --------------------------------

  if (now - lastFadeUpdate >= FADE_INTERVAL) {

    lastFadeUpdate = now;

    if (currentBrightness < targetBrightness) {
      currentBrightness += 5;
      if (currentBrightness > targetBrightness) {
        currentBrightness = targetBrightness;
      }
    }
    else if (currentBrightness > targetBrightness) {
      currentBrightness -= 5;
      if (currentBrightness < targetBrightness) {
        currentBrightness = targetBrightness;
      }
    }

    ledcWrite(MOSFET_LED_PIN, currentBrightness);
  }

  // --------------------------------
  // 5. LCD UPDATE
  // --------------------------------

  if (now - lastLCDUpdate >= LCD_INTERVAL) {
    lastLCDUpdate = now;
    updateLCD();
  }

  // --------------------------------
  // 6. SERIAL MONITOR (setiap 1 detik)
  // --------------------------------

  static unsigned long lastSerial = 0;

  if (now - lastSerial >= 1000) {

    lastSerial = now;

    Serial.println("\n----------------------------------");
    Serial.printf("Light     : %.2f lux\n", lux);
    Serial.printf("Brightness: %d%% (PWM %d/%d)\n",
                  (currentBrightness * 100) / PWM_MAX,
                  currentBrightness, PWM_MAX);
    Serial.printf("Soil      : %.1f%% | %.3f V | %s\n",
                  soilMoisture, soilVoltage, soilStatus.c_str());
    Serial.printf("Water     : %.1f%% | %.3f V | %s\n",
                  waterLevel, waterVoltage, waterStatus.c_str());
    Serial.printf("Temp      : %.1f C\n", temperature);
    Serial.printf("Humidity  : %.1f%%\n", humidity);
    Serial.println("----------------------------------");
  }

  // --------------------------------
  // 7. LOGIKA RELAY OTOMATIS (opsional)
  // --------------------------------

  // Kipas ON jika suhu > 30 C
  if (temperature > 30.0) {
    digitalWrite(RELAY_FAN, RELAY_ON);
  } else {
    digitalWrite(RELAY_FAN, RELAY_OFF);
  }

  // Pompa 1 ON jika tanah kering
  if (soilStatus == "KERING") {
    digitalWrite(RELAY_PUMP_1, RELAY_ON);
  } else {
    digitalWrite(RELAY_PUMP_1, RELAY_OFF);
  }

  // Pompa 2 ON jika air aquarium rendah
  if (waterLevel <= WATER_LOW_LIMIT && waterLevel > 0.1) {
    digitalWrite(RELAY_PUMP_2, RELAY_ON);
  } else {
    digitalWrite(RELAY_PUMP_2, RELAY_OFF);
  }
}
