
#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>

// =====================================
// MEDICORE - SMART MEDICINE BOX
// RFID + LCD I2C + SERVO + BUZZER
// =====================================

// RFID RC522
#define RFID_SS   5
#define RFID_RST  27

#define SPI_SCK   18
#define SPI_MISO  19
#define SPI_MOSI  23

// LCD I2C
#define LCD_SDA   21
#define LCD_SCL   22

// OUTPUT
#define SERVO_PIN  13
#define BUZZER_PIN 25

// LCD ADDRESS
#define LCD_ADDRESS 0x27

// OBJECTS
MFRC522 rfid(RFID_SS, RFID_RST);
LiquidCrystal_I2C lcd(LCD_ADDRESS, 16, 2);
Servo doorServo;

// =====================================
// USER DATABASE
// =====================================

struct User {
  const char* name;
  const char* uid;
  const char* role;
};

User users[] = {
  {"Andi",  "895CDEE6", "Pharmacist"},
  {"Budi",  "11223344", "Nurse"},
  {"Sinta", "AABBCCDD", "Admin"}
};

const int totalUsers = sizeof(users) / sizeof(users[0]);

// =====================================
// SYSTEM VARIABLES
// =====================================

bool doorOpen = false;

unsigned long unlockTime = 0;
const unsigned long unlockDuration = 3000;

// =====================================
// LCD DISPLAY
// =====================================

void showLCD(String line1, String line2) {

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print(line1);

  lcd.setCursor(0, 1);
  lcd.print(line2);
}

// =====================================
// BUZZER
// =====================================

// SUCCESS: 1 beep pendek
void successBeep() {

  digitalWrite(BUZZER_PIN, HIGH);
  delay(120);
  digitalWrite(BUZZER_PIN, LOW);

}

// FAILED: 1 beep pendek + 1 beep panjang
void failedBeep() {

  // Beep pendek
  digitalWrite(BUZZER_PIN, HIGH);
  delay(120);
  digitalWrite(BUZZER_PIN, LOW);

  delay(150);

  // Beep panjang
  digitalWrite(BUZZER_PIN, HIGH);
  delay(600);
  digitalWrite(BUZZER_PIN, LOW);

}

// =====================================
// RFID UID READER
// =====================================

String readUID() {

  String uid = "";

  for (byte i = 0; i < rfid.uid.size; i++) {

    if (rfid.uid.uidByte[i] < 0x10) {
      uid += "0";
    }

    uid += String(rfid.uid.uidByte[i], HEX);
  }

  uid.toUpperCase();

  return uid;
}

// =====================================
// AUTHENTICATION
// =====================================

int authenticateUser(String scannedUID) {

  for (int i = 0; i < totalUsers; i++) {

    if (scannedUID == users[i].uid) {
      return i;
    }

  }

  return -1;
}

// =====================================
// ACCESS GRANTED
// =====================================

void grantAccess(int userIndex) {

  Serial.println("========================");
  Serial.println("ACCESS GRANTED");

  Serial.print("Name: ");
  Serial.println(users[userIndex].name);

  Serial.print("Role: ");
  Serial.println(users[userIndex].role);

  Serial.println("========================");

  showLCD("ACCESS GRANTED", users[userIndex].name);

  // 1 beep pendek
  successBeep();

  // Buka pintu
  doorServo.write(90);

  doorOpen = true;
  unlockTime = millis();

}

// =====================================
// ACCESS DENIED
// =====================================

void denyAccess(String uid) {

  Serial.println("========================");
  Serial.println("ACCESS DENIED");

  Serial.print("Unknown UID: ");
  Serial.println(uid);

  Serial.println("========================");

  showLCD("ACCESS DENIED", "Unknown Card");

  // 1 pendek + 1 panjang
  failedBeep();

  delay(1200);

  showLCD("MEDICORE READY", "Scan Your Card");

}

// =====================================
// SETUP
// =====================================

void setup() {

  Serial.begin(115200);

  // BUZZER
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  // LCD
  Wire.begin(LCD_SDA, LCD_SCL);

  lcd.init();
  lcd.backlight();

  showLCD("MEDICORE SYSTEM", "Initializing...");

  // SERVO
  doorServo.setPeriodHertz(50);
  doorServo.attach(SERVO_PIN, 500, 2400);

  // Posisi terkunci
  doorServo.write(0);

  // RFID
  SPI.begin(
    SPI_SCK,
    SPI_MISO,
    SPI_MOSI,
    RFID_SS
  );

  rfid.PCD_Init();

  delay(1000);

  showLCD("MEDICORE READY", "Scan Your Card");

  Serial.println();
  Serial.println("========================");
  Serial.println("MEDICORE SMART MEDICINE BOX");
  Serial.println("SYSTEM INITIALIZED");
  Serial.println("RFID READY");
  Serial.println("========================");

}

// =====================================
// MAIN LOOP
// =====================================

void loop() {

  // AUTO LOCK AFTER 3 SECONDS
  if (doorOpen &&
      millis() - unlockTime >= unlockDuration) {

    doorServo.write(0);

    doorOpen = false;

    Serial.println("DOOR LOCKED");

    showLCD("MEDICORE READY", "Scan Your Card");

  }

  // Jangan membaca kartu saat pintu terbuka
  if (doorOpen) {
    return;
  }

  // Cek kartu RFID
  if (!rfid.PICC_IsNewCardPresent()) {
    return;
  }

  if (!rfid.PICC_ReadCardSerial()) {
    return;
  }

  // Baca UID
  String scannedUID = readUID();

  Serial.print("Scanned UID: ");
  Serial.println(scannedUID);

  // Autentikasi
  int userIndex = authenticateUser(scannedUID);

  if (userIndex >= 0) {

    grantAccess(userIndex);

  } else {

    denyAccess(scannedUID);

  }

  // Hentikan komunikasi RFID
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();

  delay(300);

}
