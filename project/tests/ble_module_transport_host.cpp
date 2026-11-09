// Exercises the actual asynchronous main-side transfer against an I2C peer model.
#include <cassert>
#include <cstdio>
#include <cstring>
#include <functional>
#include <iostream>
#include <string>
#include <vector>
#include "ble_module_protocol.h"
class String : public std::string {
public:
  using std::string::string;
  String() = default;
  String(const std::string &s) : std::string(s) {}
  String(int n) : std::string(std::to_string(n)) {}
};
namespace P = LogicCubeBLE;
constexpr uint8_t BLE_MODULE_ADDRESS = P::Address;
enum ModuleKind { MODULE_NONE, MODULE_BLE, MODULE_IR, MODULE_CRYPTO, MODULE_WIFI };
constexpr uint8_t IR_MODULE_ADDRESS = 0x30, CRYPTO_MODULE_ADDRESS = 0x31, WIFI_MODULE_ADDRESS = 0x32;
struct ModuleView {
  bool connected = false; ModuleKind kind = MODULE_NONE; uint8_t version = 0;
  uint8_t address = 0, flags = 0, events = 0, resultTag[3] = {};
};
struct ScanEntry { String name, address, security; int rssi = 0, channel = 0; };
enum ScanStage { SCAN_IDLE, SCAN_RUNNING, SCAN_READY, SCAN_FAILED };
struct ScanView { ScanEntry entries[60]; int count = 0, total = 0; ScanStage stage = SCAN_IDLE; };
enum ScreenState { SCREEN_MAIN_MENU, SCREEN_MODULE_SCAN, SCREEN_BLE_SCAN };
ScanView bleScan;
ModuleView moduleSlots[2];
ScreenState bleScanReturnScreen = SCREEN_MAIN_MENU, currentScreen = SCREEN_MAIN_MENU;
bool bleScanFromModule = false, screenDrawn = true;
uint8_t bleResultsPort = 0, selectedModulePort = 0;
unsigned long nowMs = 0;
unsigned long millis() { return nowMs; }
void delay(unsigned long ms) { nowMs += ms; }
void beginScan(ScanView &view) { view.count = view.total = 0; view.stage = SCAN_RUNNING; }
void finishScan(ScanView &view, bool ok) { view.stage = ok ? SCAN_READY : SCAN_FAILED; }
void goToScreen(ScreenState s) { currentScreen = s; }
void serialLog(const char *, const String &) {}

int resultCount = 1;
uint8_t peerGeneration = 7;
bool peerBusy = false, badCRC = false, staleChunk = false, peerAck = true, shortRead = false;
bool probing = false;
uint8_t availableAddress = P::Address;
std::vector<uint8_t> peerReply(uint8_t command) {
  std::vector<uint8_t> packet(P::PacketBytes, 0);
  packet[0] = 0x4C;
  if (command >= P::FirstChunk) {
    const uint8_t index = (command - P::FirstChunk) / P::RecordChunks;
    const uint8_t chunk = (command - P::FirstChunk) % P::RecordChunks;
    packet[1] = 0x44; packet[2] = P::Version;
    packet[3] = staleChunk ? peerGeneration - 1 : peerGeneration;
    packet[4] = index; packet[5] = chunk;
    uint8_t record[P::RecordBytes] = {};
    memcpy(record, "Sensor", 6);
    for (int i = 0; i < 6; ++i) record[32 + i] = 0xA0 + i;
    record[38] = (uint8_t)-52; record[39] = 0xFF;
    record[40] = 1; record[41] = 6;
    P::seal(record, sizeof(record));
    const int offset = chunk * P::ChunkPayload;
    const int length = std::min<int>(P::ChunkPayload, P::RecordBytes - offset);
    memcpy(packet.data() + 6, record + offset, length);
  } else {
    packet[1] = 0x42; packet[2] = P::Version;
    packet[3] = P::Ready | (peerBusy ? P::Busy : P::Complete);
    packet[4] = resultCount; packet[5] = peerGeneration;
    packet[7] = resultCount;
  }
  P::seal(packet.data(), packet.size());
  if (badCRC) packet[20] ^= 0x40;
  if (shortRead) packet.pop_back();
  return packet;
}
struct TwoWire {
  uint8_t command = 0;
  uint8_t address = 0;
  std::vector<uint8_t> data;
  size_t cursor = 0;
  int requests = 0;
  void beginTransmission(uint8_t a) { address = a; }
  void write(uint8_t c) { command = c; }
  int endTransmission() { return peerAck && (!probing || address == availableAddress) ? 0 : 2; }
  size_t requestFrom(uint8_t a, uint8_t) {
    ++requests; cursor = 0;
    if (probing && a != availableAddress) data.clear();
    else if (probing && a != P::Address) {
      data = {0x4C, (uint8_t)(a == IR_MODULE_ADDRESS ? 0x49 : a == CRYPTO_MODULE_ADDRESS ? 0x43 : 0x57), 1, 3, 9};
      if (a == CRYPTO_MODULE_ADDRESS) data.insert(data.end(), {0x12, 0x34, 0x56});
    } else data = peerReply(command);
    return data.size();
  }
  int available() { return cursor < data.size(); }
  int read() { return available() ? data[cursor++] : -1; }
} Wire, RightWire;
#include "module_probe_functions.h"
#include "ble_module_control.h"

void resetTest(int count = 1) {
  externalBLEActive = false;
  externalBLEReading = false;
  bleScanFromModule = false;
  bleScanReturnScreen = SCREEN_MAIN_MENU;
  bleScan = ScanView();
  resultCount = count;
  peerBusy = badCRC = staleChunk = shortRead = false;
  peerAck = true;
  ++peerGeneration;
  nowMs = 100;
  Wire.requests = RightWire.requests = 0;
  for (auto &m : moduleSlots) m = {true, MODULE_BLE, P::Version};
  probing = false;
}
void finishTransfer() {
  for (int i = 0; i < 200 && externalBLEActive; ++i) { nowMs += 250; serviceExternalBLEScan(); }
  assert(!externalBLEActive);
}
int main() {
  for (auto address : {IR_MODULE_ADDRESS, CRYPTO_MODULE_ADDRESS, WIFI_MODULE_ADDRESS, BLE_MODULE_ADDRESS}) {
    resetTest(); probing = true; availableAddress = address;
    ModuleView detected;
    assert(detectKnownModule(Wire, detected) && detected.address == address);
    const ModuleKind kind = address == IR_MODULE_ADDRESS ? MODULE_IR : address == CRYPTO_MODULE_ADDRESS ? MODULE_CRYPTO :
                            address == WIFI_MODULE_ADDRESS ? MODULE_WIFI : MODULE_BLE;
    assert(detected.kind == kind);
    if (kind == MODULE_CRYPTO) assert(detected.resultTag[0] == 0x12 && detected.resultTag[2] == 0x56);
    if (kind == MODULE_BLE) { badCRC = true; assert(!detectKnownModule(Wire, detected)); }
  }
  for (int count : {0, 1, (int)P::MaxResults}) {
    resetTest(count); startExternalBLEScan(1, true); finishTransfer();
    assert(bleScan.stage == SCAN_READY && bleScan.count == count);
    assert(Wire.requests == 0 && RightWire.requests > 0);
    if (count) {
      assert(bleScan.entries[0].name == "Sensor");
      assert(bleScan.entries[0].address == "A0:A1:A2:A3:A4:A5");
      assert(bleScan.entries[0].rssi == -52);
    }
  }
  resetTest(); startExternalBLEScan(0, true); badCRC = true; finishTransfer();
  assert(bleScan.stage == SCAN_FAILED && bleScan.count == 0);
  resetTest(); startExternalBLEScan(0, true); shortRead = true; finishTransfer();
  assert(bleScan.stage == SCAN_FAILED);
  resetTest(); startExternalBLEScan(0, true); staleChunk = true; finishTransfer();
  assert(bleScan.stage == SCAN_FAILED && bleScan.count == 0);
  resetTest(); startExternalBLEScan(0, true); moduleSlots[0].connected = false; finishTransfer();
  assert(bleScan.stage == SCAN_FAILED);
  resetTest(); peerBusy = true; startExternalBLEScan(0, true); finishTransfer();
  assert(bleScan.stage == SCAN_FAILED); // Bounded timeout even with healthy busy responses.
  resetTest(); peerAck = false; startExternalBLEScan(0, true);
  assert(!externalBLEActive && bleScan.stage == SCAN_FAILED);
  resetTest(); bleScanReturnScreen = SCREEN_MODULE_SCAN; bleScanFromModule = true;
  bleResultsPort = 0; moduleSlots[0].connected = false;
  assert(startPreferredExternalBLEScan() && bleScan.stage == SCAN_FAILED);
  std::cout << "PASS: IR/Crypto/WiFi/BLE identification, both ports, zero/max results, CRC, short read, stale generation, disconnect, timeout, no silent fallback\n";
}
