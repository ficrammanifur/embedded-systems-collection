
#include <WiFi.h>
#include <esp_wifi.h>

#define WIFI_CHANNEL 1

void setup() {
  Serial.begin(115200);
  delay(1000);

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  delay(200);

  // Set ESP-NOW channel
  esp_wifi_set_channel(
    WIFI_CHANNEL,
    WIFI_SECOND_CHAN_NONE
  );

  uint8_t mac[6];
  uint8_t primary;
  wifi_second_chan_t secondary;

  esp_wifi_get_mac(WIFI_IF_STA, mac);
  esp_wifi_get_channel(&primary, &secondary);

  Serial.println("\n==========================");
  Serial.println(" ESP32-C3 DIAGNOSTIC");
  Serial.println("==========================");

  Serial.printf(
    "MAC Address: %02X:%02X:%02X:%02X:%02X:%02X\n",
    mac[0], mac[1], mac[2],
    mac[3], mac[4], mac[5]
  );

  Serial.printf("WiFi Channel: %d\n", primary);

  Serial.println("==========================");
  Serial.println("Diagnostic Complete!");
}

void loop() {
}
