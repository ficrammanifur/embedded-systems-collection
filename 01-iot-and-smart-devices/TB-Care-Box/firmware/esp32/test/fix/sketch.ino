/*
  TB CARE BOX - ESP32 DevKit V1
  Hardware: RC522 + LCD I2C 16x2 + SG90 + Active Buzzer

  MQTT: HiveMQ Public Broker
    - ESP32 : MQTT over TLS  -> broker.hivemq.com : 8883
    - Web   : MQTT over WSS  -> broker.hivemq.com : 8884/mqtt

  Topic base: carebox/pasien

  WiFi Manager:
    - First boot / no config -> AP "TBCareBox-Setup" (pass: tbcare123)
    - Buka http://192.168.4.1 untuk setup WiFi
    - Tahan tombol BOOT (GPIO0) 5 detik saat runtime -> reset WiFi

  Libraries (install via Library Manager):
    - MFRC522               (by GithubCommunity)
    - LiquidCrystal_I2C     (by Frank de Brabander)
    - ESP32Servo            (by Kevin Harrington)
    - PubSubClient          (by Nick O'Leary)
    - ArduinoJson          (by Benoit Blanchon)
    - WiFiManager           (by tzapu)

  Board: ESP32 Dev Module
*/

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>
#include <time.h>

// ======================= PIN CONFIG =======================
#define RC522_SS_PIN     5
#define RC522_RST_PIN    4
#define I2C_SDA_PIN      21
#define I2C_SCL_PIN      22
#define SERVO_PIN        13
#define BUZZER_PIN       14
#define BOOT_BUTTON_PIN  0

// ======================= CONSTANTS ========================
#define SERVO_CLOSED_DEG        0
#define SERVO_OPEN_DEG          90
#define DOOR_OPEN_MS            5000
#define UNLOCK_EARLY_MS         (10UL * 60UL * 1000UL)   // 10 menit sebelum jadwal
#define UNLOCK_LATE_MS          (30UL * 60UL * 1000UL)   // 30 menit sesudah mulai

// ======================= WIFI MANAGER =====================
#define WIFI_AP_NAME        "TBCareBox-Setup"
#define WIFI_AP_PASSWORD    "tbcare123"
#define WIFI_PORTAL_TIMEOUT 180
#define WIFI_RESET_HOLD_MS  5000

// ======================= MQTT CONFIG ======================
// HiveMQ public broker - MQTT over TLS (native)
const char*    MQTT_BROKER    = "broker.hivemq.com";
const uint16_t MQTT_PORT      = 8883;
const char*    MQTT_CLIENT_ID = "TBBOX-001";
const char*    FIRMWARE_VER   = "1.0.0";

// Topic base (HARUS sama dengan dashboard)
const char* TOPIC_STATUS       = "carebox/pasien/status";
const char* TOPIC_REQUEST      = "carebox/pasien/request";
const char* TOPIC_SYNC         = "carebox/pasien/sync";
const char* TOPIC_LOG_ACCESS   = "carebox/pasien/access";
const char* TOPIC_LOG_DENIED   = "carebox/pasien/denied";
const char* TOPIC_SCAN_RESULT  = "carebox/pasien/scan_result";

// ======================= TZ ================================
const char* TZ_INFO = "WIB-7";

// ======================= ROOT CA (ISRG Root X1) ============
static const char ROOT_CA[] PROGMEM = R"EOF(
-----BEGIN CERTIFICATE-----
MIIFazCCA1OgAwIBAgIRAIIQz7DSQONZRGPgu2OCiwAwDQYJKoZIhvcNAQELBQAw
TzELMAkGA1UEBhMCVVMxKTAnBgNVBAoTIEludGVybmV0IFNlY3VyaXR5IFJlc2Vh
cmNoIEdyb3VwMRUwEwYDVQQDEwxJU1JHIFJvb3QgWDEwHhcNMTUwNjA0MTEwNDM4
WhcNMzUwNjA0MTEwNDM4WjBPMQswCQYDVQQGEwJVUzEpMCcGA1UEChMgSW50ZXJu
ZXQgU2VjdXJpdHkgUmVzZWFyY2ggR3JvdXAxFTATBgNVBAMTDElTUkcgUm9vdCBY
MTCCAiIwDQYJKoZIhvcNAQEBBQADggIPADCCAgoCggIBAK3oJHP0FDfzm54rVygc
h77ct984kIxuPOZXoHj3dcKi/vVqbvYATyjb3miGbESTtrFj/RQSa78f0uoxmyF+
0TM8ukj13Xnfs7j/EvEhmkvBioZxaUpmZmyPfjxwv60pIgbz5MDmgK7iS4+3mX6U
A5/TR5d8mUgjU+g4rk8Kb4Mu0UlXjIB0ttov0DiNewNwIRt18jA8+o+u3dpjq+sW
T8KOEUt+zwvo/7V3LvSye0rgTBIlDHCNAymg4VMk7BPZ7hm/ELNKjD+Jo2FR3qyH
B5T0Y3HsLuJvW5iB4YlcNHlsdu87kGJ55tukmi8mxdAQ4Q7e2RCOFvu396j3x+UC
B5iPNgiV5+I3lg02dZ77DnKxHZu8A/lJBdiB3QW0KtZB6awBdpUKD9jf1b0SHzUv
KBds0pjBqAlkd25HN7rOrFleaJ1/ctaJxQZBKT5ZPt0m9STJEadao0xAH0ahmbWn
OlFuhjuefXKnEgV4We0+UXgVCwOPjdAvBbI+e0ocS3MFEvzG6uBQE3xDk3SzynTn
jh8BCNAw1FtxNrQHusEwMFxIt4I7mKZ9YIqioymCzLq9gwQbooMDQaHWBfEbwrbw
qHyGO0aoSCqI3Haadr8faqU9GY/rOPNk3sgrDQoo//fb4hVC1CLQJ13hef4Y53CI
rU7m2Ys6xt0nUW7/vGT1M0NPAgMBAAGjQjBAMA4GA1UdDwEB/wQEAwIBBjAPBgNV
HRMBAf8EBTADAQH/MB0GA1UdDgQWBBR5tFnme7bl5AFzgAiIyBpY9umbbjANBgkq
hkiG9w0BAQsFAAOCAgEAVR9YqbyyqFDQDLHYGmkgJykIrGF1XIpu+ILlaS/V9lZL
ubhzEFnTIZd+50xx+7LSYK05qAvqFyFWhfFQDlnrzuBZ6brJFe+GnY+EgPbk6ZGQ
3BebYhtF8GaV0nxvwuo77x/Py9auJ/GpsMiu/X1+mvoiBOv/2X/qkSsisRcOj/KK
NFtY2PwByVS5uCbMiogziUwthDyC3+6WVwW6LLv3xLfHTjuCvjHIInNzktHCgKQ5
ORAzI4JMPJ+GslWYHb4phowim57iaztXOoJwTdwJx4nLCgdNbOhdjsnvzqvHu7Ur
TkXWssdpVrHBawXYBMTYZxK3WV4QQze8w37lL5PCKb1OLJ64PHjvJQEb3blyGztD
9Nf6l0nUJ4RBH2eqaESZCEHI3U1Yb8bjX9PzR7Z7B6O35kG3xv0n0mhRkYwQyv7V
U1d8n1A3WrJjBj3mXkq8r3t6O1bY0F9j7l6pXQ8f2c8j7Yk8b6xZ5Yp7bY0pY
-----END CERTIFICATE-----
)EOF";

// ======================= GLOBALS ==========================
WiFiClientSecure secureClient;
PubSubClient     mqtt(secureClient);
WiFiManager      wifiManager;

MFRC522          rfid(RC522_SS_PIN, RC522_RST_PIN);
LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo            doorServo;

bool wifiConnected = false;
bool mqttConnected = false;
bool timeSynced    = false;
bool doorIsOpen    = false;
bool scanMode      = false;          // mode registrasi RFID
unsigned long doorOpenedAt     = 0;
unsigned long bootBtnPressedAt = 0;
unsigned long scanModeStartedAt = 0;

// ======================= DATA CACHE =======================
struct Patient {
  String uid;
  String name;
  String patientId;
  bool   active;
};
struct Schedule {
  String patientId;
  time_t startUnix;
  time_t endUnix;
  String medicine;
};

Patient  patients[32];
uint8_t  patientCount = 0;
Schedule schedules[64];
uint8_t  scheduleCount = 0;

// ======================= PROTOTYPES =======================
void initWiFi();
void initMQTT();
void mqttReconnect();
void mqttCallback(char* topic, byte* payload, unsigned int len);
void syncTime();
void handleBootButton();
void showLCD(const String& l1, const String& l2);
void beep(int times);
void openDoor();
void closeDoor();
void logAccess(const String& uid, const String& patientId, const String& name,
               bool granted, const String& reason);
void processRFID();
void handleScanMode(const String& uid);
bool findPatientByUID(const String& uid, Patient& out);
bool findScheduleForPatient(const String& patientId, Schedule& out, int64_t now);
void publishStatus();
void publishScanResult(const String& uid);
String generateEventId();

// ============================================================
// SETUP
// ============================================================
void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== TB CARE BOX BOOT ===");

  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(BOOT_BUTTON_PIN, INPUT_PULLUP);

  doorServo.attach(SERVO_PIN);
  doorServo.write(SERVO_CLOSED_DEG);
  doorIsOpen = false;

  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  lcd.init();
  lcd.backlight();
  showLCD("TB CARE BOX", "Booting...");

  SPI.begin();
  rfid.PCD_Init();

  beep(1);
  initWiFi();

  if (wifiConnected) {
    syncTime();
    initMQTT();
  } else {
    showLCD("WiFi OFFLINE", "Running local");
    delay(1500);
  }

  showLCD("TB CARE BOX", "Tap your card");
  Serial.println("[OK] System ready");
}

// ============================================================
// WIFI MANAGER
// ============================================================
void initWiFi() {
  Serial.println("[WIFI] Starting WiFiManager...");
  showLCD("WiFi Setup", "AP: TBCareBox");
  delay(800);

  wifiManager.setConfigPortalTimeout(WIFI_PORTAL_TIMEOUT);
  wifiManager.setDebugOutput(true);

  bool connected = wifiManager.autoConnect(WIFI_AP_NAME, WIFI_AP_PASSWORD);

  if (connected) {
    wifiConnected = true;
    Serial.printf("[WIFI] Connected SSID=%s IP=%s\n",
                  WiFi.SSID().c_str(),
                  WiFi.localIP().toString().c_str());
    showLCD("WiFi Connected", WiFi.localIP().toString());
    delay(1000);
  } else {
    wifiConnected = false;
    Serial.println("[WIFI] Portal timeout -> offline mode");
    showLCD("WiFi OFFLINE", "Local mode");
    delay(1500);
  }
}

void handleBootButton() {
  bool pressed = (digitalRead(BOOT_BUTTON_PIN) == LOW);
  unsigned long now = millis();

  if (pressed && bootBtnPressedAt == 0) {
    bootBtnPressedAt = now;
  } else if (!pressed) {
    bootBtnPressedAt = 0;
  } else if (bootBtnPressedAt > 0 && (now - bootBtnPressedAt) >= WIFI_RESET_HOLD_MS) {
    Serial.println("[WIFI] BOOT held -> reset WiFi");
    showLCD("Reset WiFi...", "");
    beep(2);
    wifiManager.resetSettings();
    delay(500);
    ESP.restart();
  }
}

// ============================================================
// TIME
// ============================================================
void syncTime() {
  configTzTime(TZ_INFO, "pool.ntp.org", "time.nist.gov");
  Serial.print("[TIME] Syncing NTP");
  time_t now = 0;
  for (int i = 0; i < 20; i++) {
    now = time(nullptr);
    if (now > 1600000000) break;
    Serial.print(".");
    delay(500);
  }
  if (now > 1600000000) {
    timeSynced = true;
    Serial.printf("\n[TIME] OK: %s", ctime(&now));
  } else {
    timeSynced = false;
    Serial.println("\n[TIME] FAILED");
  }
}

// ============================================================
// MQTT (TLS port 8883)
// ============================================================
void initMQTT() {
  secureClient.setCACert(ROOT_CA);
  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt.setKeepAlive(30);
  mqtt.setBufferSize(4096);      // buffer besar untuk sync payload
  mqtt.setCallback(mqttCallback);
}

void mqttReconnect() {
  if (mqtt.connected() || !wifiConnected) return;

  Serial.printf("[MQTT] Connecting to %s:%u ...\n", MQTT_BROKER, MQTT_PORT);

  String cid = String(MQTT_CLIENT_ID) + "-" + String((uint32_t)ESP.getEfuseMac(), HEX);

  if (mqtt.connect(cid.c_str())) {
    mqttConnected = true;
    Serial.println("[MQTT] Connected");
    mqtt.subscribe(TOPIC_SYNC);
    mqtt.subscribe(TOPIC_REQUEST);
    publishStatus();
  } else {
    mqttConnected = false;
    Serial.printf("[MQTT] FAIL rc=%d\n", mqtt.state());
  }
}

void publishStatus() {
  if (!mqtt.connected()) return;
  StaticJsonDocument<384> doc;
  doc["device"]     = MQTT_CLIENT_ID;
  doc["online"]     = true;
  doc["ip"]         = WiFi.localIP().toString();
  doc["rssi"]       = WiFi.RSSI();
  doc["firmware"]   = FIRMWARE_VER;
  doc["timeSynced"] = timeSynced;
  doc["patients"]   = patientCount;
  doc["schedules"]  = scheduleCount;
  doc["doorOpen"]   = doorIsOpen;
  doc["scanMode"]   = scanMode;
  doc["uptime"]     = millis() / 1000;

  char buf[384];
  size_t n = serializeJson(doc, buf, sizeof(buf));
  mqtt.publish(TOPIC_STATUS, buf, n);
  Serial.printf("[STATUS] %s\n", buf);
}

// ============================================================
// MQTT CALLBACK
// ============================================================
void mqttCallback(char* topic, byte* payload, unsigned int len) {
  Serial.printf("[MQTT] <- %s (%u bytes)\n", topic, len);

  // ---- REQUEST ----
  if (strcmp(topic, TOPIC_REQUEST) == 0) {
    StaticJsonDocument<256> doc;
    DeserializationError err = deserializeJson(doc, payload, len);
    if (!err && doc.containsKey("action")) {
      const char* action = doc["action"];
      if (strcmp(action, "scan_rfid") == 0) {
        // Masuk mode registrasi RFID
        scanMode = true;
        scanModeStartedAt = millis();
        showLCD("Scan Mode", "Tap card...");
        beep(2);
        Serial.println("[SCAN] RFID scan mode ON");
      } else if (strcmp(action, "sync_config") == 0) {
        publishStatus();
      }
    } else {
      // Default: request status
      publishStatus();
    }
    return;
  }

  // ---- SYNC (patients + schedules) ----
  if (strcmp(topic, TOPIC_SYNC) == 0) {
    DynamicJsonDocument doc(8192);
    DeserializationError err = deserializeJson(doc, payload, len);
    if (err) {
      Serial.printf("[SYNC] Parse error: %s\n", err.c_str());
      return;
    }

    if (doc.containsKey("patients")) {
      patientCount = 0;
      for (JsonObject p : doc["patients"].as<JsonArray>()) {
        if (patientCount >= 32) break;
        patients[patientCount].uid       = p["uid"].as<String>();
        patients[patientCount].name      = p["name"].as<String>();
        patients[patientCount].patientId = p["patientId"].as<String>();
        patients[patientCount].active    = p["active"] | true;
        patients[patientCount].uid.toUpperCase();
        patientCount++;
      }
      Serial.printf("[SYNC] Patients: %u\n", patientCount);
    }

    if (doc.containsKey("schedules")) {
      scheduleCount = 0;
      for (JsonObject s : doc["schedules"].as<JsonArray>()) {
        if (scheduleCount >= 64) break;
        schedules[scheduleCount].patientId = s["patientId"].as<String>();
        schedules[scheduleCount].startUnix = (time_t)(s["startUnix"] | 0);
        schedules[scheduleCount].endUnix   = (time_t)(s["endUnix"]   | 0);
        schedules[scheduleCount].medicine  = s["medicine"].as<String>();
        scheduleCount++;
      }
      Serial.printf("[SYNC] Schedules: %u\n", scheduleCount);
    }

    publishStatus();
    showLCD("Sync OK", "Tap your card");
  }
}

// ============================================================
// LOOKUP
// ============================================================
bool findPatientByUID(const String& uid, Patient& out) {
  for (uint8_t i = 0; i < patientCount; i++) {
    if (patients[i].uid.equalsIgnoreCase(uid)) {
      out = patients[i];
      return true;
    }
  }
  return false;
}

bool findScheduleForPatient(const String& patientId, Schedule& out, int64_t now) {
  for (uint8_t i = 0; i < scheduleCount; i++) {
    if (schedules[i].patientId != patientId) continue;
    int64_t early = (int64_t)schedules[i].startUnix * 1000LL - (int64_t)UNLOCK_EARLY_MS;
    int64_t late  = (int64_t)schedules[i].startUnix * 1000LL + (int64_t)UNLOCK_LATE_MS;
    int64_t tnow  = now * 1000LL;
    if (tnow >= early && tnow <= late) {
      out = schedules[i];
      return true;
    }
  }
  return false;
}

// ============================================================
// DOOR
// ============================================================
void openDoor() {
  if (doorIsOpen) return;
  doorServo.write(SERVO_OPEN_DEG);
  doorIsOpen = true;
  doorOpenedAt = millis();
  Serial.println("[DOOR] OPEN");
  beep(2);
  publishStatus();
}

void closeDoor() {
  if (!doorIsOpen) return;
  doorServo.write(SERVO_CLOSED_DEG);
  doorIsOpen = false;
  Serial.println("[DOOR] CLOSED");
  publishStatus();
}

// ============================================================
// RFID
// ============================================================
void processRFID() {
  if (!rfid.PICC_IsNewCardPresent()) return;
  if (!rfid.PICC_ReadCardSerial())   return;

  String uid = "";
  for (byte i = 0; i < rfid.uid.size; i++) {
    if (rfid.uid.uidByte[i] < 0x10) uid += "0";
    uid += String(rfid.uid.uidByte[i], HEX);
  }
  uid.toUpperCase();
  Serial.printf("[RFID] UID: %s\n", uid.c_str());

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();

  // Mode registrasi RFID
  if (scanMode) {
    handleScanMode(uid);
    return;
  }

  // ---- Fail-closed ----
  if (!timeSynced) {
    showLCD("System Error", "No time sync");
    logAccess(uid, "", "", false, "invalid_time");
    beep(3);
    delay(1500);
    return;
  }
  if (patientCount == 0 || scheduleCount == 0) {
    showLCD("System Error", "Data not synced");
    logAccess(uid, "", "", false, "configuration_unavailable");
    beep(3);
    delay(1500);
    return;
  }

  // ---- Lookup patient ----
  Patient p;
  if (!findPatientByUID(uid, p)) {
    showLCD("Access Denied", "Unknown card");
    logAccess(uid, "", "", false, "unknown_card");
    beep(3);
    delay(1500);
    return;
  }
  if (!p.active) {
    showLCD("Access Denied", p.name.substring(0, 16));
    logAccess(uid, p.patientId, p.name, false, "inactive_patient");
    beep(3);
    delay(1500);
    return;
  }

  // ---- Lookup schedule ----
  time_t now = time(nullptr);
  Schedule s;
  if (!findScheduleForPatient(p.patientId, s, (int64_t)now)) {
    showLCD(p.name.substring(0, 16), "Out of schedule");
    logAccess(uid, p.patientId, p.name, false, "outside_schedule");
    beep(3);
    delay(1500);
    return;
  }

  // ---- GRANTED ----
  showLCD(p.name.substring(0, 16), "Welcome!");
  logAccess(uid, p.patientId, p.name, true, "valid_schedule");
  openDoor();
  delay(2000);
  showLCD("TB CARE BOX", "Tap your card");
}

void handleScanMode(const String& uid) {
  showLCD("Card Detected", uid);
  beep(2);
  publishScanResult(uid);
  scanMode = false;
  delay(2000);
  showLCD("TB CARE BOX", "Tap your card");
}

void publishScanResult(const String& uid) {
  if (!mqtt.connected()) return;
  StaticJsonDocument<256> doc;
  doc["device"]    = MQTT_CLIENT_ID;
  doc["uid"]       = uid;
  doc["ts"]        = (uint32_t)time(nullptr);
  char buf[256];
  size_t n = serializeJson(doc, buf, sizeof(buf));
  mqtt.publish(TOPIC_SCAN_RESULT, buf, n);
  Serial.printf("[SCAN] Result: %s\n", buf);
}

// ============================================================
// LOG
// ============================================================
String generateEventId() {
  return String(MQTT_CLIENT_ID) + "-" + String(millis()) + "-" + String(random(1000, 9999));
}

void logAccess(const String& uid, const String& patientId, const String& name,
               bool granted, const String& reason) {
  if (!mqtt.connected()) {
    Serial.println("[LOG] MQTT down, log skipped");
    return;
  }
  StaticJsonDocument<512> doc;
  doc["event_id"]  = generateEventId();
  doc["device"]    = MQTT_CLIENT_ID;
  doc["uid"]       = uid;
  doc["patientId"] = patientId;
  doc["name"]      = name;
  doc["granted"]   = granted;
  doc["reason"]    = reason;
  doc["ts"]        = (uint32_t)time(nullptr);

  char buf[512];
  size_t n = serializeJson(doc, buf, sizeof(buf));
  const char* topic = granted ? TOPIC_LOG_ACCESS : TOPIC_LOG_DENIED;
  mqtt.publish(topic, buf, n);
  Serial.printf("[LOG] %s\n", buf);
}

// ============================================================
// LCD & BUZZER
// ============================================================
void showLCD(const String& l1, const String& l2) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(l1.substring(0, 16));
  lcd.setCursor(0, 1);
  lcd.print(l2.substring(0, 16));
}

void beep(int times) {
  for (int i = 0; i < times; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(100);
    digitalWrite(BUZZER_PIN, LOW);
    delay(100);
  }
}

// ============================================================
// LOOP
// ============================================================
void loop() {
  unsigned long now = millis();

  handleBootButton();

  // WiFi status monitoring
  static unsigned long lastWifiCheck = 0;
  if (now - lastWifiCheck > 10000) {
    lastWifiCheck = now;
    bool isConn = (WiFi.status() == WL_CONNECTED);
    if (isConn != wifiConnected) {
      wifiConnected = isConn;
      if (wifiConnected) syncTime();
    }
  }

  // MQTT loop + reconnect
  if (wifiConnected) {
    if (!mqtt.connected()) {
      static unsigned long lastRetry = 0;
      if (now - lastRetry > 5000) {
        lastRetry = now;
        mqttReconnect();
      }
    } else {
      mqtt.loop();
    }
  }

  // Auto-close door
  if (doorIsOpen && (now - doorOpenedAt >= DOOR_OPEN_MS)) {
    closeDoor();
  }

  // Scan mode timeout (30 detik)
  if (scanMode && (now - scanModeStartedAt > 30000)) {
    scanMode = false;
    showLCD("Scan Timeout", "Tap your card");
    Serial.println("[SCAN] Timeout");
  }

  // RFID scan
  processRFID();

  // Heartbeat 30 detik
  static unsigned long lastStatus = 0;
  if (now - lastStatus > 30000) {
    lastStatus = now;
    publishStatus();
  }

  delay(50);
}
