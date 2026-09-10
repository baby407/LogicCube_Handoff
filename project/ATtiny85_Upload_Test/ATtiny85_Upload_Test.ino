// LogicCube ATtiny85 programming test
// Arduino pin 4 = PB4 = ATtiny85 physical pin 3
// Measure between physical pin 3 and GND (physical pin 4).

constexpr uint8_t TEST_PIN = 4;

void setup() {
  pinMode(TEST_PIN, OUTPUT);
  digitalWrite(TEST_PIN, LOW);
}

void loop() {
  digitalWrite(TEST_PIN, HIGH);
  delay(2000);

  digitalWrite(TEST_PIN, LOW);
  delay(2000);
}
