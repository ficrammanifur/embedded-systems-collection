
/*
  ==========================================
  WATER LEVEL SENSOR - CALIBRATION
  ESP32
  ==========================================

  Wiring:
  AO  -> GPIO 35
  VCC -> 3.3V
  GND -> GND

  Calibration:
  0%   = 0.000 V
  25%  = 1.088 V
  50%  = 1.318 V
  75%  = 1.380 V
  100% = 1.608 V
*/

#define WATER_PIN 35

// ==========================================
// ADC CONFIGURATION
// ==========================================

#define ADC_MAX  4095.0
#define ADC_VREF 3.3

#define SAMPLE_COUNT 20

// ==========================================
// CALIBRATION TABLE
// ==========================================

const float waterVoltageTable[] = {
  0.000,
  1.088,
  1.318,
  1.380,
  1.608
};

const float waterPercentTable[] = {
  0,
  25,
  50,
  75,
  100
};

const int CALIBRATION_POINTS = 5;

// ==========================================
// WATER LEVEL THRESHOLD
// ==========================================

#define WATER_LOW_LIMIT  20.0
#define WATER_HIGH_LIMIT 80.0

// ==========================================
// READ WATER SENSOR
// ==========================================

int bacaADC() {

  long total = 0;

  for (int i = 0; i < SAMPLE_COUNT; i++) {

    total += analogRead(WATER_PIN);

    delay(5);
  }

  return total / SAMPLE_COUNT;
}

// ==========================================
// ADC TO VOLTAGE
// ==========================================

float adcToVoltage(int adc) {

  return (adc / ADC_MAX) * ADC_VREF;
}

// ==========================================
// VOLTAGE TO WATER LEVEL
// INTERPOLATION
// ==========================================

float hitungWaterLevel(float voltage) {

  if (voltage <= waterVoltageTable[0]) {
    return 0;
  }

  if (voltage >= waterVoltageTable[CALIBRATION_POINTS - 1]) {
    return 100;
  }

  for (int i = 0; i < CALIBRATION_POINTS - 1; i++) {

    if (
      voltage >= waterVoltageTable[i] &&
      voltage <= waterVoltageTable[i + 1]
    ) {

      float percent =
        waterPercentTable[i] +

        (voltage - waterVoltageTable[i]) *

        (waterPercentTable[i + 1] -
         waterPercentTable[i]) /

        (waterVoltageTable[i + 1] -
         waterVoltageTable[i]);

      return percent;
    }
  }

  return 0;
}

// ==========================================
// WATER STATUS
// ==========================================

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

// ==========================================
// SETUP
// ==========================================

void setup() {

  Serial.begin(115200);

  pinMode(WATER_PIN, INPUT);

  analogReadResolution(12);

  analogSetPinAttenuation(
    WATER_PIN,
    ADC_11db
  );

  delay(1000);

  Serial.println();
  Serial.println("======================================");
  Serial.println("     WATER LEVEL CALIBRATION");
  Serial.println("======================================");

  Serial.println("ESP32 GPIO       : 35");
  Serial.println("ADC Resolution   : 12-bit");
  Serial.println("ADC Maximum      : 4095");
  Serial.println("Reference        : 3.3V");

  Serial.println("--------------------------------------");

  Serial.println("CALIBRATION TABLE:");

  for (int i = 0; i < CALIBRATION_POINTS; i++) {

    Serial.printf(
      "Level: %3.0f%% | Voltage: %.3f V\n",
      waterPercentTable[i],
      waterVoltageTable[i]
    );
  }

  Serial.println("--------------------------------------");
  Serial.println("Water sensor ready!");
  Serial.println("======================================");

  delay(1000);
}

// ==========================================
// LOOP
// ==========================================

void loop() {

  // READ ADC
  int adcValue = bacaADC();

  // ADC TO VOLTAGE
  float voltage = adcToVoltage(adcValue);

  // VOLTAGE TO PERCENTAGE
  float waterLevel = hitungWaterLevel(voltage);

  // STATUS
  String status = statusWater(waterLevel);

  // ========================================
  // SERIAL MONITOR
  // ========================================

  Serial.println("--------------------------------------");

  Serial.print("ADC       : ");
  Serial.println(adcValue);

  Serial.print("Voltage   : ");
  Serial.print(voltage, 3);
  Serial.println(" V");

  Serial.print("Water     : ");
  Serial.print(waterLevel, 1);
  Serial.println(" %");

  Serial.print("Status    : ");
  Serial.println(status);

  Serial.println("--------------------------------------");

  delay(1000);
}
