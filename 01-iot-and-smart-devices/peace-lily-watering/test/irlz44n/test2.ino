
#include <Arduino.h>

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

int brightness = 0;
int direction = 1;

void setup() {
  Serial.begin(115200);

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
  Serial.println(" SMART FARM - LED PWM TEST");
  Serial.println("================================");

  if (!pwmReady) {
    Serial.println("ERROR: PWM initialization failed!");
    while (true) delay(1000);
  }

  // Aktifkan supply LED melalui relay
  digitalWrite(RELAY_LED, RELAY_ON);

  delay(500);

  Serial.println("Relay       : ON");
  Serial.println("MOSFET PWM  : READY");
  Serial.println("Brightness  : START");
}

void loop() {

  // Terapkan PWM
  int duty = map(brightness, 0, 100, 0, PWM_MAX);
  ledcWrite(MOSFET_LED_PIN, duty);

  // Serial Monitor
  Serial.printf(
    "Brightness: %3d%% | PWM: %3d/%d | Direction: %s\n",
    brightness,
    duty,
    PWM_MAX,
    direction == 1 ? "UP" : "DOWN"
  );

  // Naik atau turun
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
