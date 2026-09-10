// LogicCube Wi-Fi identity sub-module firmware
// Target: ATtiny85, 8 MHz internal clock, programmed with Arduino as ISP
// I2C address: 0x32
//
// Physical ATtiny85 pins:
//   pin 1 / PB5: RESET, 10k pull-up to 3.3 V
//   pin 3 / PB4: optional visible status LED through 330 ohm to GND
//   pin 4:       GND
//   pin 5 / PB0: I2C SDA
//   pin 7 / PB2: I2C SCL
//   pin 8:       3.3 V VCC
//
// The ESP32-S3 performs the actual Wi-Fi work. This ATtiny85 identifies the
// attached module and provides a simple LED command for connection testing.

#include <TinyWireS.h>

constexpr uint8_t I2C_ADDRESS = 0x32;
constexpr uint8_t STATUS_LED_PIN = 4;  // PB4, physical pin 3

constexpr uint8_t COMMAND_BLINK_STATUS = 0x01;
constexpr uint8_t FLAG_READY = 0x01;
constexpr uint8_t PROFILE_COUNT = 0;
constexpr unsigned long LED_ON_MS = 250;

volatile bool blinkRequested = false;
unsigned long ledOffAtMs = 0;

void onI2CRequest() {
  // Five-byte identity/status packet:
  // ['L', 'W', protocol version, flags, profile count]
  TinyWireS.write(0x4C);
  TinyWireS.write(0x57);
  TinyWireS.write(0x01);
  TinyWireS.write(FLAG_READY);
  TinyWireS.write(PROFILE_COUNT);
}

void onI2CReceive(uint8_t byteCount) {
  if (byteCount == 0 || !TinyWireS.available()) return;

  const uint8_t command = TinyWireS.read();
  while (--byteCount > 0 && TinyWireS.available()) TinyWireS.read();

  if (command == COMMAND_BLINK_STATUS) blinkRequested = true;
}

void setup() {
  pinMode(STATUS_LED_PIN, OUTPUT);
  digitalWrite(STATUS_LED_PIN, LOW);

  TinyWireS.begin(I2C_ADDRESS);
  TinyWireS.onRequest(onI2CRequest);
  TinyWireS.onReceive(onI2CReceive);
}

void loop() {
  TinyWireS_stop_check();

  bool startBlink = false;
  noInterrupts();
  if (blinkRequested) {
    blinkRequested = false;
    startBlink = true;
  }
  interrupts();

  if (startBlink) {
    digitalWrite(STATUS_LED_PIN, HIGH);
    ledOffAtMs = millis() + LED_ON_MS;
  }

  if (ledOffAtMs != 0 && (long)(millis() - ledOffAtMs) >= 0) {
    digitalWrite(STATUS_LED_PIN, LOW);
    ledOffAtMs = 0;
  }
}
