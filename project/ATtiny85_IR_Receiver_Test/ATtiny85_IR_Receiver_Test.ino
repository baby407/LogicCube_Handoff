// LogicCube IR receiver sub-module, first hardware test
// Target: ATtiny85, 1 MHz internal clock
//
// ATtiny85 Arduino pin 3 = PB3 = physical pin 2: KY-022 signal (S)
// ATtiny85 Arduino pin 4 = PB4 = physical pin 3: external status LED

constexpr uint8_t IR_INPUT_PIN = 3;
constexpr uint8_t STATUS_LED_PIN = 4;
constexpr unsigned long LED_HOLD_MS = 180;

unsigned long lastIrPulseMs = 0;
bool irSeen = false;

void setup() {
  pinMode(IR_INPUT_PIN, INPUT_PULLUP);
  pinMode(STATUS_LED_PIN, OUTPUT);
  digitalWrite(STATUS_LED_PIN, LOW);
}

void loop() {
  // VS1838B/KY-022 output is normally HIGH and pulses LOW
  // while a compatible infrared remote-control signal is received.
  if (digitalRead(IR_INPUT_PIN) == LOW) {
    lastIrPulseMs = millis();
    irSeen = true;
  }

  const bool showActivity =
      irSeen && (millis() - lastIrPulseMs < LED_HOLD_MS);

  digitalWrite(STATUS_LED_PIN, showActivity ? HIGH : LOW);
}
