
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

// ================================
// CONFIGURATION
// ================================

#define BUZZER_PIN 5
#define WIFI_CHANNEL 1

// ================================
// DATA STRUCTURE
// ================================

typedef struct {
  uint8_t touchState;
  uint32_t counter;
} TouchData;

TouchData receivedData;

// ================================
// CALLBACK ESP-NOW
// Arduino ESP32 Core 3.x
// ================================

void onDataRecv(
  const esp_now_recv_info_t *info,
  const uint8_t *incomingData,
  int len
) {
  if (len != sizeof(TouchData)) {
    return;
  }

  memcpy(&receivedData, incomingData, sizeof(receivedData));

  if (receivedData.touchState == 1) {
    digitalWrite(BUZZER_PIN, HIGH);
    Serial.println("TOUCH DETECTED - BUZZER ON");
  } 
  else {
    digitalWrite(BUZZER_PIN, LOW);
    Serial.println("RELEASED - BUZZER OFF");
  }

  Serial.print("Packet: ");
  Serial.println(receivedData.counter);
}

// ================================
// SETUP
// ================================

void setup() {
  Serial.begin(115200);

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  WiFi.mode(WIFI_STA);

  // Set channel
  esp_wifi_set_channel(
    WIFI_CHANNEL,
    WIFI_SECOND_CHAN_NONE
  );

  Serial.println("\nESP-NOW RECEIVER");

  Serial.print("MAC Address: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW INIT FAILED!");
    return;
  }

  esp_now_register_recv_cb(onDataRecv);

  Serial.println("Receiver Ready!");
}

// ================================
// LOOP
// ================================

void loop() {
  delay(10);
}
