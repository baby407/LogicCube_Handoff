// LogicCube IR sub-module firmware
// Target: ATtiny85, 8 MHz internal clock, programmed with Arduino as ISP
// I2C address: 0x30
//
// Physical ATtiny85 pins:
//   pin 2 / PB3: KY-022 signal input
//   pin 3 / PB4: visible status LED
//   pin 5 / PB0: I2C SDA
//   pin 6 / PB1: S8050 IR transmitter control
//   pin 7 / PB2: I2C SCL

#include <TinyWireS.h>
#include <avr/interrupt.h>

constexpr uint8_t I2C_ADDRESS = 0x30;
constexpr uint8_t IR_RX_PIN = 3;
constexpr uint8_t STATUS_LED_PIN = 4;
constexpr uint8_t IR_TX_PIN = 1;

constexpr uint8_t COMMAND_CLEAR_ACTIVITY = 0x01;
constexpr uint8_t COMMAND_TEST_TRANSMIT = 0x02;

constexpr uint8_t FLAG_IR_ACTIVITY = 0x01;
constexpr uint8_t FLAG_TEST_TRANSMITTED = 0x02;
constexpr unsigned long STATUS_LED_HOLD_MS = 180;

volatile uint8_t statusFlags = 0;
volatile uint8_t eventCount = 0;
volatile bool testTransmitRequested = false;

bool previousIrLevel = HIGH;
unsigned long lastIrActivityMs = 0;

void onI2CRequest() {
  // Fixed five-byte identity/status packet:
  // ['L', 'I', protocol version, flags, IR event count]
  TinyWireS.write(0x4C);
  TinyWireS.write(0x49);
  TinyWireS.write(0x01);
  TinyWireS.write(statusFlags);
  TinyWireS.write(eventCount);
}

void onI2CReceive(uint8_t byteCount) {
  while (byteCount-- > 0 && TinyWireS.available()) {
    const uint8_t command = TinyWireS.read();

    if (command == COMMAND_CLEAR_ACTIVITY) {
      statusFlags &= ~FLAG_IR_ACTIVITY;
      eventCount = 0;
    } else if (command == COMMAND_TEST_TRANSMIT) {
      testTransmitRequested = true;
    }
  }
}

void send38kHzBurst(uint16_t durationUs) {
  // One carrier cycle is approximately 26 us at 38 kHz.
  const uint16_t cycles = durationUs / 26;

  noInterrupts();
  for (uint16_t i = 0; i < cycles; ++i) {
    PORTB |= _BV(PB1);
    delayMicroseconds(13);
    PORTB &= ~_BV(PB1);
    delayMicroseconds(13);
  }
  interrupts();
}

void sendTestPattern() {
  // Repeated carrier bursts are easy to detect with the KY-022.
  for (uint8_t i = 0; i < 24; ++i) {
    send38kHzBurst(1000);
    delay(4);
    TinyWireS_stop_check();
  }

  digitalWrite(IR_TX_PIN, LOW);
  statusFlags |= FLAG_TEST_TRANSMITTED;
}

void setup() {
  pinMode(IR_RX_PIN, INPUT_PULLUP);
  pinMode(STATUS_LED_PIN, OUTPUT);
  pinMode(IR_TX_PIN, OUTPUT);
  digitalWrite(STATUS_LED_PIN, LOW);
  digitalWrite(IR_TX_PIN, LOW);

  TinyWireS.begin(I2C_ADDRESS);
  TinyWireS.onRequest(onI2CRequest);
  TinyWireS.onReceive(onI2CReceive);
}

void loop() {
  TinyWireS_stop_check();

  const bool irLevel = digitalRead(IR_RX_PIN);
  if (previousIrLevel == HIGH && irLevel == LOW) {
    statusFlags |= FLAG_IR_ACTIVITY;
    if (eventCount < 255) ++eventCount;
    lastIrActivityMs = millis();
  }
  previousIrLevel = irLevel;

  const bool showActivity =
      (statusFlags & FLAG_IR_ACTIVITY) &&
      (millis() - lastIrActivityMs < STATUS_LED_HOLD_MS);
  digitalWrite(STATUS_LED_PIN, showActivity ? HIGH : LOW);

  if (testTransmitRequested) {
    testTransmitRequested = false;
    sendTestPattern();
  }
}
