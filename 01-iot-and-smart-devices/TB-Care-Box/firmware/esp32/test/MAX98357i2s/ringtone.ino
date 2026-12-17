#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <AudioFileSourcePROGMEM.h>
#include <AudioGeneratorMP3.h>
#include <AudioOutputI2S.h>
#include <math.h>

const char* ssid     = "FRISS";
const char* password = "mamahfris";

#define I2S_BCLK 26
#define I2S_LRC  27
#define I2S_DOUT 32

AudioOutputI2S *out = nullptr;
String inputText = "";

// ============== MELODI ==============
void playNote(float freq, int ms) {
  const int rate = 44100;
  int total = rate * ms / 1000;

  for (int i = 0; i < total; i++) {
    float t = (float)i / rate;
    float env = min(1.0f, i / 400.0f) * (1.0f - (float)i / total);  // fade in & out
    int16_t v = (int16_t)(sinf(2 * PI * freq * t) * env * 10000);
    int16_t sample[2] = { v, v };
    while (!out->ConsumeSample(sample)) delay(1);
  }
}

void startTone() {
  out->SetRate(44100);
  out->SetChannels(2);
  out->begin();
}

void introMelody() {
  startTone();
  playNote(523.25, 180);   // Do
  playNote(659.25, 180);   // Mi
  playNote(783.99, 180);   // Sol
  playNote(1046.50, 450);  // Do tinggi
  out->stop();
}

void endingMelody() {
  startTone();
  playNote(783.99, 200);   // Sol
  playNote(523.25, 450);   // Do
  out->stop();
}

// ============== TEXT TO SPEECH ==============
void play(AudioFileSource *source) {
  AudioGeneratorMP3 mp3;
  if (!mp3.begin(source, out)) {
    Serial.println("Gagal memutar audio!");
    return;
  }
  while (mp3.isRunning()) {
    if (!mp3.loop()) mp3.stop();
    yield();
  }
}

String urlEncode(const String &text) {
  String encoded = "";
  for (int i = 0; i < text.length(); i++) {
    char c = text.charAt(i);
    if (isalnum((unsigned char)c)) {
      encoded += c;
    } else {
      char hex[4];
      sprintf(hex, "%%%02X", (unsigned char)c);
      encoded += hex;
    }
  }
  return encoded;
}

bool downloadTTS(const String &text, String &audio) {
  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  http.setUserAgent("Mozilla/5.0");
  String url = "https://translate.google.com/translate_tts"
               "?ie=UTF-8&client=tw-ob&tl=id&q=" + urlEncode(text);

  if (!http.begin(client, url)) return false;

  int code = http.GET();
  if (code == HTTP_CODE_OK) audio = http.getString();
  else Serial.printf("HTTP error: %d\n", code);

  http.end();
  return audio.length() > 0;
}

void speak(const String &text) {
  Serial.println("TTS: " + text);

  // Unduh dulu, supaya tidak ada jeda setelah melodi pembuka
  String audio;
  if (!downloadTTS(text, audio)) {
    Serial.println("Gagal mengambil suara TTS!");
    return;
  }

  introMelody();

  AudioFileSourcePROGMEM voice(audio.c_str(), audio.length());
  play(&voice);

  endingMelody();
  Serial.println("Selesai. Ketik teks berikutnya:");
}

// ============== SETUP & LOOP ==============
void setup() {
  Serial.begin(115200);
  delay(1000);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected!");

  out = new AudioOutputI2S();
  out->SetPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
  out->SetGain(0.5);

  Serial.println("Ketik kalimat di Serial Monitor:");
}

void loop() {
  if (Serial.available()) {
    char c = Serial.read();
    if (c == '\n') {
      inputText.trim();
      if (inputText.length() > 0) speak(inputText);
      inputText = "";
    } else if (c != '\r') {
      inputText += c;
    }
  }
}
