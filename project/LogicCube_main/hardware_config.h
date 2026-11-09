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

// 100k/100k divider from battery B+ to this ADC input.
// Battery B+ -> 100k -> GPIO8 -> 100k -> GND, with 0.1uF GPIO8 -> GND.
#define BATTERY_ADC_PIN 8
#define BATTERY_DIVIDER_NUMERATOR 2
#define BATTERY_DIVIDER_DENOMINATOR 1
// Fine adjustment after comparing the displayed voltage with a multimeter.
#define BATTERY_ADC_CALIBRATION_PERMILLE 1014

// Four-contact pogo module port. IR, Crypto, and Wi-Fi modules use 3.3 V I2C.
#define MODULE_SDA_PIN 1
#define MODULE_SCL_PIN 2
#define MODULE_I2C_HZ 25000
// Right pogo socket: SDA=GPIO42, SCL=GPIO41, each with an external
// 4.7k pull-up to 3.3 V. GPIO43/44 remain available for UART0/USB-TTL.
#define RIGHT_MODULE_SDA_PIN 42
#define RIGHT_MODULE_SCL_PIN 41
#define IR_MODULE_ADDRESS 0x30
#define IR_MODULE_COMMAND_CLEAR 0x01
#define IR_MODULE_COMMAND_TEST_TX 0x02
#define IR_MODULE_COMMAND_RECORD 0x10
#define IR_MODULE_COMMAND_REPLAY 0x11
#define IR_MODULE_COMMAND_ERASE 0x12
#define IR_MODULE_FLAG_ACTIVITY 0x01
#define IR_MODULE_FLAG_TX_TESTED 0x02
#define IR_MODULE_FLAG_RECORDING 0x04
#define IR_MODULE_FLAG_STORED 0x08
#define IR_MODULE_FLAG_ERROR 0x10
#define CRYPTO_MODULE_ADDRESS 0x31
#define CRYPTO_MODULE_COMMAND_CLEAR 0x01
#define CRYPTO_MODULE_COMMAND_RUN_DEMO 0x10
// Protocol v1 flags are retained for backwards-compatible module display.
#define CRYPTO_MODULE_FLAG_SELF_TEST_PASS 0x01
#define CRYPTO_MODULE_FLAG_RESULT_READY 0x02
#define CRYPTO_MODULE_FLAG_SELF_TEST_FAIL 0x04
#define CRYPTO_MODULE_V2_FLAG_SELECTION_VALID 0x01
#define CRYPTO_MODULE_V2_FLAG_SELECTION_CHANGED 0x02
#define WIFI_MODULE_ADDRESS 0x32
#define WIFI_MODULE_COMMAND_BLINK_STATUS 0x01
#define WIFI_MODULE_FLAG_READY 0x01
#define BLE_MODULE_ADDRESS 0x33

constexpr bool logicCubePinsUnique() {
  constexpr int pins[] = {BTN_UP, BTN_DOWN, BTN_LEFT, BTN_RIGHT, BTN_OK,
                          TFT_SCK, TFT_MOSI, TFT_RST, TFT_DC,
                          MODULE_SDA_PIN, MODULE_SCL_PIN,
                          RIGHT_MODULE_SDA_PIN, RIGHT_MODULE_SCL_PIN,
                          BATTERY_ADC_PIN};
  for (unsigned i = 0; i < sizeof(pins) / sizeof(pins[0]); ++i)
    for (unsigned j = i + 1; j < sizeof(pins) / sizeof(pins[0]); ++j)
      if (pins[i] == pins[j]) return false;
  return true;
}
static_assert(logicCubePinsUnique(), "LogicCube GPIO conflict");
