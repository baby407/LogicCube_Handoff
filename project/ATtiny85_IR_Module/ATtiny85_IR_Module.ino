// LogicCube IR learn/replay sub-module firmware
// Target: ATtiny85, 8 MHz internal clock, programmed with Arduino as ISP
// I2C address: 0x30
//
// Physical ATtiny85 pins:
//   pin 2 / PB3: KY-022 signal input
//   pin 3 / PB4: optional visible status LED (may be left disconnected)
//   pin 5 / PB0: I2C SDA
//   pin 6 / PB1: S8050 IR transmitter control
//   pin 7 / PB2: I2C SCL

#include <TinyWireS.h>
#include <EEPROM.h>
#include <avr/interrupt.h>

constexpr uint8_t I2C_ADDRESS = 0x30;
constexpr uint8_t IR_RX_PIN = 3;
constexpr uint8_t STATUS_LED_PIN = 4;
constexpr uint8_t IR_TX_PIN = 1;

constexpr uint8_t PROTOCOL_VERSION = 2;
constexpr uint8_t COMMAND_CLEAR_ACTIVITY = 0x01;
constexpr uint8_t COMMAND_TEST_TRANSMIT = 0x02;
constexpr uint8_t COMMAND_RECORD = 0x10;
constexpr uint8_t COMMAND_REPLAY = 0x11;
constexpr uint8_t COMMAND_ERASE = 0x12;

constexpr uint8_t FLAG_IR_ACTIVITY = 0x01;
constexpr uint8_t FLAG_LAST_TRANSMITTED = 0x02;
constexpr uint8_t FLAG_RECORDING = 0x04;
constexpr uint8_t FLAG_RECORD_STORED = 0x08;
constexpr uint8_t FLAG_ERROR = 0x10;

// One raw frame. Durations alternate LOW mark / HIGH space and are stored in
// 10 us ticks. 100 entries use 200 bytes of SRAM and 204 EEPROM bytes.
constexpr uint8_t MAX_RAW_DURATIONS = 100;
constexpr uint8_t MIN_RAW_DURATIONS = 6;
constexpr uint16_t RAW_TICK_US = 10;
constexpr uint16_t MAX_DURATION_TICKS = 6000;  // 60 ms per mark/space
constexpr unsigned long RECORD_WAIT_MS = 5000;
constexpr unsigned long FRAME_GAP_US = 15000;
constexpr unsigned long MAX_FRAME_US = 250000;
constexpr uint8_t REPLAY_REPEAT_COUNT = 2;
constexpr uint16_t REPLAY_GAP_MS = 300;

constexpr uint8_t EEPROM_MAGIC = 0xA5;
constexpr uint8_t EEPROM_FORMAT = 0x01;
constexpr int EEPROM_ADDR_MAGIC = 0;
constexpr int EEPROM_ADDR_FORMAT = 1;
constexpr int EEPROM_ADDR_COUNT = 2;
constexpr int EEPROM_ADDR_CRC = 3;
constexpr int EEPROM_ADDR_DATA = 4;

volatile uint8_t statusFlags = 0;
volatile bool recordRequested = false;
volatile bool replayRequested = false;
volatile bool eraseRequested = false;
volatile bool testTransmitRequested = false;

uint16_t rawDurations[MAX_RAW_DURATIONS];
uint8_t rawCount = 0;
bool previousIrLevel = HIGH;
unsigned long lastIrActivityMs = 0;
constexpr unsigned long STATUS_LED_HOLD_MS = 180;

uint8_t recordingCrc(uint8_t count) {
  uint8_t crc = 0x5A ^ count;
  for (uint8_t i = 0; i < count; ++i) {
    crc ^= lowByte(rawDurations[i]);
    crc = (uint8_t)((crc << 1) | (crc >> 7));
    crc ^= highByte(rawDurations[i]);
    crc = (uint8_t)((crc << 1) | (crc >> 7));
  }
  return crc;
}

void loadRecording() {
  rawCount = 0;
  if (EEPROM.read(EEPROM_ADDR_MAGIC) != EEPROM_MAGIC ||
      EEPROM.read(EEPROM_ADDR_FORMAT) != EEPROM_FORMAT) return;

  const uint8_t count = EEPROM.read(EEPROM_ADDR_COUNT);
  if (count < MIN_RAW_DURATIONS || count > MAX_RAW_DURATIONS) return;

  int address = EEPROM_ADDR_DATA;
  for (uint8_t i = 0; i < count; ++i) {
    const uint8_t low = EEPROM.read(address++);
    const uint8_t high = EEPROM.read(address++);
    rawDurations[i] = (uint16_t)low | ((uint16_t)high << 8);
  }
  if (recordingCrc(count) != EEPROM.read(EEPROM_ADDR_CRC)) return;

  rawCount = count;
  statusFlags |= FLAG_RECORD_STORED;
}

void saveRecording() {
  EEPROM.update(EEPROM_ADDR_MAGIC, 0x00);  // invalidate during the write
  EEPROM.update(EEPROM_ADDR_FORMAT, EEPROM_FORMAT);
  EEPROM.update(EEPROM_ADDR_COUNT, rawCount);
  EEPROM.update(EEPROM_ADDR_CRC, recordingCrc(rawCount));

  int address = EEPROM_ADDR_DATA;
  for (uint8_t i = 0; i < rawCount; ++i) {
    EEPROM.update(address++, lowByte(rawDurations[i]));
    EEPROM.update(address++, highByte(rawDurations[i]));
  }
  EEPROM.update(EEPROM_ADDR_MAGIC, EEPROM_MAGIC);  // commit last
}

void eraseRecording() {
  EEPROM.update(EEPROM_ADDR_MAGIC, 0xFF);
  rawCount = 0;
  statusFlags &= ~(FLAG_RECORD_STORED | FLAG_LAST_TRANSMITTED | FLAG_ERROR);
}

void onI2CRequest() {
  // Fixed five-byte identity/status packet:
  // ['L', 'I', protocol version, flags, saved raw duration count]
  TinyWireS.write(0x4C);
  TinyWireS.write(0x49);
  TinyWireS.write(PROTOCOL_VERSION);
  TinyWireS.write(statusFlags);
  TinyWireS.write(rawCount);
}

void onI2CReceive(uint8_t byteCount) {
  while (byteCount-- > 0 && TinyWireS.available()) {
    const uint8_t command = TinyWireS.read();
    if (command == COMMAND_CLEAR_ACTIVITY) {
      statusFlags &= ~FLAG_IR_ACTIVITY;
    } else if (command == COMMAND_TEST_TRANSMIT) {
      testTransmitRequested = true;
    } else if (command == COMMAND_RECORD) {
      recordRequested = true;
    } else if (command == COMMAND_REPLAY) {
      replayRequested = true;
    } else if (command == COMMAND_ERASE) {
      eraseRequested = true;
    }
  }
}

void delayCarrierSpace(uint32_t durationUs) {
  while (durationUs > 16000) {
    delayMicroseconds(16000);
    durationUs -= 16000;
  }
  delayMicroseconds((uint16_t)durationUs);
}

void send38kHzBurst(uint32_t durationUs) {
  const uint16_t cycles = (uint16_t)(durationUs / 26UL);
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
  for (uint8_t i = 0; i < 24; ++i) {
    send38kHzBurst(1000);
    delay(4);
    TinyWireS_stop_check();
  }
  digitalWrite(IR_TX_PIN, LOW);
  statusFlags |= FLAG_LAST_TRANSMITTED;
}

void replayRecording() {
  statusFlags &= ~(FLAG_LAST_TRANSMITTED | FLAG_ERROR);
  if (rawCount < MIN_RAW_DURATIONS) {
    statusFlags |= FLAG_ERROR;
    return;
  }

  for (uint8_t repeat = 0; repeat < REPLAY_REPEAT_COUNT; ++repeat) {
    // KY-022 output starts LOW for the first carrier mark, so even entries are
    // marks and odd entries are spaces.
    for (uint8_t i = 0; i < rawCount; ++i) {
      const uint32_t durationUs = (uint32_t)rawDurations[i] * RAW_TICK_US;
      if ((i & 1) == 0) send38kHzBurst(durationUs);
      else delayCarrierSpace(durationUs);
    }
    digitalWrite(IR_TX_PIN, LOW);

    if (repeat + 1 < REPLAY_REPEAT_COUNT) {
      delay(REPLAY_GAP_MS);
      TinyWireS_stop_check();
    }
  }
  statusFlags |= FLAG_LAST_TRANSMITTED;
}

bool captureRecording() {
  statusFlags &= ~(FLAG_RECORD_STORED | FLAG_LAST_TRANSMITTED | FLAG_ERROR);
  statusFlags |= FLAG_RECORDING;
  rawCount = 0;

  const unsigned long waitStarted = millis();
  while (digitalRead(IR_RX_PIN) == HIGH) {
    TinyWireS_stop_check();
    if (millis() - waitStarted >= RECORD_WAIT_MS) {
      statusFlags &= ~FLAG_RECORDING;
      statusFlags |= FLAG_ERROR;
      loadRecording();
      return false;
    }
  }

  uint8_t level = LOW;
  unsigned long lastEdgeUs = micros();
  const unsigned long frameStartedUs = lastEdgeUs;

  while (true) {
    const uint8_t currentLevel = digitalRead(IR_RX_PIN);
    const unsigned long nowUs = micros();

    if (currentLevel != level) {
      uint32_t durationUs = nowUs - lastEdgeUs;
      uint32_t ticks = (durationUs + RAW_TICK_US / 2) / RAW_TICK_US;
      if (ticks == 0) ticks = 1;
      if (ticks > MAX_DURATION_TICKS) ticks = MAX_DURATION_TICKS;
      if (rawCount >= MAX_RAW_DURATIONS) {
        statusFlags &= ~FLAG_RECORDING;
        statusFlags |= FLAG_ERROR;
        rawCount = 0;
        loadRecording();
        return false;
      }
      rawDurations[rawCount++] = (uint16_t)ticks;
      level = currentLevel;
      lastEdgeUs = nowUs;
    }

    // A long HIGH space marks the end of one remote-control frame. It is not
    // saved because replay only needs the alternating marks/spaces before it.
    if (level == HIGH && nowUs - lastEdgeUs >= FRAME_GAP_US) break;
    if (nowUs - frameStartedUs >= MAX_FRAME_US) {
      statusFlags &= ~FLAG_RECORDING;
      statusFlags |= FLAG_ERROR;
      rawCount = 0;
      loadRecording();
      return false;
    }
  }

  statusFlags &= ~FLAG_RECORDING;
  if (rawCount < MIN_RAW_DURATIONS) {
    statusFlags |= FLAG_ERROR;
    rawCount = 0;
    loadRecording();
    return false;
  }

  saveRecording();
  statusFlags |= FLAG_RECORD_STORED | FLAG_IR_ACTIVITY;
  lastIrActivityMs = millis();
  return true;
}

void setup() {
  pinMode(IR_RX_PIN, INPUT_PULLUP);
  pinMode(STATUS_LED_PIN, OUTPUT);
  pinMode(IR_TX_PIN, OUTPUT);
  digitalWrite(STATUS_LED_PIN, LOW);
  digitalWrite(IR_TX_PIN, LOW);

  loadRecording();
  TinyWireS.begin(I2C_ADDRESS);
  TinyWireS.onRequest(onI2CRequest);
  TinyWireS.onReceive(onI2CReceive);
}

void loop() {
  TinyWireS_stop_check();

  if (recordRequested) {
    recordRequested = false;
    captureRecording();
  } else if (replayRequested) {
    replayRequested = false;
    replayRecording();
  } else if (eraseRequested) {
    eraseRequested = false;
    eraseRecording();
  } else if (testTransmitRequested) {
    testTransmitRequested = false;
    sendTestPattern();
  }

  const bool irLevel = digitalRead(IR_RX_PIN);
  if (previousIrLevel == HIGH && irLevel == LOW &&
      !(statusFlags & FLAG_RECORDING)) {
    statusFlags |= FLAG_IR_ACTIVITY;
    lastIrActivityMs = millis();
  }
  previousIrLevel = irLevel;

  const bool showActivity =
      ((statusFlags & FLAG_RECORDING) != 0) ||
      ((statusFlags & FLAG_IR_ACTIVITY) &&
       (millis() - lastIrActivityMs < STATUS_LED_HOLD_MS));
  digitalWrite(STATUS_LED_PIN, showActivity ? HIGH : LOW);
}
