
#include <Arduino.h>

#define LED_PIN 4

#define PWM_FREQ 5000
#define PWM_RESOLUTION 10
#define PWM_MAX 1023

int brightness = 0;
int direction = 1;

void setup() {
  Serial.begin(115200);

  bool pwmReady = ledcAttach(LED_PIN, PWM_FREQ, PWM_RESOLUTION);

  Serial.println("\n================================");
  Serial.println(" ESP32-C3 LIVE LED BRIGHTNESS");
  Serial.println("================================");

  if (!pwmReady) {
    Serial.println("ERROR: PWM initialization failed!");
    while (true) delay(1000);
  }
}

void loop() {
  // Konversi persentase ke nilai PWM
  int duty = map(brightness, 0, 100, 0, PWM_MAX);

  // Kirim PWM ke LED
  ledcWrite(LED_PIN, duty);

  // Tampilkan status secara live
  Serial.printf(
    "Brightness: %3d%% | PWM: %4d/%d | Direction: %s\n",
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

  delay(30);
}
