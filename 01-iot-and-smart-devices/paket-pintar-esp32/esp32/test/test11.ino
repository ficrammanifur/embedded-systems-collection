/*
 * =====================================================
 * ESP32 AUDIO SERVER - GEMINI TTS PLAYBACK
 * WITH VISUAL LED INDICATORS
 * =====================================================
 * Menerima audio PCM 16kHz Mono dari Flask Server
 * dan memainkannya melalui I2S speaker (MAX98357A)
 * 
 * LED INDICATORS:
 * - BLUE: Listening (ready to receive wake word)
 * - GREEN: Processing (speaking)
 * - RED: Error
 * =====================================================
 */

#include <WiFi.h>
#include "driver/i2s.h"

// ===== WIFI CONFIGURATION =====
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// ===== TCP SERVER =====
WiFiServer server(3333);

// ===== I2S CONFIGURATION =====
#define I2S_BCK       26    // Bit Clock (BCLK)
#define I2S_WS        25    // Word Select (LRCLK)
#define I2S_DOUT      27    // Data Out (DIN)
#define SAMPLE_RATE   16000
#define I2S_PORT      I2S_NUM_0

// ===== LED INDICATORS =====
#define LED_BLUE      2     // Listening (built-in LED)
#define LED_GREEN     4     // Speaking
#define LED_RED       15    // Error

// ===== BUFFER CONFIGURATION =====
#define BUFFER_SIZE   1024
uint8_t audioBuffer[BUFFER_SIZE];

enum SystemState {
  STATE_IDLE,
  STATE_LISTENING,
  STATE_SPEAKING,
  STATE_ERROR
};

SystemState currentState = STATE_IDLE;

// ================= LED CONTROL =================
void setLED(SystemState state) {
  // Turn off all LEDs first
  digitalWrite(LED_BLUE, LOW);
  digitalWrite(LED_GREEN, LOW);
  digitalWrite(LED_RED, LOW);
  
  currentState = state;
  
  switch(state) {
    case STATE_LISTENING:
      digitalWrite(LED_BLUE, HIGH);
      Serial.println("ðŸ’¡ LED: BLUE (Listening - Say 'Halo Paket')");
      break;
      
    case STATE_SPEAKING:
      digitalWrite(LED_GREEN, HIGH);
      Serial.println("ðŸ’¡ LED: GREEN (Speaking)");
      break;
      
    case STATE_ERROR:
      digitalWrite(LED_RED, HIGH);
      Serial.println("ðŸ’¡ LED: RED (Error)");
      delay(2000);
      setLED(STATE_LISTENING); // Auto return to listening
      break;
      
    case STATE_IDLE:
    default:
      // All LEDs off
      Serial.println("ðŸ’¡ LED: OFF (Idle)");
      break;
  }
}

void blinkLED(int pin, int times, int delayMs) {
  for(int i = 0; i < times; i++) {
    digitalWrite(pin, HIGH);
    delay(delayMs);
    digitalWrite(pin, LOW);
    delay(delayMs);
  }
}

// ================= I2S SETUP =================
void setupI2S() {
  Serial.println("ðŸŽ§ Initializing I2S...");
  
  i2s_config_t i2s_config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
    .sample_rate = SAMPLE_RATE,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 8,
    .dma_buf_len = 256,
    .use_apll = false,
    .tx_desc_auto_clear = true,
    .fixed_mclk = 0
  };

  i2s_pin_config_t pin_config = {
    .bck_io_num = I2S_BCK,
    .ws_io_num = I2S_WS,
    .data_out_num = I2S_DOUT,
    .data_in_num = I2S_PIN_NO_CHANGE
  };

  // Install and configure I2S driver
  esp_err_t err = i2s_driver_install(I2S_PORT, &i2s_config, 0, NULL);
  if (err != ESP_OK) {
    Serial.printf("âŒ I2S driver install failed: %d\n", err);
    setLED(STATE_ERROR);
    return;
  }

  err = i2s_set_pin(I2S_PORT, &pin_config);
  if (err != ESP_OK) {
    Serial.printf("âŒ I2S set pin failed: %d\n", err);
    setLED(STATE_ERROR);
    return;
  }

  // Clear DMA buffer
  i2s_zero_dma_buffer(I2S_PORT);
  
  Serial.println("âœ… I2S initialized (16kHz / 16bit / Mono)");
}

// ================= TEST TONE =================
void playTestTone() {
  Serial.println("ðŸ”Š Playing test tone (440 Hz)...");
  setLED(STATE_SPEAKING);
  
  const int toneLength = 160; // 10ms worth of samples at 16kHz
  int16_t tone[toneLength];
  
  // Generate 440Hz sine wave
  for (int i = 0; i < toneLength; i++) {
    tone[i] = (int16_t)(8000 * sin(2 * PI * 440 * i / SAMPLE_RATE));
  }
  
  size_t bytesWritten;
  
  // Play for 1 second (100 iterations of 10ms)
  for (int i = 0; i < 100; i++) {
    i2s_write(I2S_PORT, tone, sizeof(tone), &bytesWritten, portMAX_DELAY);
  }
  
  Serial.println("âœ… Test tone completed");
}

// ================= WIFI SETUP =================
void setupWiFi() {
  Serial.println("ðŸ“¡ Connecting to WiFi...");
  Serial.printf("SSID: %s\n", ssid);
  
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    blinkLED(LED_BLUE, 1, 100);
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nâœ… WiFi connected!");
    Serial.print("ðŸ“ IP Address: ");
    Serial.println(WiFi.localIP());
    Serial.printf("ðŸ“¶ Signal Strength: %d dBm\n", WiFi.RSSI());
    
    // Success blink
    blinkLED(LED_GREEN, 3, 200);
  } else {
    Serial.println("\nâŒ WiFi connection failed!");
    setLED(STATE_ERROR);
    Serial.println("Restarting ESP32...");
    delay(3000);
    ESP.restart();
  }
}

// ================= SETUP =================
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  // Initialize LED pins
  pinMode(LED_BLUE, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  
  setLED(STATE_IDLE);
  
  Serial.println("\n\n");
  Serial.println("=====================================================");
  Serial.println("   ESP32 PAKET PINTAR - AUDIO SERVER");
  Serial.println("   WITH VISUAL LED INDICATORS");
  Serial.println("=====================================================");
  Serial.println("\nðŸ“‹ LED INDICATORS:");
  Serial.println("   ðŸ”µ BLUE   = Listening (Say 'Halo Paket')");
  Serial.println("   ðŸŸ¢ GREEN  = Speaking");
  Serial.println("   ðŸ”´ RED    = Error");
  Serial.println("=====================================================\n");
  
  // Initialize WiFi
  setupWiFi();
  
  // Initialize I2S
  setupI2S();
  
  // Play test tone to verify speaker is working
  delay(500);
  playTestTone();
  
  // Start TCP server
  server.begin();
  Serial.println("\nðŸš€ TCP Audio Server started");
  Serial.printf("ðŸ”Œ Listening on: %s:3333\n", WiFi.localIP().toString().c_str());
  Serial.println("=====================================================");
  Serial.println("\nðŸŽ¤ READY TO LISTEN!");
  Serial.println("   Say: 'Halo Paket' to activate\n");
  
  // Set to listening mode
  setLED(STATE_LISTENING);
}

// ================= MAIN LOOP =================
void loop() {
  // Check for incoming client connections
  WiFiClient client = server.available();
  
  if (client) {
    Serial.println("\n============================================================");
    Serial.println("ðŸ”Š Client connected");
    Serial.printf("ðŸ“± Client IP: %s\n", client.remoteIP().toString().c_str());
    
    setLED(STATE_SPEAKING);
    
    unsigned long startTime = millis();
    size_t totalBytesReceived = 0;
    size_t totalBytesWritten = 0;
    
    // Read and play audio while client is connected
    while (client.connected()) {
      int available = client.available();
      
      if (available > 0) {
        // Read data from client
        int bytesToRead = min(available, BUFFER_SIZE);
        int bytesRead = client.read(audioBuffer, bytesToRead);
        
        if (bytesRead > 0) {
          totalBytesReceived += bytesRead;
          
          // Write to I2S (play audio)
          size_t bytesWritten;
          esp_err_t result = i2s_write(I2S_PORT, audioBuffer, bytesRead, &bytesWritten, portMAX_DELAY);
          
          if (result == ESP_OK) {
            totalBytesWritten += bytesWritten;
          } else {
            Serial.printf("âš ï¸ I2S write error: %d\n", result);
          }
        }
      } else {
        // Small delay to prevent busy waiting
        delay(1);
      }
    }
    
    // Client disconnected
    unsigned long duration = millis() - startTime;
    
    client.stop();
    
    Serial.println("\nðŸ”‡ Audio playback completed");
    Serial.printf("ðŸ“Š Session Stats:\n");
    Serial.printf("   â±ï¸  Duration: %lu ms\n", duration);
    Serial.printf("   ðŸ“¥ Bytes Received: %d\n", totalBytesReceived);
    Serial.printf("   ðŸ“¤ Bytes Written to I2S: %d\n", totalBytesWritten);
    Serial.printf("   ðŸŽµ Audio Duration: ~%.2f seconds\n", (float)totalBytesWritten / (SAMPLE_RATE * 2));
    Serial.println("============================================================\n");
    
    // Clear I2S buffer after playback
    i2s_zero_dma_buffer(I2S_PORT);
    
    // Return to listening mode
    delay(500);
    setLED(STATE_LISTENING);
    Serial.println("ðŸŽ¤ READY TO LISTEN!");
    Serial.println("   Say: 'Halo Paket' to activate\n");
  }
  
  // Check WiFi connection
  static unsigned long lastWiFiCheck = 0;
  if (millis() - lastWiFiCheck > 10000) { // Check every 10 seconds
    lastWiFiCheck = millis();
    
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("âš ï¸ WiFi disconnected! Reconnecting...");
      setLED(STATE_ERROR);
      setupWiFi();
      if (WiFi.status() == WL_CONNECTED) {
        setLED(STATE_LISTENING);
      }
    }
  }
}

