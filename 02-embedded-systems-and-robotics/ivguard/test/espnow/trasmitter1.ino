
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

// ================================
// CONFIGURATION
// ================================

#define TOUCH_PIN 4
#define WIFI_CHANNEL 1

// GANTI DENGAN MAC RECEIVER!
uint8_t receiverMAC[] = {
  0x88, 0x56, 0xA6,
  0x7C, 0x47, 0x14
};

// ================================
// DATA STRUCTURE
// ================================

typedef struct {
  uint8_t touchState;
  uint32_t counter;
} TouchData;

TouchData data;

uint8_t lastState = 0;
uint32_t packetCounter = 0;

// ================================
// SEND CALLBACK
// ================================

void onDataSent(
  const wifi_tx_info_t *tx_info,
  esp_now_send_status_t status
) {
  Serial.print("Send Status: ");

  if (status == ESP_NOW_SEND_SUCCESS) {
    Serial.println("SUCCESS");
  } else {
    Serial.println("FAILED");
  }
}

// ================================
// SEND DATA
// ================================

void sendTouchState(uint8_t state) {

  data.touchState = state;
  data.counter = ++packetCounter;

  esp_err_t result = esp_now_send(
    receiverMAC,
    (uint8_t *)&data,
    sizeof(data)
  );

  Serial.print("Sending: ");

  Serial.println(
    state ? "TOUCH" : "RELEASE"
  );

  if (result != ESP_OK) {
    Serial.println("Send Error!");
  }
}

// ================================
// SETUP
// ================================

void setup() {
  Serial.begin(115200);

  pinMode(TOUCH_PIN, INPUT);

  WiFi.mode(WIFI_STA);

  esp_wifi_set_channel(
    WIFI_CHANNEL,
    WIFI_SECOND_CHAN_NONE
  );

  Serial.println("\nESP-NOW TRANSMITTER");

  Serial.print("MAC Address: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW INIT FAILED!");
    return;
  }

  esp_now_register_send_cb(onDataSent);

  // Register receiver peer
  esp_now_peer_info_t peerInfo = {};

  memcpy(
    peerInfo.peer_addr,
    receiverMAC,
    6
  );

  peerInfo.channel = WIFI_CHANNEL;
  peerInfo.encrypt = false;
  peerInfo.ifidx = WIFI_IF_STA;

  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("ADD PEER FAILED!");
    return;
  }

  Serial.println("Transmitter Ready!");

  // Initial state
  lastState = digitalRead(TOUCH_PIN);

  sendTouchState(lastState);
}

// ================================
// LOOP
// ================================

void loop() {

  uint8_t currentState = digitalRead(TOUCH_PIN);

  // Send only when state changes
  if (currentState != lastState) {

    delay(30); // Debounce

    currentState = digitalRead(TOUCH_PIN);

    if (currentState != lastState) {

      lastState = currentState;

      sendTouchState(currentState);
    }
  }

  delay(10);
}
