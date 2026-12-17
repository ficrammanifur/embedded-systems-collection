#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <AudioFileSourcePROGMEM.h>
#include <AudioGeneratorMP3.h>
#include <AudioOutputI2S.h>

// ============== WIFI ==============
const char* ssid = "FRISS";
const char* password = "mamahfris";

// ============== I2S PIN ==============
#define I2S_BCLK 26
#define I2S_LRC  27
#define I2S_DOUT 32

// ============== AUDIO OBJECT ==============
AudioGeneratorMP3 *mp3 = nullptr;
AudioFileSourcePROGMEM *file = nullptr;
AudioOutputI2S *out = nullptr;

String inputText = "";
String audioData;   // penampung MP3 di RAM

// ============== BERSIHKAN AUDIO ==============
void stopAudio() {
  if (mp3) {
    if (mp3->isRunning()) mp3->stop();
    delete mp3;
    mp3 = nullptr;
  }
  if (file) {
    delete file;
    file = nullptr;
  }
  audioData = "";
}

// ============== URL ENCODE ==============
String urlEncode(const String &text) {
  String encoded = "";

  for (int i = 0; i < text.length(); i++) {
    char c = text.charAt(i);

    if (isalnum((unsigned char)c) || c == '-' || c == '_' || c == '.' || c == '~') {
      encoded += c;
    } else {
      char hex[4];
      sprintf(hex, "%%%02X", (unsigned char)c);
      encoded += hex;
    }
  }
  return encoded;
}

// ============== TEXT TO SPEECH ==============
void speak(const String &text) {
  Serial.println("\nTTS: " + text);

  String url = "https://translate.google.com/translate_tts"
               "?ie=UTF-8&client=tw-ob&tl=id&q=" + urlEncode(text);

  WiFiClientSecure client;
  client.setInsecure();   // tanpa verifikasi sertifikat

  HTTPClient http;
  http.setUserAgent("Mozilla/5.0");

  if (!http.begin(client, url)) {
    Serial.println("Gagal membuka URL!");
    return;
  }

  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    Serial.printf("HTTP error: %d\n", code);
    http.end();
    return;
  }

  audioData = http.getString();
  http.end();

  Serial.printf("Ukuran audio: %u byte\n", audioData.length());

  if (audioData.length() == 0) {
    Serial.println("Audio kosong!");
    return;
  }

  file = new AudioFileSourcePROGMEM(audioData.c_str(), audioData.length());
  mp3 = new AudioGeneratorMP3();

  if (!mp3->begin(file, out)) {
    Serial.println("Gagal memulai decoder MP3!");
    stopAudio();
  } else {
    Serial.println("Sedang membacakan...");
  }
}

// ============== SETUP ==============
void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("\nESP32 TEXT TO SPEECH");
  Serial.println("====================");

  WiFi.begin(ssid, password);
  Serial.print("Connecting WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi Connected!");
  Serial.println(WiFi.localIP());

  out = new AudioOutputI2S();
  out->SetPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
  out->SetGain(0.8);

  Serial.println("\nKetik kalimat di Serial Monitor:");
}

// ============== LOOP ==============
void loop() {
  // Putar audio
  if (mp3 && mp3->isRunning()) {
    if (!mp3->loop()) {
      stopAudio();
      Serial.println("\nSelesai membaca.");
      Serial.println("Ketik teks berikutnya:");
    }
  }

  // Baca input Serial
  if (Serial.available()) {
    char c = Serial.read();

    if (c == '\n') {
      inputText.trim();

      if (inputText.length() > 0) {
        stopAudio();
        speak(inputText);
      }
      inputText = "";
    } else if (c != '\r') {
      inputText += c;
    }
  }
}
