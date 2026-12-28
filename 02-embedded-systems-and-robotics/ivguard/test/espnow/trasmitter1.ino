#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

#define BUTTON_PIN 4
#define WIFI_CHANNEL 1

// Broadcast MAC
uint8_t broadcastMAC[] = {
  0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF
};

// Data structure
typedef struct __attribute__((packed)) {
  uint8_t buttonState;
  uint32_t counter;
} ButtonData;

ButtonData packet;

uint32_t counter = 0;
uint32_t lastSend = 0;

uint8_t lastButtonState = 0;

void onDataSent(
  const wifi_tx_info_t *info,
  esp_now_send_status_t status
) {
  if (status == ESP_NOW_SEND_SUCCESS) {
    Serial.println("TX: SUCCESS");
  } else {
    Serial.println("TX: FAILED");
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(BUTTON_PIN, INPUT_PULLUP);

  WiFi.mode(WIFI_STA);
  esp_wifi_set_ps(WIFI_PS_NONE);

  esp_wifi_set_channel(
    WIFI_CHANNEL,
    WIFI_SECOND_CHAN_NONE
  );

  Serial.println("\nESP-NOW BUTTON TRANSMITTER");

  Serial.print("MAC: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW INIT FAILED!");
    return;
  }

  esp_now_register_send_cb(onDataSent);

  esp_now_peer_info_t peer = {};

  memcpy(peer.peer_addr, broadcastMAC, 6);

  peer.channel = WIFI_CHANNEL;
  peer.ifidx = WIFI_IF_STA;
  peer.encrypt = false;

  if (esp_now_add_peer(&peer) != ESP_OK) {
    Serial.println("PEER FAILED!");
    return;
  }

  Serial.println("Transmitter Ready!");

  lastButtonState =
    (digitalRead(BUTTON_PIN) == LOW) ? 1 : 0;
}

void loop() {

  uint8_t currentState =
    (digitalRead(BUTTON_PIN) == LOW) ? 1 : 0;

  // Detect button change
  if (currentState != lastButtonState) {
    Serial.println(
      currentState ? "BUTTON PRESSED" : "BUTTON RELEASED"
    );

    lastButtonState = currentState;
  }

  // Send every 200 ms
  if (millis() - lastSend >= 200) {

    lastSend = millis();

    packet.buttonState = currentState;
    packet.counter = ++counter;

    esp_err_t result = esp_now_send(
      broadcastMAC,
      (uint8_t *)&packet,
      sizeof(packet)
    );

    if (result != ESP_OK) {
      Serial.printf("SEND ERROR: %d\n", result);
    }
  }
}
