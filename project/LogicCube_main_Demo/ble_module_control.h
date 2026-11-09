#pragma once
#include "ble_module_protocol.h"

bool externalBLEActive = false, externalBLEReading = false;
bool externalBLEStartRequested = false;
uint8_t externalBLEPort = 0, externalBLECount = 0, externalBLEIndex = 0;
uint8_t externalBLEChunk = 0, externalBLEGeneration = 0, externalBLEFailures = 0;
unsigned long externalBLEStartedMs = 0, externalBLELastPollMs = 0;
uint8_t externalBLERecord[LogicCubeBLE::RecordBytes] = {};

bool readBLEPacketOnPort(uint8_t port, uint8_t command, uint8_t *packet) {
  TwoWire &bus = port == 0 ? Wire : RightWire;
  bus.beginTransmission(BLE_MODULE_ADDRESS);
  bus.write(command);
  if (bus.endTransmission() != 0) return false;
  delay(5); // STOP lets the C3 Wire task consume the command before its read.
  if (bus.requestFrom((uint8_t)BLE_MODULE_ADDRESS,
                      (uint8_t)LogicCubeBLE::PacketBytes) != LogicCubeBLE::PacketBytes) {
    while (bus.available()) bus.read();
    return false;
  }
  for (uint8_t i = 0; i < LogicCubeBLE::PacketBytes; ++i) packet[i] = bus.read();
  return LogicCubeBLE::valid(packet, LogicCubeBLE::PacketBytes);
}

void failExternalBLEScan(const char *reason) {
  externalBLEActive = false;
  bleScan.count = 0;
  bleScan.total = 0;
  finishScan(bleScan, false);
  serialLog("BLE MODULE", reason);
}

void externalBLEPacketFailed(const char *reason) {
  if (++externalBLEFailures >= 3) failExternalBLEScan(reason);
}

void startExternalBLEScan(uint8_t port, bool startRadioScan) {
  if (externalBLEActive) return;
  if (!moduleSlots[port].connected || moduleSlots[port].kind != MODULE_BLE) {
    bleScanFromModule = true;
    bleResultsPort = port;
    failExternalBLEScan("BLE module is disconnected");
    return;
  }
  if (!bleScanFromModule || bleResultsPort != port) screenDrawn = false;
  bleScanFromModule = true;
  bleResultsPort = port;
  externalBLEPort = port;
  externalBLEStartRequested = startRadioScan;
  externalBLEReading = false;
  externalBLECount = externalBLEIndex = externalBLEChunk = externalBLEFailures = 0;
  externalBLEStartedMs = millis();
  externalBLELastPollMs = millis();
  beginScan(bleScan);
  if (startRadioScan) {
    TwoWire &bus = port == 0 ? Wire : RightWire;
    bus.beginTransmission(BLE_MODULE_ADDRESS);
    bus.write(LogicCubeBLE::StartScan);
    if (bus.endTransmission() != 0) {
      failExternalBLEScan("Scan command not acknowledged");
      return;
    }
  }
  externalBLEActive = true;
  serialLog("BLE MODULE", startRadioScan ? "External C3 scan requested" : "Reading C3 saved results");
}

void openBLEModuleResults(bool startScan) {
  if (externalBLEActive && externalBLEPort != selectedModulePort) {
    serialLog("BLE MODULE", "Wait for the other port's BLE transfer");
    return;
  }
  bleScanReturnScreen = SCREEN_MODULE_SCAN;
  goToScreen(SCREEN_BLE_SCAN);
  startExternalBLEScan(selectedModulePort, startScan);
}

bool startPreferredExternalBLEScan() {
  if (externalBLEActive) return true;
  if (bleScanReturnScreen == SCREEN_MODULE_SCAN && bleScanFromModule) {
    startExternalBLEScan(bleResultsPort, true);
    return true; // Never silently switch to the S3 radio for a module screen.
  }
  for (uint8_t i = 0; i < 2; ++i) {
    const uint8_t port = i == 0 ? selectedModulePort : 1 - selectedModulePort;
    if (moduleSlots[port].connected && moduleSlots[port].kind == MODULE_BLE) {
      startExternalBLEScan(port, true);
      return true;
    }
  }
  return false;
}

void serviceExternalBLEScan() {
  if (!externalBLEActive) return;
  namespace P = LogicCubeBLE;
  const ModuleView &module = moduleSlots[externalBLEPort];
  if (!module.connected || module.kind != MODULE_BLE || module.version != P::Version) {
    failExternalBLEScan("Module disconnected or firmware changed");
    return;
  }
  if (millis() - externalBLEStartedMs > 25000) {
    failExternalBLEScan("Scan/result transfer timed out");
    return;
  }
  const unsigned long interval = externalBLEReading ? 30 : 200;
  if (millis() - externalBLELastPollMs < interval) return;
  externalBLELastPollMs = millis();
  uint8_t packet[P::PacketBytes];
  if (!externalBLEReading) {
    if (!readBLEPacketOnPort(externalBLEPort, P::ReadStatus, packet) || !P::statusValid(packet)) {
      externalBLEPacketFailed("Status read/checksum failed");
      return;
    }
    externalBLEFailures = 0;
    if (packet[3] & P::Failed) { failExternalBLEScan("C3 radio scan failed"); return; }
    if (packet[3] & P::Busy) return;
    if (!(packet[3] & P::Complete)) {
      if (externalBLEStartRequested) {
        if (millis() - externalBLEStartedMs > 2000)
          failExternalBLEScan("C3 restarted or scan command was not accepted");
        return;
      }
      externalBLEActive = false;
      finishScan(bleScan, true); // An idle module has no volatile saved results.
      return;
    }
    externalBLECount = packet[4];
    externalBLEGeneration = packet[5];
    bleScan.total = (uint16_t)packet[7] | ((uint16_t)packet[8] << 8);
    if (bleScan.total < externalBLECount) { failExternalBLEScan("Invalid BLE result total"); return; }
    externalBLEReading = true;
    if (!externalBLECount) {
      externalBLEActive = false;
      finishScan(bleScan, true);
    }
    return;
  }
  const uint8_t command = P::FirstChunk + externalBLEIndex * P::RecordChunks + externalBLEChunk;
  if (!readBLEPacketOnPort(externalBLEPort, command, packet) || packet[0] != 0x4C ||
      packet[1] != 0x44 || packet[2] != P::Version || packet[3] != externalBLEGeneration ||
      packet[4] != externalBLEIndex || packet[5] != externalBLEChunk) {
    externalBLEPacketFailed("BLE result checksum/identity/generation failed");
    return;
  }
  const uint8_t offset = externalBLEChunk * P::ChunkPayload;
  const uint8_t remaining = P::RecordBytes - offset;
  memcpy(externalBLERecord + offset, packet + 6,
         remaining < P::ChunkPayload ? remaining : P::ChunkPayload);
  if (++externalBLEChunk < P::RecordChunks) return;
  externalBLEChunk = 0;
  const int16_t rssi = (int16_t)((uint16_t)externalBLERecord[38] |
                                          ((uint16_t)externalBLERecord[39] << 8));
  if (!P::valid(externalBLERecord, P::RecordBytes) || externalBLERecord[41] > P::NameBytes ||
      externalBLERecord[40] > 3 || rssi < -127 || rssi > 20) {
    externalBLEPacketFailed("Invalid BLE record");
    return;
  }
  externalBLEFailures = 0;
  char name[P::NameBytes + 1] = {};
  memcpy(name, externalBLERecord, externalBLERecord[41]);
  ScanEntry &entry = bleScan.entries[externalBLEIndex];
  entry.name = name[0] ? name : "<no name>";
  char address[18];
  snprintf(address, sizeof(address), "%02X:%02X:%02X:%02X:%02X:%02X",
    externalBLERecord[32], externalBLERecord[33], externalBLERecord[34],
    externalBLERecord[35], externalBLERecord[36], externalBLERecord[37]);
  entry.address = address;
  entry.rssi = rssi;
  entry.channel = 0;
  entry.security = "";
  if (++externalBLEIndex == externalBLECount) {
    bleScan.count = externalBLECount;
    externalBLEActive = false;
    finishScan(bleScan, true);
    serialLog("BLE MODULE", String("Found ") + String(bleScan.total) +
              "; stored " + String(bleScan.count));
  }
}
