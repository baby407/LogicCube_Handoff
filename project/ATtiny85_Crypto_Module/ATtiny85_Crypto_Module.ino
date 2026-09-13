// LogicCube crypto sub-module firmware
// Target: ATtiny85, 8 MHz internal clock, programmed with Arduino as ISP
// I2C address: 0x31
//
// Physical ATtiny85 pins:
//   pin 2 / PB3: six-position rotary resistor ladder (ADC3)
//   pin 5 / PB0: I2C SDA
//   pin 7 / PB2: I2C SCL
//
// Protocol v2 reports the physical algorithm selection. Cipher operations run
// on the ESP32-S3 main module, not on this selector module.

#include <TinyWireS.h>

constexpr uint8_t I2C_ADDRESS = 0x31;
constexpr uint8_t ROTARY_ADC_CHANNEL = 3;

constexpr uint8_t PROTOCOL_VERSION = 2;
constexpr uint8_t COMMAND_CLEAR_CHANGE = 0x01;

constexpr uint8_t FLAG_SELECTION_VALID = 0x01;
constexpr uint8_t FLAG_SELECTION_CHANGED = 0x02;

constexpr uint8_t PENDING_NONE = 0;
constexpr uint8_t PENDING_CLEAR_CHANGE = 1;

volatile uint8_t statusFlags = 0;
volatile uint8_t selectedAlgorithm = 0;
volatile uint16_t filteredAdc = 0;
volatile uint8_t selectionChangeCount = 0;
volatile uint8_t pendingCommand = PENDING_NONE;
unsigned long lastSampleMs = 0;
uint8_t candidateAlgorithm = 0;
uint8_t candidateSamples = 0;

void onI2CRequest() {
  // Eight-byte identity/status packet:
  // ['L','C',version,flags,selection,adc-hi,adc-lo,change-count]
  TinyWireS.write(0x4C);
  TinyWireS.write(0x43);
  TinyWireS.write(PROTOCOL_VERSION);
  TinyWireS.write(statusFlags);
  TinyWireS.write(selectedAlgorithm);
  TinyWireS.write((uint8_t)(filteredAdc >> 8));
  TinyWireS.write((uint8_t)filteredAdc);
  TinyWireS.write(selectionChangeCount);
}

void onI2CReceive(uint8_t byteCount) {
  if (byteCount == 0 || !TinyWireS.available()) return;
  const uint8_t command = TinyWireS.read();
  while (--byteCount > 0 && TinyWireS.available()) TinyWireS.read();

  if (command == COMMAND_CLEAR_CHANGE) pendingCommand = PENDING_CLEAR_CHANGE;
}

uint16_t readFilteredAdc() {
  uint16_t sum = 0;
  for (uint8_t i = 0; i < 8; ++i) sum += analogRead(ROTARY_ADC_CHANNEL);
  return (sum + 4) / 8;
}

uint8_t decodeAlgorithm(uint16_t adc) {
  static const uint16_t expected[6] = {930, 838, 696, 512, 320, 179};
  uint8_t best = 0;
  uint16_t bestError = 1024;
  for (uint8_t i = 0; i < 6; ++i) {
    const uint16_t error = adc > expected[i] ? adc - expected[i] : expected[i] - adc;
    if (error < bestError) { bestError = error; best = i + 1; }
  }
  return bestError <= 110 ? best : 0;
}

void sampleRotary() {
  const uint16_t adc = readFilteredAdc();
  const uint8_t decoded = decodeAlgorithm(adc);
  noInterrupts();
  filteredAdc = adc;
  interrupts();

  if (decoded != candidateAlgorithm) {
    candidateAlgorithm = decoded;
    candidateSamples = 1;
    return;
  }
  if (candidateSamples < 4) ++candidateSamples;
  if (candidateSamples < 4 || decoded == selectedAlgorithm) return;

  noInterrupts();
  selectedAlgorithm = decoded;
  statusFlags = (decoded ? FLAG_SELECTION_VALID : 0) | FLAG_SELECTION_CHANGED;
  if (selectionChangeCount < 255) ++selectionChangeCount;
  interrupts();
}

void setup() {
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

  if (command == PENDING_CLEAR_CHANGE) {
    noInterrupts();
    selectionChangeCount = 0;
    statusFlags &= (uint8_t)~FLAG_SELECTION_CHANGED;
    interrupts();
  }

  const unsigned long now = millis();
  if (now - lastSampleMs >= 25) {
    lastSampleMs = now;
    sampleRotary();
  }
}
