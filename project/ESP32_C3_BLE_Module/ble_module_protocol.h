#pragma once
#include <stddef.h>
#include <stdint.h>

namespace LogicCubeBLE {
constexpr uint8_t Address = 0x33;
constexpr uint8_t Version = 1;
constexpr uint8_t PacketBytes = 32;
constexpr uint8_t MaxResults = 20;
constexpr uint8_t NameBytes = 32;
constexpr uint8_t RecordBytes = 45;
constexpr uint8_t ChunkPayload = 24;
constexpr uint8_t RecordChunks = (RecordBytes + ChunkPayload - 1) / ChunkPayload;
constexpr uint8_t Identity = 0x00, StartScan = 0x20, ReadStatus = 0x21, Clear = 0x22;
constexpr uint8_t FirstChunk = 0x40;
constexpr uint8_t Ready = 0x01, Busy = 0x02, Complete = 0x04, Failed = 0x08;
enum Error : uint8_t { OK, RadioFailure, BusyError, InvalidCommand };
// Status: L B version flags count generation error totalLE[2] ... CRC16LE[2].
// Chunk: L D version generation index chunk payload[24] CRC16LE[2].
// Record: name[32], address[6], RSSI int16LE, addressType, nameLength,
// reserved, CRC16LE[2]. Results are frozen until StartScan/Clear.
inline uint16_t crc16(const uint8_t *data, size_t size) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < size; ++i) {
    crc ^= (uint16_t)data[i] << 8;
    for (uint8_t bit = 0; bit < 8; ++bit)
      crc = (crc & 0x8000) ? (uint16_t)((crc << 1) ^ 0x1021) : (uint16_t)(crc << 1);
  }
  return crc;
}
inline void seal(uint8_t *data, size_t size) {
  const uint16_t crc = crc16(data, size - 2);
  data[size - 2] = (uint8_t)crc;
  data[size - 1] = (uint8_t)(crc >> 8);
}
inline bool valid(const uint8_t *data, size_t size) {
  return size >= 2 && crc16(data, size - 2) ==
      ((uint16_t)data[size - 2] | ((uint16_t)data[size - 1] << 8));
}
inline bool statusValid(const uint8_t *packet) {
  return packet[0] == 0x4C && packet[1] == 0x42 && packet[2] == Version &&
      packet[4] <= MaxResults && valid(packet, PacketBytes);
}
static_assert(FirstChunk + MaxResults * RecordChunks < 0x80, "Chunk commands must not overlap");
}
