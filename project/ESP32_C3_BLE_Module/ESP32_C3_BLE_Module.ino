// LogicCube external BLE scanner. ESP32-C3-DevKitM-1, Arduino-ESP32 3.3.12.
// Pogo: 3V3/GND, SDA GPIO4, SCL GPIO5, address 0x33. No external LED.
#include <Arduino.h>
#include <Wire.h>
#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include "ble_module_protocol.h"

#if !CONFIG_IDF_TARGET_ESP32C3
#error "Select ESP32C3 Dev Module for the external BLE module."
#endif
#if !SOC_I2C_SUPPORT_SLAVE
#error "This target/core must support I2C slave mode."
#endif

namespace P = LogicCubeBLE;
constexpr int SDA_PIN = 4, SCL_PIN = 5;
portMUX_TYPE stateLock = portMUX_INITIALIZER_UNLOCKED;
uint8_t records[P::MaxResults][P::RecordBytes] = {};
uint8_t staging[P::MaxResults][P::RecordBytes] = {};
uint8_t flags = P::Ready, count = 0, generation = 0, errorCode = P::OK;
uint16_t total = 0;
uint8_t replyCommand = P::Identity;
bool scanRequested = false;
bool initialized = false;
bool i2cReady = false;
unsigned long lastHeartbeat = 0;

// Wire callbacks run independently of loop(), which performs the radio scan.
// Never call radio, Serial or String APIs while stateLock is held.
void acceptCommand(uint8_t command) {
  portENTER_CRITICAL(&stateLock);
  replyCommand = command;
  if (command == P::StartScan && !(flags & P::Busy)) {
    ++generation;
    count = 0;
    total = 0;
    errorCode = P::OK;
    flags = P::Ready | P::Busy;
    scanRequested = true;
  } else if (command == P::Clear) {
    if (flags & P::Busy) errorCode = P::BusyError;
    else {
      ++generation;
      count = 0;
      total = 0;
      flags = P::Ready;
      errorCode = P::OK;
    }
  }
  portEXIT_CRITICAL(&stateLock);
}

void receiveCommand(int length) {
  const int command = Wire.available() ? Wire.read() : -1;
  while (Wire.available()) Wire.read();
  if (length == 1 && command >= 0) acceptCommand((uint8_t)command);
}

void sendReply() {
  uint8_t packet[P::PacketBytes] = {};
  portENTER_CRITICAL(&stateLock);
  const uint8_t command = replyCommand;
  replyCommand = P::Identity; // A normal identity read never returns a stale chunk.
  const bool chunkRequest = command >= P::FirstChunk &&
      command < P::FirstChunk + P::MaxResults * P::RecordChunks;
  const uint8_t index = chunkRequest ? (command - P::FirstChunk) / P::RecordChunks : 0;
  const uint8_t chunk = chunkRequest ? (command - P::FirstChunk) % P::RecordChunks : 0;
  packet[0] = 0x4C;
  if (chunkRequest && (flags & P::Complete) && index < count) {
    packet[1] = 0x44;
    packet[2] = P::Version;
    packet[3] = generation;
    packet[4] = index;
    packet[5] = chunk;
    const uint8_t offset = chunk * P::ChunkPayload;
    const uint8_t remaining = P::RecordBytes - offset;
    memcpy(packet + 6, records[index] + offset,
           remaining < P::ChunkPayload ? remaining : P::ChunkPayload);
  } else {
    packet[1] = 0x42;
    packet[2] = P::Version;
    packet[3] = flags;
    packet[4] = count;
    packet[5] = generation;
    packet[6] = errorCode;
    packet[7] = (uint8_t)total;
    packet[8] = (uint8_t)(total >> 8);
  }
  portEXIT_CRITICAL(&stateLock);
  P::seal(packet, sizeof(packet));
  Wire.write(packet, sizeof(packet));
}

void scanFailed() {
  portENTER_CRITICAL(&stateLock);
  flags = P::Ready | P::Failed;
  errorCode = P::RadioFailure;
  portEXIT_CRITICAL(&stateLock);
  Serial.println("[BLE-MODULE] scan failed");
}

void runScan() {
  Serial.println("[BLE-MODULE] scan started (4 seconds)");
  if (!initialized) {
    BLEDevice::init("LogicCube-BLE");
    initialized = true;
  }
  BLEScan *scanner = BLEDevice::getScan();
  if (!scanner) { scanFailed(); return; }
  scanner->setActiveScan(true); // Obtain scan-response names when offered.
  scanner->setInterval(100);
  scanner->setWindow(60);
  BLEScanResults *results = scanner->start(4, false);
  if (!results) { scanner->clearResults(); scanFailed(); return; }
  const int found = results->getCount();
  uint8_t kept = 0;
  memset(staging, 0, sizeof(staging));
  for (int i = 0; i < found; ++i) {
    BLEAdvertisedDevice device = results->getDevice(i);
    const int16_t rssi = device.getRSSI();
    uint8_t position = kept;
    while (position > 0) {
      const int16_t previous = (int16_t)((uint16_t)staging[position - 1][38] |
                                              ((uint16_t)staging[position - 1][39] << 8));
      if (rssi <= previous) break;
      --position;
    }
    if (position >= P::MaxResults) continue;
    const uint8_t last = kept < P::MaxResults ? kept : P::MaxResults - 1;
    for (uint8_t n = last; n > position; --n)
      memcpy(staging[n], staging[n - 1], P::RecordBytes);
    uint8_t *record = staging[position];
    memset(record, 0, P::RecordBytes);
    const String name = device.haveName() ? String(device.getName().c_str()) : String();
    const uint8_t length = name.length() > P::NameBytes ? P::NameBytes : name.length();
    memcpy(record, name.c_str(), length);
    // Parse the canonical printed address to preserve its display byte order.
    const String address = device.getAddress().toString().c_str();
    unsigned b[6] = {};
    if (sscanf(address.c_str(), "%02x:%02x:%02x:%02x:%02x:%02x",
               &b[0], &b[1], &b[2], &b[3], &b[4], &b[5]) == 6)
      for (uint8_t n = 0; n < 6; ++n) record[32 + n] = (uint8_t)b[n];
    record[38] = (uint8_t)rssi;
    record[39] = (uint8_t)((uint16_t)rssi >> 8);
    record[40] = (uint8_t)device.getAddressType();
    record[41] = length;
    P::seal(record, P::RecordBytes);
    if (kept < P::MaxResults) ++kept;
  }
  scanner->clearResults();
  portENTER_CRITICAL(&stateLock);
  memcpy(records, staging, sizeof(records));
  count = kept;
  total = found > 65535 ? 65535 : found;
  errorCode = P::OK;
  flags = P::Ready | P::Complete;
  portEXIT_CRITICAL(&stateLock);
  Serial.printf("[BLE-MODULE] scan complete found=%d stored=%u\n", found, kept);
  for (uint8_t i = 0; i < kept; ++i) {
    char name[P::NameBytes + 1] = {};
    memcpy(name, staging[i], staging[i][41]);
    Serial.printf("[BLE-MODULE] %u name=%s address=%02X:%02X:%02X:%02X:%02X:%02X rssi=%d\n",
      i, name[0] ? name : "<no name>", staging[i][32], staging[i][33], staging[i][34],
      staging[i][35], staging[i][36], staging[i][37],
      (int16_t)((uint16_t)staging[i][38] | ((uint16_t)staging[i][39] << 8)));
  }
}

void printStatus() {
  uint8_t f, c, g, e;
  uint16_t t;
  portENTER_CRITICAL(&stateLock);
  f = flags; c = count; g = generation; e = errorCode; t = total;
  portEXIT_CRITICAL(&stateLock);
  Serial.printf("[BLE-MODULE] uptime_ms=%lu i2c=%s address=0x33 flags=%u count=%u total=%u generation=%u error=%u heap=%lu\n",
    millis(), i2cReady ? "READY" : "FAILED", f, c, t, g, e, (unsigned long)ESP.getFreeHeap());
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Wire.onReceive(receiveCommand);
  Wire.onRequest(sendReply);
  i2cReady = Wire.begin((uint8_t)P::Address, SDA_PIN, SCL_PIN, 25000);
  Serial.println("LogicCube ESP32-C3 BLE module v1 / SDA=GPIO4 SCL=GPIO5");
  Serial.println("Commands: s=scan, c=clear, ?=status. No LED required.");
  printStatus();
}

void loop() {
  for (uint8_t n = 0; n < 16 && Serial.available(); ++n) {
    const char command = (char)Serial.read();
    if (command == 's') acceptCommand(P::StartScan);
    else if (command == 'c') acceptCommand(P::Clear);
    else if (command == '?') printStatus();
  }
  bool start = false;
  portENTER_CRITICAL(&stateLock);
  start = scanRequested;
  scanRequested = false;
  portEXIT_CRITICAL(&stateLock);
  if (start) runScan();
  if (millis() - lastHeartbeat >= 5000) { lastHeartbeat = millis(); printStatus(); }
  delay(5);
}
