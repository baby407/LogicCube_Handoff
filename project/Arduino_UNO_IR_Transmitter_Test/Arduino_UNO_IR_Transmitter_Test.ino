// LogicCube IR recording test transmitter
// Board: Arduino Uno
// Output: D3 -> 1k resistor -> S8050 base
// Sends the custom IR pattern "-..-.-...--" every second for the LogicCube
// recorder. Dot = 560 us mark, dash = 1690 us mark, symbol gap = 560 us.

constexpr uint8_t IR_TX_PIN = 3;
constexpr unsigned int IR_CARRIER_HZ = 38000;
constexpr char TEST_PATTERN[] = "-..-.-...--";

void sendMark(unsigned int durationUs) {
  tone(IR_TX_PIN, IR_CARRIER_HZ);
  delayMicroseconds(durationUs);
  noTone(IR_TX_PIN);
  digitalWrite(IR_TX_PIN, LOW);
}

void sendSpace(unsigned int durationUs) {
  digitalWrite(IR_TX_PIN, LOW);
  delayMicroseconds(durationUs);
}

void sendPatternFrame() {
  const uint8_t symbolCount = sizeof(TEST_PATTERN) - 1;
  for (uint8_t i = 0; i < symbolCount; ++i) {
    sendMark(TEST_PATTERN[i] == '-' ? 1690 : 560);
    if (i + 1 < symbolCount) sendSpace(560);
  }
}

void setup() {
  pinMode(IR_TX_PIN, OUTPUT);
  digitalWrite(IR_TX_PIN, LOW);
}

void loop() {
  sendPatternFrame();
  delay(1000);
}
