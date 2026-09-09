#pragma once

// Confirmed LogicCube wiring. GPIO numbers are not editable UI settings.
#define TFT_SCK   9
#define TFT_MOSI 10
#define TFT_RST  11
#define TFT_DC   12
#define TFT_W   480
#define TFT_H   320
#define SPI_SPEED 8000000
#define BTN_UP     4
#define BTN_DOWN   5
#define BTN_LEFT   6
#define BTN_RIGHT  7
#define BTN_OK    15

// Module identification wiring/protocol is not confirmed.
// Legacy GPIO13/14/16/17/18 inputs are intentionally not configured or read.
#define ENABLE_MODULE_BUS 0
#if ENABLE_MODULE_BUS
#error "Confirm and implement the module bus before enabling it."
#endif

constexpr bool logicCubePinsUnique() {
  constexpr int pins[] = {BTN_UP, BTN_DOWN, BTN_LEFT, BTN_RIGHT, BTN_OK,
                          TFT_SCK, TFT_MOSI, TFT_RST, TFT_DC};
  for (unsigned i = 0; i < sizeof(pins) / sizeof(pins[0]); ++i)
    for (unsigned j = i + 1; j < sizeof(pins) / sizeof(pins[0]); ++j)
      if (pins[i] == pins[j]) return false;
  return true;
}
static_assert(logicCubePinsUnique(), "LogicCube GPIO conflict");
