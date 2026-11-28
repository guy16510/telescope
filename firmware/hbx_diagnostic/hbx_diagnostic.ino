#include <Arduino.h>
#include <ESP8266WiFi.h>

// Meade HBX read-only diagnostic for the WROOM-02 / ESP8266.
// Protocol reference: https://github.com/ozarchie/EQMOD-ETX
// DO NOT attach an unverified 5 V HBX bus to ESP8266 GPIOs.
// External pull-ups and a compatible electrical interface are required.
#if !defined(ARDUINO_ARCH_ESP8266)
#error "Select an ESP8266 board."
#endif

constexpr uint8_t ALT_CLK = 14; // D5, HBX 4, blue (T568B)
constexpr uint8_t AZ_CLK  = 12; // D6, HBX 6, green
constexpr uint8_t DATA    = 13; // D7, HBX 7, white/brown
constexpr uint8_t GET_MOTOR_TYPE = 0x0B;
constexpr unsigned BIT_TIME = 96;
constexpr unsigned HALF_BIT = BIT_TIME / 2;
constexpr unsigned TIMEOUT_US = 1000;

void releaseLine(uint8_t pin) {
  pinMode(pin, INPUT); // High impedance; external pull-up provides HIGH.
}

void pullLow(uint8_t pin) {
  digitalWrite(pin, LOW);
  pinMode(pin, OUTPUT);
}

void releaseBus() {
  releaseLine(ALT_CLK);
  releaseLine(AZ_CLK);
  releaseLine(DATA);
}

bool waitFor(uint8_t pin, uint8_t state) {
  const unsigned long start = micros();
  while (digitalRead(pin) != state) {
    if (micros() - start >= TIMEOUT_US) return false;
  }
  return true;
}

bool sendCommand(uint8_t clk, uint8_t cmd) {
  releaseBus();
  if (!waitFor(ALT_CLK, HIGH) || !waitFor(AZ_CLK, HIGH) ||
      !waitFor(DATA, HIGH)) return false;

  pullLow(clk);
  delayMicroseconds(HALF_BIT);
  if (!waitFor(DATA, LOW)) {
    releaseBus();
    return false;
  }
  releaseLine(clk);
  delayMicroseconds(HALF_BIT);
  if (!waitFor(clk, HIGH) || !waitFor(DATA, HIGH)) {
    releaseBus();
    return false;
  }

  delayMicroseconds(BIT_TIME);
  for (int i = 7; i >= 0; --i) {
    if (cmd & (1u << i)) releaseLine(DATA);
    else pullLow(DATA);
    delayMicroseconds(HALF_BIT);
    pullLow(clk);
    delayMicroseconds(BIT_TIME);
    releaseLine(clk);
    if (!waitFor(clk, HIGH)) {
      releaseBus();
      return false;
    }
    delayMicroseconds(HALF_BIT);
  }
  delayMicroseconds(HALF_BIT);
  releaseLine(DATA);
  delayMicroseconds(BIT_TIME);
  return true;
}

bool readByte(uint8_t clk, uint8_t &value) {
  value = 0;
  releaseLine(DATA);
  for (uint8_t i = 0; i < 8; ++i) {
    pullLow(clk);
    delayMicroseconds(HALF_BIT);
    value = (value << 1) | (digitalRead(DATA) == HIGH ? 1 : 0);
    delayMicroseconds(HALF_BIT);
    releaseLine(clk);
    if (!waitFor(clk, HIGH)) {
      releaseBus();
      return false;
    }
    delayMicroseconds(BIT_TIME);
  }
  delayMicroseconds(BIT_TIME);
  releaseBus();
  return true;
}

void testMotor(uint8_t clk, const char *name) {
  Serial.print(name);
  Serial.print(": ");
  uint8_t type = 0;
  if (!sendCommand(clk, GET_MOTOR_TYPE) || !readByte(clk, type)) {
    Serial.println("No response / bus timeout");
  } else {
    Serial.print("Motor type: 0x");
    if (type < 0x10) Serial.print('0');
    Serial.print(type, HEX);
    if (type == 0 || type == 0xFF) {
      Serial.println(" (inconclusive; check wiring and bus timing)");
    } else {
      Serial.println(" (candidate response; repeat to confirm)");
    }
  }
  releaseBus();
}

void setup() {
  releaseBus();
  // Disable Wi-Fi during timing-sensitive bring-up; serial only.
  WiFi.mode(WIFI_OFF);
  Serial.begin(115200);
  delay(500);
  Serial.println("\nMeade HBX read-only diagnostic");
  Serial.println("Verify wiring and logic levels. Send t to query both motors.");
}

void loop() {
  if (Serial.available() && Serial.read() == 't') {
    testMotor(AZ_CLK, "Azimuth");
    delay(20);
    testMotor(ALT_CLK, "Altitude");
    Serial.println("Send t to repeat.");
  }
  delay(10);
}
