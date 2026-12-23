
#define RELAY_PUMP_1  27
#define RELAY_PUMP_2  26
#define RELAY_FAN     17
#define RELAY_LED     16

#define RELAY_ON  LOW
#define RELAY_OFF HIGH

const int relayPins[] = {
  RELAY_PUMP_1,
  RELAY_PUMP_2,
  RELAY_FAN,
  RELAY_LED
};

const char* relayNames[] = {
  "PUMP 1: AQUARIUM -> FLOWERS",
  "PUMP 2: PLANT TANK -> AQUARIUM",
  "FAN",
  "LED STRIP POWER"
};

void setup() {
  Serial.begin(115200);

  for (int i = 0; i < 4; i++) {
    digitalWrite(relayPins[i], RELAY_OFF);
    pinMode(relayPins[i], OUTPUT);
  }

  Serial.println("SMART FARM RELAY TEST");
  Serial.println("All relay OFF");
  delay(2000);
}

void loop() {
  for (int i = 0; i < 4; i++) {
    Serial.println("------------------------");
    Serial.print("ON : ");
    Serial.println(relayNames[i]);

    digitalWrite(relayPins[i], RELAY_ON);
    delay(2000);

    digitalWrite(relayPins[i], RELAY_OFF);

    Serial.print("OFF: ");
    Serial.println(relayNames[i]);
    delay(1000);
  }

  Serial.println("TEST CYCLE COMPLETED");
  delay(3000);
}
