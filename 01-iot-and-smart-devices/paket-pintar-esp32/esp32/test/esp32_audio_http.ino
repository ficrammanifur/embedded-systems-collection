#include <WiFi.h>
#include <WebServer.h>
#include "AudioTools.h"

#define I2S_BCLK 26
#define I2S_LRC  25
#define I2S_DOUT 27

const char* ssid = "YOUR_WIFI_SSID";
const char* pass = "YOUR_WIFI_PASSWORD";

I2SStream i2s;
WebServer server(80);

uint8_t buf[1024];

void handleAudio() {
  WiFiClient client = server.client();
  Serial.println("ðŸ”Š Client connected");

  size_t total = 0;

  while (client.connected()) {
    int len = client.read(buf, sizeof(buf));
    if (len <= 0) break;

    i2s.write(buf, len);
    total += len;

    Serial.printf("âž¡ï¸ RX %d | TOTAL %d\n", len, total);
  }

  Serial.printf("ðŸ“¦ TOTAL PLAYED: %d bytes\n", total);
  server.send(200, "text/plain", "OK");
}

void setup() {
  Serial.begin(115200);

  WiFi.begin(ssid, pass);
  while (WiFi.status() != WL_CONNECTED) delay(500);

  Serial.println("âœ… WiFi connected");
  Serial.println(WiFi.localIP());

  auto cfg = i2s.defaultConfig(TX_MODE);
  cfg.sample_rate = 16000;
  cfg.bits_per_sample = 16;
  cfg.channels = 2;
  cfg.buffer_size = 1024;
  cfg.buffer_count = 8;

  cfg.pin_bck = I2S_BCLK;
  cfg.pin_ws  = I2S_LRC;
  cfg.pin_data = I2S_DOUT;

  i2s.begin(cfg);
  Serial.println("ðŸŽ§ I2S ready");

  server.on("/audio", HTTP_POST, handleAudio);
  server.begin();
  Serial.println("ðŸš€ ESP32 Audio Server Ready");
}

void loop() {
  server.handleClient();
}

