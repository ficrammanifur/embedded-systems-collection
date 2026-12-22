#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <LittleFS.h>

#include <AudioFileSourceLittleFS.h>
#include <AudioGeneratorMP3.h>
#include <AudioOutputI2S.h>

#include <math.h>

// ======================================
// WIFI CONFIG
// ======================================

const char* ssid = "FRISS";
const char* password = "mamahfris";

// ======================================
// LCD CONFIG
// ======================================

#define LCD_SDA 21
#define LCD_SCL 22

LiquidCrystal_I2C lcd(0x27, 16, 2);

// ======================================
// I2S CONFIG
// ======================================

#define I2S_BCLK 26
#define I2S_LRC  27
#define I2S_DOUT 32

// ======================================
// AUDIO CONFIG
// ======================================

#define AUDIO_GAIN 1.0
#define MELODY_VOLUME 16000
#define SAMPLE_RATE 44100

AudioOutputI2S *out = nullptr;

// ======================================
// KARAOKE CONFIG
// ======================================

// Waktu perpindahan karakter.
// Angka lebih kecil = lebih cepat.

#define KARAOKE_SPEED 250

String karaokeText = "";

int karaokePosition = 0;

unsigned long lastKaraokeUpdate = 0;

// ======================================
// SERIAL INPUT
// ======================================

String inputText = "";

// ======================================
// LCD STATUS
// ======================================

void lcdStatus(String line1, String line2) {

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print(line1.substring(0, 16));

  lcd.setCursor(0, 1);
  lcd.print(line2.substring(0, 16));
}

// ======================================
// KARAOKE START
// ======================================

void startKaraoke(String text) {

  karaokeText = text;
  karaokePosition = 0;

  lastKaraokeUpdate = millis();

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("Now Playing...");

  lcd.setCursor(0, 1);
  lcd.print("Starting...");
}

// ======================================
// KARAOKE UPDATE
// ======================================

void updateKaraoke() {

  if (millis() - lastKaraokeUpdate < KARAOKE_SPEED) {
    return;
  }

  lastKaraokeUpdate = millis();

  lcd.setCursor(0, 0);
  lcd.print("                ");

  lcd.setCursor(0, 1);
  lcd.print("                ");

  // Baris pertama: 16 karakter
  String line1 = karaokeText.substring(
    karaokePosition,
    karaokePosition + 16
  );

  // Baris kedua: 16 karakter berikutnya
  String line2 = karaokeText.substring(
    karaokePosition + 16,
    karaokePosition + 32
  );

  lcd.setCursor(0, 0);
  lcd.print(line1);

  lcd.setCursor(0, 1);
  lcd.print(line2);

  // Geser satu karakter
  karaokePosition++;

  // Jangan mengulang teks setelah selesai
  if (karaokePosition > karaokeText.length()) {
    karaokePosition = karaokeText.length();
  }
}

// ======================================
// MELODY
// ======================================

void playNote(float freq, int ms) {

  int total = SAMPLE_RATE * ms / 1000;

  for (int i = 0; i < total; i++) {

    float t = (float)i / SAMPLE_RATE;

    float env =
      min(1.0f, i / 400.0f) *
      (1.0f - (float)i / total);

    int16_t v = (int16_t)(
      sinf(2 * PI * freq * t) *
      env *
      MELODY_VOLUME
    );

    int16_t sample[2] = {v, v};

    while (!out->ConsumeSample(sample)) {
      delay(1);
    }
  }
}

void startTone() {

  out->SetRate(SAMPLE_RATE);
  out->SetChannels(2);
  out->begin();
}

void introMelody() {

  Serial.println("Playing intro...");

  lcdStatus("TTS SYSTEM", "Intro Melody");

  startTone();

  playNote(523.25, 180);
  playNote(659.25, 180);
  playNote(783.99, 180);
  playNote(1046.50, 450);

  out->stop();
}

void endingMelody() {

  Serial.println("Playing ending...");

  lcdStatus("TTS SYSTEM", "Ending Melody");

  startTone();

  playNote(783.99, 200);
  playNote(523.25, 450);

  out->stop();
}

// ======================================
// URL ENCODE
// ======================================

String urlEncode(const String &text) {

  String encoded = "";

  for (int i = 0; i < text.length(); i++) {

    char c = text.charAt(i);

    if (
      (c >= 'a' && c <= 'z') ||
      (c >= 'A' && c <= 'Z') ||
      (c >= '0' && c <= '9')
    ) {

      encoded += c;

    } else {

      char hex[4];

      sprintf(hex, "%%%02X", (unsigned char)c);

      encoded += hex;
    }
  }

  return encoded;
}

// ======================================
// DOWNLOAD TTS TO LITTLEFS
// ======================================

bool downloadTTS(const String &text) {

  lcdStatus("Downloading...", "Google TTS");

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;

  http.setUserAgent("Mozilla/5.0");

  String url =
    "https://translate.google.com/translate_tts"
    "?ie=UTF-8&client=tw-ob&tl=id&q=" +
    urlEncode(text);

  if (!http.begin(client, url)) {

    Serial.println("HTTP begin failed");

    return false;
  }

  int code = http.GET();

  if (code != HTTP_CODE_OK) {

    Serial.printf("HTTP Error: %d\n", code);

    http.end();

    return false;
  }

  File file = LittleFS.open("/voice.mp3", "w");

  if (!file) {

    Serial.println("Gagal membuka file LittleFS");

    http.end();

    return false;
  }

  WiFiClient *stream = http.getStreamPtr();

  uint8_t buffer[1024];

  unsigned long lastDataTime = millis();

  while (http.connected() || stream->available()) {

    size_t available = stream->available();

    if (available > 0) {

      size_t toRead = min(
        available,
        sizeof(buffer)
      );

      int len = stream->readBytes(buffer, toRead);

      if (len > 0) {

        file.write(buffer, len);

        lastDataTime = millis();
      }

    } else {

      if (millis() - lastDataTime > 10000) {
        break;
      }

      delay(1);
    }
  }

  file.close();

  http.end();

  File check = LittleFS.open("/voice.mp3", "r");

  if (!check) {
    return false;
  }

  size_t fileSize = check.size();

  check.close();

  Serial.printf("MP3 size: %u bytes\n", fileSize);

  return fileSize > 100;
}

// ======================================
// PLAY MP3 + KARAOKE
// ======================================

bool playTTS() {

  AudioFileSourceLittleFS source("/voice.mp3");

  AudioGeneratorMP3 mp3;

  if (!mp3.begin(&source, out)) {

    Serial.println("MP3 initialization failed");

    lcdStatus("AUDIO ERROR", "MP3 failed");

    return false;
  }

  Serial.println("Playing TTS...");

  startKaraoke(karaokeText);

  while (mp3.isRunning()) {

    if (!mp3.loop()) {
      mp3.stop();
      break;
    }

    // LCD berjalan selama audio diputar
    updateKaraoke();

    yield();
  }

  mp3.stop();

  return true;
}

// ======================================
// SPEAK
// ======================================

void speak(const String &text) {

  Serial.println();
  Serial.println("========================");
  Serial.println("TTS: " + text);
  Serial.println("========================");

  karaokeText = text;

  // Download audio
  if (!downloadTTS(text)) {

    Serial.println("Download gagal!");

    lcdStatus("TTS ERROR", "Download gagal");

    delay(2000);

    lcdStatus("TTS READY", "Ketik di Serial");

    return;
  }

  // Intro melody
  introMelody();

  // Play voice + karaoke
  bool success = playTTS();

  // Ending melody
  if (success) {

    endingMelody();

    Serial.println("TTS selesai!");

    lcdStatus("TTS SELESAI", "Thank You!");

  } else {

    lcdStatus("TTS ERROR", "Playback gagal");
  }

  delay(2000);

  lcdStatus("TTS READY", "Ketik di Serial");
}

// ======================================
// SETUP
// ======================================

void setup() {

  Serial.begin(115200);

  delay(1000);

  // LCD
  Wire.begin(LCD_SDA, LCD_SCL);

  lcd.init();
  lcd.backlight();

  lcdStatus("ESP32 TTS", "Initializing...");

  // LittleFS
  if (!LittleFS.begin(true)) {

    Serial.println("LittleFS gagal!");

    lcdStatus("FILESYSTEM", "Mount Failed");

    while (true) {
      delay(1000);
    }
  }

  // WiFi
  lcdStatus("Connecting WiFi", "Please wait...");

  WiFi.begin(ssid, password);

  Serial.print("Connecting WiFi");

  while (WiFi.status() != WL_CONNECTED) {

    delay(500);

    Serial.print(".");
  }

  Serial.println();

  Serial.println("WiFi Connected!");

  Serial.println(WiFi.localIP());

  lcdStatus("WiFi Connected", "ESP32 Online");

  delay(1500);

  // Audio
  out = new AudioOutputI2S();

  out->SetPinout(
    I2S_BCLK,
    I2S_LRC,
    I2S_DOUT
  );

  out->SetGain(AUDIO_GAIN);

  lcdStatus("AUDIO READY", "Volume: 100%");

  delay(1500);

  lcdStatus("TTS READY", "Ketik di Serial");

  Serial.println();
  Serial.println("Ketik kalimat di Serial Monitor:");
}

// ======================================
// LOOP
// ======================================

void loop() {

  while (Serial.available()) {

    char c = Serial.read();

    if (c == '\n') {

      inputText.trim();

      if (inputText.length() > 0) {

        speak(inputText);
      }

      inputText = "";

    } else if (c != '\r') {

      inputText += c;
    }
  }
}
