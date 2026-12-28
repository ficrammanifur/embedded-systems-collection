#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

#define BUZZER_PIN 5
#define WIFI_CHANNEL 1

typedef struct __attribute__((packed)) {
  uint8_t buttonState;
  uint32_t counter;
} ButtonData;

volatile bool newPacket = false;
volatile uint8_t receivedState = 0;
volatile uint32_t receivedCounter = 0;

uint32_t lastReceived = 0;
bool buzzerOn = false;

void onDataRecv(
  const esp_now_recv_info_t *info,
  const uint8_t *data,
  int len
) {
  if (len != sizeof(ButtonData)) {
    return;
  }

  ButtonData packet;
  memcpy(&packet, data, sizeof(packet));

  receivedState = packet.buttonState;
  receivedCounter = packet.counter;

  newPacket = true;
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  WiFi.mode(WIFI_STA);
  esp_wifi_set_ps(WIFI_PS_NONE);

  esp_wifi_set_channel(
    WIFI_CHANNEL,
    WIFI_SECOND_CHAN_NONE
  );

  Serial.println("\nESP-NOW BUZZER RECEIVER");

  Serial.print("MAC: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW INIT FAILED!");
    return;
  }

  esp_now_register_recv_cb(onDataRecv);

  Serial.println("Receiver Ready!");
}

void loop() {

  if (newPacket) {

    noInterrupts();
    uint8_t state = receivedState;
    uint32_t count = receivedCounter;
    newPacket = false;
    interrupts();

    lastReceived = millis();

    if (state == 1) {
      digitalWrite(BUZZER_PIN, HIGH);
      buzzerOn = true;

      Serial.printf(
        "BUTTON PRESSED | Packet: %lu | BUZZER ON\n",
        (unsigned long)count
      );

    } else {
      digitalWrite(BUZZER_PIN, LOW);
      buzzerOn = false;

      Serial.printf(
        "BUTTON RELEASED | Packet: %lu | BUZZER OFF\n",
        (unsigned long)count
      );
    }
  }

  // Safety timeout
  if (
    buzzerOn &&
    millis() - lastReceived > 1000
  ) {
    digitalWrite(BUZZER_PIN, LOW);
    buzzerOn = false;

    Serial.println("TIMEOUT - BUZZER OFF");
  }

  delay(5);
}
