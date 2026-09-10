// LogicCube IR transmitter diagnostic test
// Board: Arduino Uno
// Output: D3 -> 1k resistor -> S8050 base
// The UNO built-in LED lights while infrared burst groups are generated.

constexpr uint8_t IR_TX_PIN = 3;
constexpr uint8_t VISIBLE_LED_PIN = LED_BUILTIN;
constexpr unsigned int IR_CARRIER_HZ = 38000;

void setup() {
  pinMode(IR_TX_PIN, OUTPUT);
  pinMode(VISIBLE_LED_PIN, OUTPUT);
  digitalWrite(IR_TX_PIN, LOW);
  digitalWrite(VISIBLE_LED_PIN, LOW);
}

void loop() {
  // Repeated short bursts keep the VS1838B responsive and give a phone
  // camera enough time to show the infrared LED during this half-second.
  digitalWrite(VISIBLE_LED_PIN, HIGH);

  for (uint8_t i = 0; i < 50; ++i) {
    tone(IR_TX_PIN, IR_CARRIER_HZ);
    delay(3);
    noTone(IR_TX_PIN);
    digitalWrite(IR_TX_PIN, LOW);
    delay(7);
  }

  digitalWrite(VISIBLE_LED_PIN, LOW);
  delay(500);
}