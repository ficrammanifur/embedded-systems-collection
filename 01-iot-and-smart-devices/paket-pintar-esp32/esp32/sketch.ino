#include <WiFi.h>
#include <HTTPClient.h>
#include <PubSubClient.h>
#include <ESP32Servo.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <driver/i2s.h>

/* WIFI & MQTT */
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
const char* SERVER_URL = "http://192.168.1.19:5000";
const char* MQTT_BROKER = "192.168.1.19";
const int MQTT_PORT = 1883;

WiFiClient espClient;
PubSubClient mqttClient(espClient);

/* SERVO */
#define SERVO_PIN 19
Servo myservo;
bool boxOpen = false;

/* OLED */
#define OLED_SDA 22
#define OLED_SCL 21
Adafruit_SSD1306 display(128, 64, &Wire, -1);

/* MIC */
#define MIC_BCLK 27
#define MIC_WS   32
#define MIC_SD   33

/* SPEAKER */
#define SPK_BCLK 14
#define SPK_LRC  15
#define SPK_DOUT 25

#define I2S_MIC I2S_NUM_0
#define I2S_SPK I2S_NUM_1

#define SAMPLE_RATE 16000
#define RECORD_SAMPLES 8000

String pendingCommand = "";
bool systemActive = false;

/* GLOBAL BUFFER (hindari stack overflow) */
static int32_t micBuffer[RECORD_SAMPLES];

/* SETUP */
void setup() {
  Serial.begin(115200);
  delay(1000);  // Stable boot

  /* OLED Temp (no Wire yet) */
  Serial.println(F("Starting..."));

  /* WIFI */
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println(F("\nWiFi Connected. IP: "));
  Serial.println(WiFi.localIP());

  /* MQTT */
  mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
  mqttClient.setCallback(mqttCallback);
  reconnectMQTT();
  Serial.println(F("MQTT Connected"));

  /* SERVO */
  delay(500);  // Stabilize
  myservo.attach(SERVO_PIN);
  myservo.write(0);  // Closed
  Serial.println(F("Servo Attached"));

  /* OLED & Wire (after WiFi) */
  Wire.begin(OLED_SDA, OLED_SCL);
  delay(100);  // Wire stable
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("OLED failed - continue"));
  } else {
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println(F("System Active"));
    display.display();
  }

  /* I2S (after all) */
  initMic();
  initSpeaker();
  Serial.println(F("I2S Init OK"));

  /* Boot TTS */
  playBootMessage();

  systemActive = true;
  Serial.println(F("System Active. Listening..."));
}

/* BOOT TTS */
void playBootMessage() {
  if (WiFi.status() != WL_CONNECTED) return;

  HTTPClient http;
  http.begin(String(SERVER_URL) + "/boot_tts");

  int code = http.GET();
  if (code == 200) {
    WiFiClient* stream = http.getStreamPtr();
    uint8_t buf[512];
    size_t bytesRead, bytesWritten;
    while (http.connected()) {
      bytesRead = stream->readBytes(buf, sizeof(buf));
      if (bytesRead == 0) break;
      i2s_write(I2S_SPK, buf, bytesRead, &bytesWritten, portMAX_DELAY);
    }
    Serial.println(F("BOOT AUDIO PLAYED"));
  } else {
    Serial.printf("BOOT TTS FAIL: %d\n", code);
  }
  http.end();
  delay(3000);
}

/* LOOP */
void loop() {
  if (!systemActive) {
    delay(1000);
    return;
  }

  Serial.printf("Heap: %d\n", ESP.getFreeHeap());  // Monitor

  if (!mqttClient.connected()) {
    reconnectMQTT();
  }
  mqttClient.loop();

  if (pendingCommand == "ask_name") {
    showStatus("ASK_NAME");
    sendMicToServer();
    pendingCommand = "";
  } else {
    showStatus("LISTEN");
    sendMicToServer();
  }

  showStatus("THINK");
  delay(3000);

  showStatus("SPEAK");
  playFromServer();

  delay(1000);
}

/* MQTT */
void reconnectMQTT() {
  while (!mqttClient.connected()) {
    Serial.print("MQTT Connect...");
    String clientId = "ESP32-PP-";
    clientId += String(random(0xffff), HEX);
    if (mqttClient.connect(clientId.c_str())) {
      Serial.println(F("Connected!"));
      mqttClient.subscribe("package/chat");
    } else {
      Serial.print(F("Failed rc="));
      Serial.print(mqttClient.state());
      Serial.println(F(" Retry 5s"));
      delay(5000);
    }
  }
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String message;
  for (int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  Serial.print(F("MQTT ["));
  Serial.print(topic);
  Serial.print(F("] -> "));
  Serial.println(message);

  if (message == "close_box") {
    if (boxOpen) {
      myservo.write(0);
      boxOpen = false;
      mqttClient.publish("package/status", "closed");
      showStatus("CLOSED");
    }
  } else if (message.startsWith("name:")) {
    String name = message.substring(5);
    if (name.length() > 0) {
      myservo.write(90);
      boxOpen = true;
      String statusMsg = "opened for " + name;
      mqttClient.publish("package/status", statusMsg.c_str());
      showStatus("OPENED");
    } else {
      mqttClient.publish("package/status", "rejected");
      showStatus("REJECTED");
      mqttClient.publish("package/chat", "invalid_name");
    }
  } else if (message == "ask_name") {
    pendingCommand = "ask_name";
    mqttClient.publish("package/status", "timeout");
  } else if (message == "invalid_name") {
    showStatus("INVALID_NAME");
    mqttClient.publish("package/status", "rejected");
  }
}

/* MIC SEND */
void sendMicToServer() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println(F("WiFi lost - skip"));
    return;
  }

  size_t bytesRead;

  i2s_read(I2S_MIC, micBuffer, sizeof(micBuffer), &bytesRead, portMAX_DELAY);
  int samples = bytesRead / sizeof(int32_t);

  for (int i = 0; i < samples; i++) {
    micBuffer[i] = (int16_t)(micBuffer[i] >> 8);
  }

  HTTPClient http;
  http.begin(String(SERVER_URL) + "/upload_audio");
  http.addHeader("Content-Type", "application/octet-stream");

  int code = http.POST((uint8_t*)micBuffer, samples * sizeof(int16_t));
  http.end();

  if (code > 0) {
    Serial.println(F("MIC SENT OK"));
  } else {
    Serial.printf("MIC FAIL: %d\n", code);
  }
}

/* SPEAKER PLAY */
void playFromServer() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println(F("WiFi lost - skip"));
    return;
  }

  HTTPClient http;
  http.begin(String(SERVER_URL) + "/get_audio");

  int code = http.GET();
  if (code != 200) {
    Serial.printf("GET FAIL: %d\n", code);
    http.end();
    return;
  }

  WiFiClient* stream = http.getStreamPtr();
  uint8_t buf[512];
  size_t bytesRead, bytesWritten;

  while (http.connected()) {
    bytesRead = stream->readBytes(buf, sizeof(buf));
    if (bytesRead == 0) break;
    i2s_write(I2S_SPK, buf, bytesRead, &bytesWritten, portMAX_DELAY);
  }

  http.end();
  Serial.println(F("AUDIO PLAYED"));
}

/* OLED */
void showStatus(const char* msg) {
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) return;  // Silent fail
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(F("Status:"));
  display.setTextSize(2);
  display.setCursor(0, 20);
  display.println(msg);
  display.display();
  Serial.println(msg);
}

/* I2S MIC */
void initMic() {
  i2s_config_t cfg = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
    .sample_rate = SAMPLE_RATE,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 4,  // Reduced to avoid overflow
    .dma_buf_len = 256,  // Smaller DMA
    .use_apll = true,
    .tx_desc_auto_clear = false,
    .fixed_mclk = 0
  };

  i2s_pin_config_t pins = {
    .bck_io_num = MIC_BCLK,
    .ws_io_num = MIC_WS,
    .data_out_num = I2S_PIN_NO_CHANGE,
    .data_in_num = MIC_SD
  };

  esp_err_t err = i2s_driver_install(I2S_MIC, &cfg, 0, NULL);
  if (err != ESP_OK) {
    Serial.printf("I2S MIC Install Fail: %d\n", err);
    return;
  }
  err = i2s_set_pin(I2S_MIC, &pins);
  if (err != ESP_OK) {
    Serial.printf("I2S MIC Pin Fail: %d\n", err);
  }
  Serial.println(F("I2S MIC OK"));
}

/* I2S SPEAKER */
void initSpeaker() {
  i2s_config_t cfg = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
    .sample_rate = SAMPLE_RATE,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 4,
    .dma_buf_len = 256,
    .use_apll = true,
    .tx_desc_auto_clear = false,
    .fixed_mclk = 0
  };

  i2s_pin_config_t pins = {
    .bck_io_num = SPK_BCLK,
    .ws_io_num = SPK_LRC,
    .data_out_num = SPK_DOUT,
    .data_in_num = I2S_PIN_NO_CHANGE
  };

  esp_err_t err = i2s_driver_install(I2S_SPK, &cfg, 0, NULL);
  if (err != ESP_OK) {
    Serial.printf("I2S SPK Install Fail: %d\n", err);
    return;
  }
  err = i2s_set_pin(I2S_SPK, &pins);
  if (err != ESP_OK) {
    Serial.printf("I2S SPK Pin Fail: %d\n", err);
  }
  Serial.println(F("I2S SPK OK"));
}

