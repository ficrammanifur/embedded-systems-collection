
#include <SPI.h>
#include <MFRC522.h>

// Pin RFID RC522 ke ESP32
#define RFID_SS   5
#define RFID_RST  27

#define SPI_SCK   18
#define SPI_MISO  19
#define SPI_MOSI  23

MFRC522 rfid(RFID_SS, RFID_RST);

void setup() {
  Serial.begin(115200);

  // Inisialisasi SPI
  SPI.begin(
    SPI_SCK,
    SPI_MISO,
    SPI_MOSI,
    RFID_SS
  );

  // Inisialisasi RFID
  rfid.PCD_Init();

  delay(500);

  Serial.println("==========================");
  Serial.println(" RFID UID SCANNER ESP32");
  Serial.println("==========================");
  Serial.println("Tempelkan kartu RFID...");
}

void loop() {

  // Cek apakah kartu tersedia
  if (!rfid.PICC_IsNewCardPresent()) {
    return;
  }

  // Baca kartu
  if (!rfid.PICC_ReadCardSerial()) {
    return;
  }

  // Tampilkan UID
  Serial.println();
  Serial.println("==========================");
  Serial.println("KARTU RFID TERDETEKSI!");

  Serial.print("UID: ");

  String uid = "";

  for (byte i = 0; i < rfid.uid.size; i++) {

    if (rfid.uid.uidByte[i] < 0x10) {
      uid += "0";
    }

    uid += String(rfid.uid.uidByte[i], HEX);
  }

  uid.toUpperCase();

  Serial.println(uid);

  Serial.print("Panjang UID: ");
  Serial.print(rfid.uid.size);
  Serial.println(" Byte");

  Serial.println("==========================");

  // Hentikan komunikasi kartu
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();

  delay(1000);
}
