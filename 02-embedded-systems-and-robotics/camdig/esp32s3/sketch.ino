/*
 * ============================================================
 * ESP32-S3 CAM (FREENOVE) - KAMERA + TFT ST7735 + SD CARD + FLASH
 * Kamera dipasang MENYAMPING, tampilan layar PENUH (rotasi 90)
 *
 * TFT   : CS=21  RST=14  A0/DC=2  SDA(MOSI)=47  SCK=48
 * Tombol: SHUTTER=1  B=41 (filter/prev)  C=42 (galeri/next)
 * SD    : SD_MMC 1-bit  CLK=39  CMD=38  D0=40
 * FLASH : GPIO 3 -> resistor 220R -> LED -> GND
 *
 * Tahan B (live) : flash saat foto ON/OFF
 * Tahan C (live) : senter (torch) ON/OFF
 *
 * Library : Adafruit_GFX, Adafruit_ST7735, TJpg_Decoder
 * Board   : ESP32S3 Dev Module, PSRAM: OPI PSRAM, Flash 16MB
 * ============================================================
 */

#include <SPI.h>
#include <FS.h>
#include <SD_MMC.h>
#include <vector>
#include <algorithm>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <TJpg_Decoder.h>
#include "esp_camera.h"

// ============================================================
// TFT
// ============================================================
#define TFT_SCLK 48
#define TFT_MOSI 47
#define TFT_CS   21
#define TFT_DC   2     // pin "A0" di modul TFT
#define TFT_RST  14

Adafruit_ST7735 tft(TFT_CS, TFT_DC, TFT_RST);

// ============================================================
// TOMBOL & FLASH
// ============================================================
#define BTN_SHUTTER 1
#define BTN_B       41   // live: filter | galeri: sebelumnya | TAHAN: flash saat foto
#define BTN_C       42   // live: galeri | galeri: berikutnya | TAHAN: senter
#define FLASH_PIN   3    // LED flash eksternal
#define LONG_MS     600  // lama tahan untuk "tekan lama"

// ============================================================
// SD CARD (Freenove ESP32-S3, mode SD_MMC 1-bit)
// ============================================================
#define SD_CLK 39
#define SD_CMD 38
#define SD_D0  40

// ============================================================
// PIN KAMERA (Freenove ESP32-S3)
// ============================================================
#define PWDN_GPIO_NUM     -1
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM     15
#define SIOD_GPIO_NUM     4
#define SIOC_GPIO_NUM     5
#define Y9_GPIO_NUM       16
#define Y8_GPIO_NUM       17
#define Y7_GPIO_NUM       18
#define Y6_GPIO_NUM       12
#define Y5_GPIO_NUM       10
#define Y4_GPIO_NUM       8
#define Y3_GPIO_NUM       9
#define Y2_GPIO_NUM       11
#define VSYNC_GPIO_NUM    6
#define HREF_GPIO_NUM     7
#define PCLK_GPIO_NUM     13

// Flip/mirror di sensor (tambahan setelah rotasi software)
#define CAM_VFLIP   0
#define CAM_HMIRROR 0

// ============================================================
// KONFIGURASI
// ============================================================
#define LIVE_SIZE    FRAMESIZE_QVGA   // 320x240
#define LIVE_SCALE   1                // decode penuh 320x240
#define PHOTO_SIZE   FRAMESIZE_VGA    // 640x480
#define PHOTO_SCALE  2                // decode 1/2 -> 320x240
#define LIVE_QUALITY  15              // makin kecil = makin bagus
#define PHOTO_QUALITY 10

#define IMG_H 120                     // tinggi area gambar, sisanya status bar
#define PHOTO_DIR "/photos"

// ============================================================
// ROTASI 90 DERAJAT + LAYAR PENUH
// Sumber hasil decode selalu 320x240, setelah diputar 240x320.
// FIT_STRETCH 0 = penuhi lebar layar, atas-bawah dipotong (proporsi benar)
// FIT_STRETCH 1 = seluruh gambar ditarik memenuhi layar (agak gepeng)
// ============================================================
#define ROT_CW        1      // 1 = putar searah jarum jam, 0 = berlawanan
#define FIT_STRETCH   0
#define SRC_W         320
#define SRC_H         240
#define VIEW_W        160
#define VIEW_H        IMG_H

#if ROT_CW || 1
  #define RW SRC_H           // lebar setelah rotasi (240)
  #define RH SRC_W           // tinggi setelah rotasi (320)
#endif
#define OUT_W  VIEW_W
#if FIT_STRETCH
  #define OUT_H VIEW_H
#else
  #define OUT_H ((RH * VIEW_W) / RW)   // 213, bagian lebih dipotong
#endif
#define OFF_X  ((VIEW_W - OUT_W) / 2)
#define OFF_Y  ((VIEW_H - OUT_H) / 2)  // negatif = dipotong atas-bawah

// ============================================================
// STATE
// ============================================================
enum Mode { MODE_LIVE, MODE_GALLERY };
Mode mode = MODE_LIVE;

const uint8_t effects[] = {0, 1, 2, 6};            // normal, negatif, grayscale, sepia
const char* effectNames[] = {"NORMAL", "NEGATIF", "GRAY", "SEPIA"};
int effectIdx = 0;

bool sdOk = false;
bool flashAuto = true;     // flash menyala saat foto diambil
bool torchOn = false;      // senter menyala terus
std::vector<uint16_t> photoNums;
uint16_t nextNum = 1;
int galleryIdx = 0;

struct Button {
  uint8_t pin;
  bool lastState;
  unsigned long lastChange;
  unsigned long downAt;
  bool longFired;
};
Button btnS = {BTN_SHUTTER, HIGH, 0, 0, false};
Button btnF = {BTN_B, HIGH, 0, 0, false};
Button btnG = {BTN_C, HIGH, 0, 0, false};

// Return: 0 = tidak ada, 1 = tekan singkat (saat dilepas), 2 = tekan lama
uint8_t btnEvent(Button &b) {
  bool s = digitalRead(b.pin);
  unsigned long now = millis();
  if (s != b.lastState && now - b.lastChange > 40) {
    b.lastChange = now;
    b.lastState = s;
    if (s == LOW) {
      b.downAt = now;
      b.longFired = false;
    } else if (!b.longFired) {
      return 1;
    }
  }
  if (b.lastState == LOW && !b.longFired && now - b.downAt >= LONG_MS) {
    b.longFired = true;
    return 2;
  }
  return 0;
}

void setFlash(bool on) {
  digitalWrite(FLASH_PIN, on ? HIGH : LOW);
}

// ============================================================
// CALLBACK TJpg_Decoder + ROTASI + SKALA (cover/stretch)
// Tiap blok sumber dipetakan ke area tujuan, hanya piksel yang
// terlihat di layar yang dihitung (lebih cepat).
// ============================================================
static inline int cdiv(int a, int b) { return (a + b - 1) / b; }

bool tft_output(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t* bitmap) {
  static uint16_t rb[20 * 20];

  // Blok sumber -> koordinat setelah rotasi
  int rx0, rx1, ry0, ry1;
  if (ROT_CW) {
    rx0 = SRC_H - (y + h); rx1 = SRC_H - 1 - y;
    ry0 = x;               ry1 = x + w - 1;
  } else {
    rx0 = y;               rx1 = y + h - 1;
    ry0 = SRC_W - (x + w); ry1 = SRC_W - 1 - x;
  }

  // Rentang piksel tujuan (sudah diskala)
  int dx0 = cdiv(rx0 * OUT_W, RW);
  int dx1 = cdiv((rx1 + 1) * OUT_W, RW) - 1;
  int dy0 = cdiv(ry0 * OUT_H, RH);
  int dy1 = cdiv((ry1 + 1) * OUT_H, RH) - 1;

  // Potong ke area layar
  int cx0 = max(dx0, -OFF_X);
  int cx1 = min(dx1, VIEW_W - 1 - OFF_X);
  int cy0 = max(dy0, -OFF_Y);
  int cy1 = min(dy1, VIEW_H - 1 - OFF_Y);
  if (cx1 < cx0 || cy1 < cy0) return 1;

  int dw = cx1 - cx0 + 1;
  int dh = cy1 - cy0 + 1;
  if (dw > 20 || dh > 20) return 1;

  for (int j = 0; j < dh; j++) {
    int ry = (cy0 + j) * RH / OUT_H;
    for (int i = 0; i < dw; i++) {
      int rx = (cx0 + i) * RW / OUT_W;
      int sx, sy;
      if (ROT_CW) { sx = ry;             sy = SRC_H - 1 - rx; }
      else        { sx = SRC_W - 1 - ry; sy = rx; }
      rb[j * dw + i] = bitmap[(sy - y) * w + (sx - x)];
    }
  }

  tft.drawRGBBitmap(OFF_X + cx0, OFF_Y + cy0, rb, dw, dh);
  return 1;
}

// ============================================================
// STATUS BAR
// ============================================================
void drawStatus(const char* left, const char* right) {
  tft.fillRect(0, IMG_H, tft.width(), tft.height() - IMG_H, ST77XX_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(2, IMG_H + 1);
  tft.print(left);
  tft.setTextColor(ST77XX_YELLOW);
  int w = strlen(right) * 6;
  tft.setCursor(tft.width() - w - 2, IMG_H + 1);
  tft.print(right);
}

void drawLiveStatus() {
  char buf[32];
  snprintf(buf, sizeof(buf), "LIVE%s%s",
           sdOk ? "" : " NOSD",
           torchOn ? " TORCH" : (flashAuto ? " FLASH" : ""));
  drawStatus(buf, effectNames[effectIdx]);
}

void drawGalleryStatus() {
  if (photoNums.empty()) {
    drawStatus("GALERI", "kosong");
  } else {
    char buf[24];
    snprintf(buf, sizeof(buf), "%d/%d", galleryIdx + 1, (int)photoNums.size());
    drawStatus("GALERI", buf);
  }
}

// ============================================================
// SPLASH SCREEN (singkat)
// ============================================================
void splashScreen() {
  uint16_t colors[] = {ST77XX_RED, ST77XX_GREEN, ST77XX_BLUE, ST77XX_YELLOW};
  for (int c = 0; c < 4; c++) {
    for (int x = 0; x < tft.width(); x += 8) {
      tft.fillRect(x, 0, 8, tft.height(), colors[c]);
      delay(4);
    }
  }
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextColor(ST77XX_CYAN);
  tft.setTextSize(3);
  tft.setCursor(20, 25);
  tft.println("CAMDIG");
  tft.setTextColor(ST77XX_GREEN);
  tft.setCursor(20, 55);
  tft.println("Paceenihh");
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(1);
  tft.setCursor(20, 95);
  tft.println("ESP32-S3 Camera v3.3");
  delay(1200);
  tft.fillScreen(ST77XX_BLACK);
}

// ============================================================
// SD CARD
// ============================================================
void makePath(char* out, size_t n, uint16_t num) {
  snprintf(out, n, PHOTO_DIR "/IMG_%04u.jpg", num);
}

bool initSD() {
  SD_MMC.setPins(SD_CLK, SD_CMD, SD_D0);
  if (!SD_MMC.begin("/sdcard", true)) {   // true = mode 1-bit
    Serial.println("SD mount GAGAL");
    return false;
  }
  if (SD_MMC.cardType() == CARD_NONE) {
    Serial.println("SD card tidak terdeteksi");
    return false;
  }
  if (!SD_MMC.exists(PHOTO_DIR)) SD_MMC.mkdir(PHOTO_DIR);

  photoNums.clear();
  File dir = SD_MMC.open(PHOTO_DIR);
  if (dir) {
    File f = dir.openNextFile();
    while (f) {
      if (!f.isDirectory()) {
        const char* name = strrchr(f.name(), '/');
        name = name ? name + 1 : f.name();
        unsigned int num;
        if (sscanf(name, "IMG_%u.jpg", &num) == 1) photoNums.push_back(num);
      }
      f.close();
      f = dir.openNextFile();
    }
    dir.close();
  }
  std::sort(photoNums.begin(), photoNums.end());
  nextNum = photoNums.empty() ? 1 : photoNums.back() + 1;

  Serial.printf("SD OK: %llu MB, %d foto\n",
                SD_MMC.cardSize() / (1024 * 1024), (int)photoNums.size());
  return true;
}

// ============================================================
// KAMERA
// ============================================================
bool initCamera() {
  camera_config_t config = {};
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;
  config.pin_d0       = Y2_GPIO_NUM;
  config.pin_d1       = Y3_GPIO_NUM;
  config.pin_d2       = Y4_GPIO_NUM;
  config.pin_d3       = Y5_GPIO_NUM;
  config.pin_d4       = Y6_GPIO_NUM;
  config.pin_d5       = Y7_GPIO_NUM;
  config.pin_d6       = Y8_GPIO_NUM;
  config.pin_d7       = Y9_GPIO_NUM;
  config.pin_xclk     = XCLK_GPIO_NUM;
  config.pin_pclk     = PCLK_GPIO_NUM;
  config.pin_vsync    = VSYNC_GPIO_NUM;
  config.pin_href     = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn     = PWDN_GPIO_NUM;
  config.pin_reset    = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size   = FRAMESIZE_UXGA;   // init ukuran terbesar, lalu diturunkan
  config.jpeg_quality = LIVE_QUALITY;
  config.fb_count     = 2;
  config.grab_mode    = CAMERA_GRAB_LATEST;
  config.fb_location  = CAMERA_FB_IN_PSRAM;

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init GAGAL: 0x%x\n", err);
    return false;
  }

  sensor_t* s = esp_camera_sensor_get();
  if (s) {
    s->set_framesize(s, LIVE_SIZE);
    s->set_quality(s, LIVE_QUALITY);
    s->set_vflip(s, CAM_VFLIP);
    s->set_hmirror(s, CAM_HMIRROR);
  }
  return true;
}

void applyEffect() {
  sensor_t* s = esp_camera_sensor_get();
  if (s) s->set_special_effect(s, effects[effectIdx]);
}

void discardFrames(int n) {
  for (int i = 0; i < n; i++) {
    camera_fb_t* fb = esp_camera_fb_get();
    if (fb) esp_camera_fb_return(fb);
  }
}

// ============================================================
// TAMPILKAN FOTO DARI SD
// ============================================================
bool showPhotoFile(uint16_t num) {
  char path[40];
  makePath(path, sizeof(path), num);
  TJpgDec.setJpgScale(PHOTO_SCALE);
  JRESULT r = TJpgDec.drawFsJpg(0, 0, path, SD_MMC);
  TJpgDec.setJpgScale(LIVE_SCALE);
  return r == JDR_OK;
}

// ============================================================
// AMBIL FOTO -> SIMPAN KE SD (dengan flash)
// ============================================================
void takePhoto() {
  if (!sdOk) {
    drawStatus("TIDAK ADA SD", "!");
    delay(900);
    drawLiveStatus();
    return;
  }

  drawStatus("MENYIMPAN...", "");

  bool useFlash = flashAuto && !torchOn;
  if (useFlash) setFlash(true);

  sensor_t* s = esp_camera_sensor_get();
  s->set_framesize(s, PHOTO_SIZE);
  s->set_quality(s, PHOTO_QUALITY);
  delay(useFlash ? 200 : 100);
  discardFrames(2);

  camera_fb_t* fb = esp_camera_fb_get();
  if (useFlash) setFlash(false);
  bool ok = false;

  if (fb) {
    char path[40];
    makePath(path, sizeof(path), nextNum);
    File f = SD_MMC.open(path, FILE_WRITE);
    if (f) {
      size_t written = f.write(fb->buf, fb->len);
      f.close();
      ok = (written == fb->len);
      Serial.printf("Simpan %s: %u byte (%s)\n", path, (unsigned)fb->len, ok ? "OK" : "GAGAL");
    }
    esp_camera_fb_return(fb);
  }

  s->set_framesize(s, LIVE_SIZE);
  s->set_quality(s, LIVE_QUALITY);
  delay(50);
  discardFrames(2);

  if (ok) {
    uint16_t saved = nextNum;
    photoNums.push_back(saved);
    nextNum++;
    galleryIdx = photoNums.size() - 1;

    tft.fillRect(0, 0, tft.width(), IMG_H, ST77XX_WHITE);   // efek kilat
    delay(60);
    showPhotoFile(saved);

    char buf[24];
    snprintf(buf, sizeof(buf), "#%u", saved);
    drawStatus("TERSIMPAN", buf);
    delay(1000);
  } else {
    drawStatus("GAGAL SIMPAN", "!");
    delay(1000);
  }
  drawLiveStatus();
}

// ============================================================
// GALERI
// ============================================================
void showGallery() {
  if (photoNums.empty()) {
    tft.fillRect(0, 0, tft.width(), IMG_H, ST77XX_BLACK);
    tft.setTextColor(ST77XX_WHITE);
    tft.setTextSize(1);
    tft.setCursor(30, 55);
    tft.print("Belum ada foto");
  } else {
    if (!showPhotoFile(photoNums[galleryIdx])) {
      tft.fillRect(0, 0, tft.width(), IMG_H, ST77XX_BLACK);
      tft.setTextColor(ST77XX_RED);
      tft.setTextSize(1);
      tft.setCursor(30, 55);
      tft.print("File rusak");
    }
  }
  drawGalleryStatus();
}

// ============================================================
// SETUP
// ============================================================
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== ESP32-S3 CAMERA + SD + FLASH ===");
  Serial.printf("PSRAM: %u byte, bebas: %u\n", ESP.getPsramSize(), ESP.getFreePsram());

  pinMode(BTN_SHUTTER, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);
  pinMode(BTN_C, INPUT_PULLUP);
  pinMode(FLASH_PIN, OUTPUT);
  setFlash(false);

  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(3);   // 160x128
  tft.fillScreen(ST77XX_BLACK);

  TJpgDec.setJpgScale(LIVE_SCALE);
  TJpgDec.setSwapBytes(false);
  TJpgDec.setCallback(tft_output);

  splashScreen();

  if (!psramFound()) {
    tft.setTextColor(ST77XX_RED);
    tft.setTextSize(1);
    tft.setCursor(5, 40);
    tft.println("PSRAM TIDAK AKTIF!");
    tft.setCursor(5, 55);
    tft.println("Tools > PSRAM > OPI");
    while (true) delay(1000);
  }

  sdOk = initSD();
  if (!sdOk) {
    tft.setTextColor(ST77XX_YELLOW);
    tft.setTextSize(1);
    tft.setCursor(20, 55);
    tft.println("SD card tidak ada");
    delay(1200);
    tft.fillScreen(ST77XX_BLACK);
  }

  if (!initCamera()) {
    tft.setTextColor(ST77XX_RED);
    tft.setTextSize(2);
    tft.setCursor(10, 40);
    tft.println("CAM ERROR");
    while (true) delay(1000);
  }

  applyEffect();
  drawLiveStatus();
}

// ============================================================
// LOOP
// ============================================================
void loop() {
  uint8_t eS = btnEvent(btnS);
  uint8_t eF = btnEvent(btnF);
  uint8_t eG = btnEvent(btnG);

  if (mode == MODE_LIVE) {
    if (eS == 1) {
      takePhoto();
    } else if (eF == 1) {
      effectIdx = (effectIdx + 1) % 4;
      applyEffect();
      drawLiveStatus();
    } else if (eF == 2) {                 // tahan B: flash saat foto ON/OFF
      flashAuto = !flashAuto;
      drawLiveStatus();
    } else if (eG == 2) {                 // tahan C: senter ON/OFF
      torchOn = !torchOn;
      setFlash(torchOn);
      drawLiveStatus();
    } else if (eG == 1) {                 // tekan C: buka galeri
      torchOn = false;
      setFlash(false);
      mode = MODE_GALLERY;
      if (!photoNums.empty()) galleryIdx = photoNums.size() - 1;
      showGallery();
      return;
    }

    camera_fb_t* fb = esp_camera_fb_get();
    if (fb) {
      TJpgDec.drawJpg(0, 0, fb->buf, fb->len);
      esp_camera_fb_return(fb);
    }
  }
  else { // MODE_GALLERY
    if (eS == 1) {
      mode = MODE_LIVE;
      tft.fillScreen(ST77XX_BLACK);
      drawLiveStatus();
    } else if (eF == 1 && !photoNums.empty()) {
      galleryIdx = (galleryIdx + photoNums.size() - 1) % photoNums.size();
      showGallery();
    } else if (eG == 1 && !photoNums.empty()) {
      galleryIdx = (galleryIdx + 1) % photoNums.size();
      showGallery();
    }
    delay(10);
  }
}
