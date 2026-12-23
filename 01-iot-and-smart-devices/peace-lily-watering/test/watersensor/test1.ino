
// ==========================================
// WATER LEVEL SENSOR - VOLTAGE CALIBRATION
// AO  -> GPIO 35
// VCC -> 3.3V
// GND -> GND
// ==========================================

#define WATER_PIN 35

// ==========================================
// ADC CONFIGURATION
// ==========================================

#define ADC_MAX 4095.0
#define ADC_VREF 3.3

void setup() {

  Serial.begin(115200);

  pinMode(WATER_PIN, INPUT);

  analogReadResolution(12);
  analogSetPinAttenuation(WATER_PIN, ADC_11db);

  Serial.println();
  Serial.println("================================");
  Serial.println("    WATER LEVEL CALIBRATION");
  Serial.println("================================");
  Serial.println("GPIO : 35");
  Serial.println("VCC  : 3.3V");
  Serial.println("================================");

  delay(1000);
}

void loop() {

  // ========================================
  // BACA ADC
  // ========================================

  long total = 0;

  for (int i = 0; i < 20; i++) {

    total += analogRead(WATER_PIN);

    delay(5);
  }

  int adcValue = total / 20;

  // ========================================
  // ADC -> VOLTAGE
  // ========================================

  float voltage =
    (adcValue / ADC_MAX) * ADC_VREF;

  // ========================================
  // SERIAL MONITOR
  // ========================================

  Serial.print("ADC: ");
  Serial.print(adcValue);

  Serial.print(" | Voltage: ");
  Serial.print(voltage, 3);
  Serial.println(" V");

  delay(1000);
}
