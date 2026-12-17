#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "MAX30105.h"
#include "heartRate.h"  // Library untuk deteksi peak

// -----------------------------------------
// KONFIGURASI PIN
// -----------------------------------------
#define I2C_SDA 21
#define I2C_SCL 22
#define INT_PIN 4

// -----------------------------------------
// INISIALISASI OBJEK
// -----------------------------------------
LiquidCrystal_I2C lcd(0x27, 20, 2);
MAX30105 particleSensor;

// -----------------------------------------
// VARIABEL BPM
// -----------------------------------------
const int RATE_SIZE = 4;  // Jumlah sampel untuk averaging
float rates[RATE_SIZE];
int rateSpot = 0;
long lastBeat = 0;
float beatsPerMinute = 0;
int beatAvg = 0;

// Buffer untuk deteksi
uint32_t irValue = 0;
uint32_t redValue = 0;

// Timer untuk update display
unsigned long lastDisplayUpdate = 0;
const unsigned long DISPLAY_INTERVAL = 300; // Update setiap 300ms

// Status
bool fingerDetected = false;
unsigned long fingerDetectedTime = 0;
bool firstBeatDetected = false;

void setup() {
  Serial.begin(115200);
  Serial.println("\n=== BPM Monitor Starting ===");

  // Inisialisasi I2C
  Wire.begin(I2C_SDA, I2C_SCL);

  // Inisialisasi LCD
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("  BPM Monitor  ");
  lcd.setCursor(0, 1);
  lcd.print("  Starting...  ");
  delay(1500);

  // Inisialisasi Sensor
  if (!particleSensor.begin(Wire, I2C_SPEED_FAST)) {
    Serial.println("ERROR: MAX30102 tidak ditemukan!");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("SENSOR ERROR!");
    lcd.setCursor(0, 1);
    lcd.print("Cek Kabel");
    while (1);
  }

  // Konfigurasi Sensor
  configureSensor();

  // Tampilan awal
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Tempelkan Jari!");
  lcd.setCursor(0, 1);
  lcd.print("================");
  
  Serial.println("Sistem siap. Tempelkan jari ke sensor.");
  Serial.println("Tips: Tempelkan jari dengan lembut dan diam.");
  Serial.println("Tunggu 10-15 detik untuk hasil stabil.");
}

void configureSensor() {
  // Setup MAX30102
  byte ledBrightness = 0x1F;  // 31/255
  byte sampleAverage = 4;      // Averaging 4 samples
  byte ledMode = 2;            // Red + IR
  int sampleRate = 100;        // 100 samples per second
  int pulseWidth = 411;        // 411us pulse width
  int adcRange = 4096;         // 16-bit ADC
  
  particleSensor.setup(ledBrightness, sampleAverage, ledMode, sampleRate, pulseWidth, adcRange);
  
  // Set amplitudo LED (coba tingkatkan jika sinyal lemah)
  particleSensor.setPulseAmplitudeRed(0x1F);
  particleSensor.setPulseAmplitudeIR(0x1F);
  
  Serial.println("Sensor configured successfully!");
}

void loop() {
  // Baca data dari sensor
  readSensorData();
  
  // Update display secara periodik
  if (millis() - lastDisplayUpdate >= DISPLAY_INTERVAL) {
    updateDisplay();
    lastDisplayUpdate = millis();
  }
  
  delay(10); // Delay kecil untuk stabilitas
}

void readSensorData() {
  // Baca nilai IR
  irValue = particleSensor.getIR();
  
  // Deteksi jari (threshold 50.000)
  if (irValue > 50000) {
    if (!fingerDetected) {
      fingerDetected = true;
      fingerDetectedTime = millis();
      firstBeatDetected = false;
      Serial.println("=== Jari Terdeteksi! ===");
      Serial.print("Nilai IR: ");
      Serial.println(irValue);
      Serial.println("Mulai pengukuran... Tunggu 5-10 detik");
    }
    
    // Proses deteksi BPM
    processHeartRate();
    
  } else {
    if (fingerDetected) {
      fingerDetected = false;
      beatAvg = 0;
      beatsPerMinute = 0;
      firstBeatDetected = false;
      Serial.println("=== Jari Dilepas ===");
      
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Tempelkan Jari!");
      lcd.setCursor(0, 1);
      lcd.print("================");
    }
  }
}

void processHeartRate() {
  // Gunakan library heartRate.h untuk deteksi peak
  if (checkForBeat(irValue)) {
    long delta = millis() - lastBeat;
    lastBeat = millis();
    
    // Hitung BPM
    if (delta > 0) {
      beatsPerMinute = 60.0 / (delta / 1000.0);
      
      // Filter nilai yang masuk akal (30-220 BPM)
      if (beatsPerMinute > 30 && beatsPerMinute < 220) {
        // Simpan ke history
        rates[rateSpot++] = beatsPerMinute;
        rateSpot %= RATE_SIZE;
        
        // Hitung rata-rata
        float sum = 0;
        int count = 0;
        for (int i = 0; i < RATE_SIZE; i++) {
          if (rates[i] > 0) {
            sum += rates[i];
            count++;
          }
        }
        
        if (count > 0) {
          beatAvg = round(sum / count);
          firstBeatDetected = true;
          
          // Debug di Serial
          Serial.print("BPM: ");
          Serial.print(beatAvg);
          Serial.print(" | Delta: ");
          Serial.print(delta);
          Serial.println("ms");
        }
      }
    }
  }
}

void updateDisplay() {
  // Baris 0: BPM
  lcd.setCursor(0, 0);
  lcd.print("BPM: ");
  
  if (fingerDetected && firstBeatDetected && beatAvg > 0) {
    // Tampilkan BPM
    if (beatAvg < 100) lcd.print(" ");
    lcd.print(beatAvg);
    lcd.print(" bpm  ");
    
    // Baris 1: Status
    lcd.setCursor(0, 1);
    lcd.print("Stabil          ");
    
  } else if (fingerDetected) {
    // Jari terdeteksi tapi belum ada BPM
    lcd.print("--- bpm  ");
    
    lcd.setCursor(0, 1);
    lcd.print("Mengukur...");
    
    // Tampilkan progress bar
    lcd.setCursor(11, 1);
    static int dotPos = 0;
    dotPos = (dotPos + 1) % 12;
    for (int i = 0; i < 9; i++) {
      if (i < dotPos % 9) {
        lcd.print(".");
      } else {
        lcd.print(" ");
      }
    }
    
  } else {
    // Tidak ada jari
    lcd.print("--- bpm  ");
    lcd.setCursor(0, 1);
    lcd.print("Tempelkan Jari! ");
  }
}
