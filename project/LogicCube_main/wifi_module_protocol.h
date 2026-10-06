#pragma once
#include <stdint.h>
#include <stddef.h>

namespace LogicCubeWiFi {
constexpr uint8_t Version = 6;
constexpr uint8_t NetworkVersion = 6;
constexpr uint8_t BeginNetworkFrame = 0x60;
constexpr uint8_t AbortNetworkFrame = 0x61;
constexpr uint8_t ReadNetworkStatus = 0x62;
constexpr uint8_t FirstNetworkChunk = 0xC0;
constexpr uint16_t NetworkPayloadBytes = 1024;
enum NetworkState : uint8_t { NetIdle, NetReceiving, NetBusy, NetDone, NetError };
enum NetworkError : uint8_t { NetOK, NetInvalid, NetCRC, NetUnavailable, NetDisabled, NetNotConnected, NetIO, NetTimeout, NetTooLarge };
enum NetworkOp : uint8_t {
  ConfigureStation = 1, ConnectStation, DisconnectStation, ConfigureAP,
  ConfigureEndpoint, StartWeb, StopWeb, OpenTCP, SendTCP, ReadTCP, CloseTCP,
  OpenUDP, SendUDP, ReadUDP, CloseUDP, HTTPGet, HTTPPost, ReadWebMessage,
  StopNetwork, SetFeatures, SaveConfiguration, LoadConfiguration, ResetConfiguration,
  ConfigureScan
};
enum Feature : uint16_t { FeatureScan = 1, FeatureAP = 2, FeatureSTA = 4,
  FeatureWeb = 8, FeatureTCP = 16, FeatureUDP = 32, FeatureHTTP = 64, AllFeatures = 127 };
constexpr uint8_t ExtendedVersion = 4;
constexpr uint8_t ScanVersion = 2;
constexpr uint8_t APVersion = 3;
constexpr uint8_t PacketBytes = 5;
constexpr uint8_t MaxResults = 60;
constexpr uint8_t RecordBytes = 45;
constexpr uint8_t RecordChunks = RecordBytes / PacketBytes;
constexpr uint8_t StartScan = 0x20;
constexpr uint8_t ReadStatus = 0x21;
constexpr uint8_t StartScan2G = 0x22;
constexpr uint8_t StartScan5G = 0x23;
constexpr uint8_t StartAP2G = 0x24;
constexpr uint8_t StartAP5G = 0x25;
constexpr uint8_t StopAP = 0x26;
constexpr uint8_t ReadAPStatus = 0x27;
enum Band : uint8_t { BothBands = 0, Band2G = 1, Band5G = 2 };
enum APState : uint8_t { APOff = 0, APStarting, APRunning, APFailed };
constexpr const char *APPassword = "LogicCube123";
inline const char *apSSID(uint8_t band) {
  return band == Band5G ? "LogicCube-C5-5G" : "LogicCube-C5-2G";
}
inline const char *bandText(uint8_t band) {
  return band == Band2G ? "2.4 GHz" : band == Band5G ? "5 GHz" : "2.4 + 5 GHz";
}
constexpr uint8_t FirstChunk = 0x40;
constexpr uint8_t LastChunk = FirstChunk + RecordChunks;
constexpr uint8_t FirstBulkChunk = 0x50;
constexpr uint8_t BulkPacketBytes = 25;
static_assert((NetworkPayloadBytes + BulkPacketBytes - 1) / BulkPacketBytes <= 64,
              "Network reply chunks must fit 0xC0..0xFF");
constexpr uint8_t BulkChunks = (RecordBytes + BulkPacketBytes - 1) / BulkPacketBytes;
inline uint8_t bulkChunkBytes(uint8_t chunk) {
  const uint8_t remaining = RecordBytes - chunk * BulkPacketBytes;
  return remaining < BulkPacketBytes ? remaining : BulkPacketBytes;
}
constexpr uint8_t SelectRecord = 0x80;
constexpr uint8_t LastRecord = SelectRecord + MaxResults;
static_assert(MaxResults <= 63, "Status count uses six bits");
static_assert(LastRecord <= 255, "Record commands must fit one byte");
enum State : uint8_t { Idle = 0, Busy = 1, Complete = 2, Failed = 3 };
enum Security : uint8_t { Open = 0, Wep, Wpa, Wpa2, WpaMixed, Wpa3, Enterprise, Other };
// Record: SSID[32], BSSID[6], signed RSSI LE[2], channel, security,
// SSID length, CRC16-CCITT LE[2]. Results stay frozen until the next scan.
inline uint16_t crc16(const uint8_t *data, size_t size) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < size; ++i) {
    crc ^= (uint16_t)data[i] << 8;
    for (uint8_t bit = 0; bit < 8; ++bit)
      crc = (crc & 0x8000) ? (uint16_t)((crc << 1) ^ 0x1021) : (uint16_t)(crc << 1);
  }
  return crc;
}
inline const char *securityText(uint8_t value) {
  switch (value) {
    case Open: return "OPEN";
    case Wep: return "WEP";
    case Wpa: return "WPA";
    case Wpa2: return "WPA2";
    case WpaMixed: return "WPA/WPA2";
    case Wpa3: return "WPA3";
    case Enterprise: return "ENTERPRISE";
    default: return "SEC";
  }
}
}
