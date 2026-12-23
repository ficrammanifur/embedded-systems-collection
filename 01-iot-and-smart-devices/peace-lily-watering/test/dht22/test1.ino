
#include <DHT.h>

// Konfigurasi DHT22
#define DHT_PIN  4
#define DHT_TYPE DHT22

DHT dht(DHT_PIN, DHT_TYPE);

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("============================");
  Serial.println("     ESP32 DHT22 TEST");
  Serial.println("============================");

  dht.begin();

  Serial.println("DHT22 initialized!");
  delay(2000);
}

void loop() {
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();

  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("ERROR: Gagal membaca DHT22!");
    Serial.println("Periksa wiring dan sensor.");
    delay(2000);
    return;
  }

  Serial.println("----------------------------");

  Serial.print("Temperature : ");
  Serial.print(temperature, 1);
  Serial.println(" °C");

  Serial.print("Humidity    : ");
  Serial.print(humidity, 1);
  Serial.println(" %");

  Serial.println("----------------------------");

  delay(2000);
}
