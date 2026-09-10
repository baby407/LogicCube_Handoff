// LogicCube pogo/I2C test firmware
// Target: ESP32-S3 Dev Module
// Serial Monitor: 115200 baud

#include <Arduino.h>
#include <Wire.h>

constexpr uint8_t MODULE_SDA_PIN = 1;
constexpr uint8_t MODULE_SCL_PIN = 2;
constexpr uint8_t IR_MODULE_ADDRESS = 0x30;
constexpr uint32_t MODULE_I2C_HZ = 25000;

constexpr uint8_t COMMAND_CLEAR_ACTIVITY = 0x01;
constexpr uint8_t COMMAND_TEST_TRANSMIT = 0x02;

bool sendCommand(uint8_t command) {
  Wire.beginTransmission(IR_MODULE_ADDRESS);
  Wire.write(command);
  return Wire.endTransmission() == 0;
}

bool readModule(uint8_t &version, uint8_t &flags, uint8_t &events) {
  const uint8_t received = Wire.requestFrom(IR_MODULE_ADDRESS, (uint8_t)5);
  if (received != 5) {
    while (Wire.available()) Wire.read();
    return false;
  }

  const uint8_t magic0 = Wire.read();
  const uint8_t magic1 = Wire.read();
  version = Wire.read();
  flags = Wire.read();
  events = Wire.read();
  return magic0 == 0x4C && magic1 == 0x49;
}

void printHelp() {
  Serial.println("Commands:");
  Serial.println("  t = transmit an IR test pattern");
  Serial.println("  c = clear IR activity counter");
}

void setup() {
  Serial.begin(115200);
  delay(1200);

  Wire.begin(MODULE_SDA_PIN, MODULE_SCL_PIN);
  Wire.setClock(MODULE_I2C_HZ);

  Serial.println();
  Serial.println("LogicCube IR module pogo test");
  Serial.println("SDA=GPIO1, SCL=GPIO2, address=0x30");
  printHelp();
}

void loop() {
  while (Serial.available()) {
    const char command = Serial.read();
    if (command == 't' || command == 'T') {
      Serial.println(sendCommand(COMMAND_TEST_TRANSMIT)
                         ? "IR test command sent"
                         : "IR module not responding");
    } else if (command == 'c' || command == 'C') {
      Serial.println(sendCommand(COMMAND_CLEAR_ACTIVITY)
                         ? "IR activity cleared"
                         : "IR module not responding");
    }
  }

  static unsigned long lastPollMs = 0;
  if (millis() - lastPollMs >= 500) {
    lastPollMs = millis();

    uint8_t version = 0;
    uint8_t flags = 0;
    uint8_t events = 0;
    if (readModule(version, flags, events)) {
      Serial.print("CONNECTED  version=");
      Serial.print(version);
      Serial.print("  IR=");
      Serial.print((flags & 0x01) ? "SEEN" : "IDLE");
      Serial.print("  events=");
      Serial.print(events);
      Serial.print("  TX=");
      Serial.println((flags & 0x02) ? "TESTED" : "READY");
    } else {
      Serial.println("NOT FOUND  check 3.3V/GND/SDA/SCL");
    }
  }
}
