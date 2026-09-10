// LogicCube crypto sub-module firmware
// Target: ATtiny85, 8 MHz internal clock, programmed with Arduino as ISP
// I2C address: 0x31
//
// Physical ATtiny85 pins:
//   pin 3 / PB4: optional visible status LED through 330 ohm to GND
//   pin 5 / PB0: I2C SDA
//   pin 7 / PB2: I2C SCL
//
// This module demonstrates a small XTEA block cipher and module discovery.
// The embedded key is public demo data, not secure key storage.

#include <TinyWireS.h>

constexpr uint8_t I2C_ADDRESS = 0x31;
constexpr uint8_t STATUS_LED_PIN = 4;

constexpr uint8_t COMMAND_CLEAR = 0x01;
constexpr uint8_t COMMAND_RUN_CIPHER_DEMO = 0x10;

constexpr uint8_t FLAG_SELF_TEST_PASS = 0x01;
constexpr uint8_t FLAG_RESULT_READY = 0x02;
constexpr uint8_t FLAG_SELF_TEST_FAIL = 0x04;

constexpr uint8_t PENDING_NONE = 0;
constexpr uint8_t PENDING_CLEAR = 1;
constexpr uint8_t PENDING_RUN_DEMO = 2;

volatile uint8_t statusFlags = 0;
volatile uint8_t operationCount = 0;
volatile uint8_t resultTag[3] = {0, 0, 0};
volatile uint8_t pendingCommand = PENDING_NONE;
unsigned long statusLedUntilMs = 0;

// Public demo key: 16 bytes. Replace the protocol and key management before
// using this design for anything beyond education and hardware verification.
const uint32_t DEMO_KEY[4] = {
  0x4C6F6769UL, 0x63437562UL, 0x6544656DUL, 0x6F4B6579UL
};

void xteaEncrypt(uint32_t &left, uint32_t &right) {
  uint32_t sum = 0;
  constexpr uint32_t delta = 0x9E3779B9UL;
  for (uint8_t round = 0; round < 32; ++round) {
    left += (((right << 4) ^ (right >> 5)) + right) ^
            (sum + DEMO_KEY[sum & 3]);
    sum += delta;
    right += (((left << 4) ^ (left >> 5)) + left) ^
             (sum + DEMO_KEY[(sum >> 11) & 3]);
  }
}

void xteaDecrypt(uint32_t &left, uint32_t &right) {
  constexpr uint32_t delta = 0x9E3779B9UL;
  uint32_t sum = delta * 32UL;
  for (uint8_t round = 0; round < 32; ++round) {
    right -= (((left << 4) ^ (left >> 5)) + left) ^
             (sum + DEMO_KEY[(sum >> 11) & 3]);
    sum -= delta;
    left -= (((right << 4) ^ (right >> 5)) + right) ^
            (sum + DEMO_KEY[sum & 3]);
  }
}

void onI2CRequest() {
  // Eight-byte identity/status packet:
  // ['L', 'C', protocol version, flags, operation count, 3-byte result tag]
  TinyWireS.write(0x4C);
  TinyWireS.write(0x43);
  TinyWireS.write(0x01);
  TinyWireS.write(statusFlags);
  TinyWireS.write(operationCount);
  TinyWireS.write(resultTag[0]);
  TinyWireS.write(resultTag[1]);
  TinyWireS.write(resultTag[2]);
}

void onI2CReceive(uint8_t byteCount) {
  if (byteCount == 0 || !TinyWireS.available()) return;
  const uint8_t command = TinyWireS.read();
  while (--byteCount > 0 && TinyWireS.available()) TinyWireS.read();

  if (command == COMMAND_CLEAR) pendingCommand = PENDING_CLEAR;
  else if (command == COMMAND_RUN_CIPHER_DEMO) pendingCommand = PENDING_RUN_DEMO;
}

void clearState() {
  statusFlags = 0;
  operationCount = 0;
  resultTag[0] = resultTag[1] = resultTag[2] = 0;
  digitalWrite(STATUS_LED_PIN, LOW);
  statusLedUntilMs = 0;
}

void runCipherDemo() {
  constexpr uint32_t plainLeft = 0x4C6F6769UL;  // "Logi"
  constexpr uint32_t plainRight = 0x63437562UL; // "cCub"
  uint32_t left = plainLeft;
  uint32_t right = plainRight;
  xteaEncrypt(left, right);

  const uint32_t encryptedLeft = left;
  const uint32_t encryptedRight = right;
  xteaDecrypt(left, right);
  const bool passed = left == plainLeft && right == plainRight;

  resultTag[0] = (uint8_t)(encryptedLeft >> 24) ^ (uint8_t)(encryptedRight);
  resultTag[1] = (uint8_t)(encryptedLeft >> 8) ^ (uint8_t)(encryptedRight >> 16);
  resultTag[2] = (uint8_t)(encryptedLeft) ^ (uint8_t)(encryptedRight >> 24);
  statusFlags = FLAG_RESULT_READY |
                (passed ? FLAG_SELF_TEST_PASS : FLAG_SELF_TEST_FAIL);
  if (operationCount < 255) ++operationCount;

  digitalWrite(STATUS_LED_PIN, HIGH);
  statusLedUntilMs = millis() + 250;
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

  uint8_t command = PENDING_NONE;
  noInterrupts();
  command = pendingCommand;
  pendingCommand = PENDING_NONE;
  interrupts();

  if (command == PENDING_CLEAR) clearState();
  else if (command == PENDING_RUN_DEMO) runCipherDemo();

  if (statusLedUntilMs != 0 && (long)(millis() - statusLedUntilMs) >= 0) {
    digitalWrite(STATUS_LED_PIN, LOW);
    statusLedUntilMs = 0;
  }
}
