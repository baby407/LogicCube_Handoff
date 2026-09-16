#include <Arduino.h>
#include <esp_system.h>
#include <SPI.h>
#include <pgmspace.h>
#include <Preferences.h>
#include <WiFi.h>
#include <Wire.h>
#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include "USB.h"
#include "USBHIDKeyboard.h"

// =====================================================
// LogicCube Main Module
// ESP32-S3 + ILI9488 3.5" 480x320 TFT
//
// [LCD]
// VCC   -> 5V
// GND   -> GND
// LED   -> 3.3V
// SCK   -> GPIO9
// MOSI  -> GPIO10
// RESET -> GPIO11
// DC    -> GPIO12
// CS    -> GND
//
// [BUTTON]
// UP    -> GPIO4  -> Button -> GND
// DOWN  -> GPIO5  -> Button -> GND
// LEFT  -> GPIO6  -> Button -> GND
// RIGHT -> GPIO7  -> Button -> GND
// OK    -> GPIO15 -> Button -> GND
//
// LEFT = BACK / Previous screen
//
// [POWER]
// Physical power switch
// No GPIO control
// Battery B+ -> 100k -> GPIO8 -> 100k -> GND
// GPIO8 -> 0.1uF -> GND
//
// [SERIAL]
// W = UP
// S = DOWN
// A = LEFT / BACK
// D = RIGHT
// E = OK
// =====================================================


#include "hardware_config.h"
#include "ui_theme.h"
#include "font5x7.h"
#include "crypto_engine.h"

#define PROJECT_NAME "LogicCube"
#define BOARD_NAME "ESP32-S3"
#define DISPLAY_NAME "ILI9488 SPI TFT"
#define FIRMWARE_VER "v4.9.0 IR Learn Replay"
#define C_BG UiTheme::background
#define C_PANEL UiTheme::panel
#define C_PANEL_HI UiTheme::selected
#define C_LINE UiTheme::line
#define C_ACCENT UiTheme::accent
#define C_WHITE UiTheme::text
#define C_MUTED UiTheme::muted
#define C_WARNING UiTheme::warning
#define C_DANGER UiTheme::danger
#define C_SUCCESS UiTheme::accent

USBHIDKeyboard HidKeyboard;
Preferences prefs;
bool badUsbExecuted = false;

// Explicit declarations keep Arduino's automatic prototypes compatible with
// the UI model, whose full definition is included after the drawing primitives.
struct ScanView;
struct ModuleView;
enum ModuleKind : uint8_t;
void beginScan(ScanView &view);
void finishScan(ScanView &view, bool success);
void printDiagnostics();
void scheduleDisplayRecovery(const char *reason);

void spiWrite(uint8_t data) {
  SPI.transfer(data);
}

void spiWriteBuffer(uint8_t *buf, size_t len) {
  SPI.writeBytes(buf, len);
}

void writeCommand(uint8_t cmd) {
  digitalWrite(TFT_DC, LOW);
  spiWrite(cmd);
}

void writeData(uint8_t data) {
  digitalWrite(TFT_DC, HIGH);
  spiWrite(data);
}

void writeData16(uint16_t data) {
  writeData(data >> 8);
  writeData(data & 0xFF);
}

void lcdReset() {
  digitalWrite(TFT_RST, HIGH);
  delay(100);

  digitalWrite(TFT_RST, LOW);
  delay(120);

  digitalWrite(TFT_RST, HIGH);
  delay(150);
}

void ili9488Init() {

  lcdReset();

  writeCommand(0x01);
  delay(150);

  writeCommand(0x11);
  delay(150);

  writeCommand(0xE0);

  writeData(0x00);
  writeData(0x03);
  writeData(0x09);
  writeData(0x08);
  writeData(0x16);
  writeData(0x0A);
  writeData(0x3F);
  writeData(0x78);
  writeData(0x4C);
  writeData(0x09);
  writeData(0x0A);
  writeData(0x08);
  writeData(0x16);
  writeData(0x1A);
  writeData(0x0F);

  writeCommand(0xE1);

  writeData(0x00);
  writeData(0x16);
  writeData(0x19);
  writeData(0x03);
  writeData(0x0F);
  writeData(0x05);
  writeData(0x32);
  writeData(0x45);
  writeData(0x46);
  writeData(0x04);
  writeData(0x0E);
  writeData(0x0D);
  writeData(0x35);
  writeData(0x37);
  writeData(0x0F);

  writeCommand(0xC0);
  writeData(0x17);
  writeData(0x15);

  writeCommand(0xC1);
  writeData(0x41);

  writeCommand(0xC5);
  writeData(0x00);
  writeData(0x12);
  writeData(0x80);

  writeCommand(0x36);
  writeData(0x28);

  writeCommand(0x3A);
  writeData(0x66);

  writeCommand(0xB0);
  writeData(0x00);

  writeCommand(0xB1);
  writeData(0xA0);

  writeCommand(0xB4);
  writeData(0x02);

  writeCommand(0xB6);
  writeData(0x02);
  writeData(0x02);
  writeData(0x3B);

  writeCommand(0xB7);
  writeData(0xC6);

  writeCommand(0xF7);
  writeData(0xA9);
  writeData(0x51);
  writeData(0x2C);
  writeData(0x82);

  writeCommand(0x29);

  delay(100);
}


void setAddressWindow(
  uint16_t x0,
  uint16_t y0,
  uint16_t x1,
  uint16_t y1
) {

  writeCommand(0x2A);

  writeData16(x0);
  writeData16(x1);

  writeCommand(0x2B);

  writeData16(y0);
  writeData16(y1);

  writeCommand(0x2C);
}


void rgb565To888(
  uint16_t color,
  uint8_t &r,
  uint8_t &g,
  uint8_t &b
) {

  r = ((color >> 11) & 0x1F) * 255 / 31;
  g = ((color >> 5) & 0x3F) * 255 / 63;
  b = (color & 0x1F) * 255 / 31;
}


void fillRect(
  int x,
  int y,
  int w,
  int h,
  uint16_t color
) {

  if (x >= TFT_W || y >= TFT_H)
    return;

  if (x < 0) {
    w += x;
    x = 0;
  }

  if (y < 0) {
    h += y;
    y = 0;
  }

  if (w <= 0 || h <= 0)
    return;

  if (x + w > TFT_W)
    w = TFT_W - x;

  if (y + h > TFT_H)
    h = TFT_H - y;


  uint8_t r, g, b;

  rgb565To888(color, r, g, b);


  setAddressWindow(
    x,
    y,
    x + w - 1,
    y + h - 1
  );

  digitalWrite(TFT_DC, HIGH);


  const int CHUNK_PIXELS = 128;

  static uint8_t block[
    CHUNK_PIXELS * 3
  ];


  for (int i = 0; i < CHUNK_PIXELS; i++) {

    block[i * 3 + 0] = r;
    block[i * 3 + 1] = g;
    block[i * 3 + 2] = b;
  }


  uint32_t total =
    (uint32_t)w * h;


  while (total > 0) {

    uint32_t n = total;

    if (n > CHUNK_PIXELS)
      n = CHUNK_PIXELS;

    spiWriteBuffer(
      block,
      n * 3
    );

    total -= n;
  }
}


void fillScreen(uint16_t color) {

  fillRect(
    0,
    0,
    TFT_W,
    TFT_H,
    color
  );
}





void drawFastHLine(
  int x,
  int y,
  int w,
  uint16_t color
) {

  fillRect(
    x,
    y,
    w,
    1,
    color
  );
}


void drawFastVLine(
  int x,
  int y,
  int h,
  uint16_t color
) {

  fillRect(
    x,
    y,
    1,
    h,
    color
  );
}


void drawRect(
  int x,
  int y,
  int w,
  int h,
  uint16_t color
) {

  drawFastHLine(x, y, w, color);
  drawFastHLine(x, y + h - 1, w, color);

  drawFastVLine(x, y, h, color);
  drawFastVLine(x + w - 1, y, h, color);
}


// =====================================================
// 10. Text
// =====================================================

void drawChar(
  int x,
  int y,
  char c,
  uint16_t color,
  uint16_t bg,
  int size
) {

  if (size < 1 || size > 5) return;

  if (c < 32 || c > 127)
    c = '?';

  int charW = 6 * size;
  int charH = 8 * size;

  if (x < 0 || y < 0 || x + charW > TFT_W || y + charH > TFT_H)
    return;


  uint8_t fr, fg, fb;
  uint8_t br, bgc, bb;

  rgb565To888(
    color,
    fr,
    fg,
    fb
  );

  rgb565To888(
    bg,
    br,
    bgc,
    bb
  );


  setAddressWindow(
    x,
    y,
    x + charW - 1,
    y + charH - 1
  );

  digitalWrite(TFT_DC, HIGH);


  static uint8_t lineBuf[
    6 * 5 * 3
  ];


  for (int yy = 0; yy < charH; yy++) {

    int fontY = yy / size;
    int p = 0;


    for (int xx = 0; xx < charW; xx++) {

      int fontX = xx / size;

      bool on = false;


      if (
        fontX < 5 &&
        fontY < 8
      ) {

        uint8_t col =
          pgm_read_byte(
            &font5x7[
              (c - 32) * 5 + fontX
            ]
          );

        on =
          (col >> fontY) & 0x01;
      }


      if (on) {

        lineBuf[p++] = fr;
        lineBuf[p++] = fg;
        lineBuf[p++] = fb;

      } else {

        lineBuf[p++] = br;
        lineBuf[p++] = bgc;
        lineBuf[p++] = bb;
      }
    }


    spiWriteBuffer(
      lineBuf,
      charW * 3
    );
  }
}


void drawText(
  int x,
  int y,
  const String &text,
  uint16_t color,
  uint16_t bg,
  int size
) {

  int cursorX = x;
  int cursorY = y;


  for (
    uint16_t i = 0;
    i < text.length();
    i++
  ) {

    char c = text[i];


    if (c == '\n') {

      cursorX = x;
      cursorY += 10 * size;

      continue;
    }


    drawChar(
      cursorX,
      cursorY,
      c,
      color,
      bg,
      size
    );


    cursorX += 6 * size;
  }
}


void drawCenteredText(
  int y,
  const String &text,
  uint16_t color,
  uint16_t bg,
  int size
) {

  int textWidth =
    text.length() *
    6 *
    size;

  int x =
    (TFT_W - textWidth) / 2;

  if (x < 0)
    x = 0;


  drawText(
    x,
    y,
    text,
    color,
    bg,
    size
  );
}


String fitText(
  String text,
  int maxChars
) {

  if (maxChars <= 3)
    return "";

  if (
    (int)text.length()
    <= maxChars
  )
    return text;


  return
    text.substring(
      0,
      maxChars - 3
    )
    + "...";
}


// =====================================================
// 11. Serial
// =====================================================

void serialLog(
  const String &category,
  const String &message
) {

  Serial.print("[");
  Serial.print(category);
  Serial.print("] ");

  Serial.println(message);
}


// =====================================================
// 12. Button input
// =====================================================

const unsigned long
DEBOUNCE_DELAY = 40;


bool keyUp = false;
bool keyDown = false;
bool keyLeft = false;
bool keyRight = false;
bool keyOk = false;


bool lastRawUp = HIGH;
bool lastRawDown = HIGH;
bool lastRawLeft = HIGH;
bool lastRawRight = HIGH;
bool lastRawOk = HIGH;


bool stableUp = HIGH;
bool stableDown = HIGH;
bool stableLeft = HIGH;
bool stableRight = HIGH;
bool stableOk = HIGH;


unsigned long lastChangeUp = 0;
unsigned long lastChangeDown = 0;
unsigned long lastChangeLeft = 0;
unsigned long lastChangeRight = 0;
unsigned long lastChangeOk = 0;


bool updateButtonState(
  int pin,
  bool &lastRaw,
  bool &stableState,
  unsigned long &lastChangeTime
) {

  bool raw =
    digitalRead(pin);

  bool pressedEvent =
    false;


  if (raw != lastRaw) {

    lastChangeTime =
      millis();

    lastRaw =
      raw;
  }


  if (
    millis() - lastChangeTime
    > DEBOUNCE_DELAY
  ) {

    if (
      raw != stableState
    ) {

      stableState =
        raw;


      if (
        stableState == LOW
      ) {

        pressedEvent =
          true;
      }
    }
  }


  return
    pressedEvent;
}


void readSerialControl() {

  while (
    Serial.available() > 0
  ) {

    char c =
      Serial.read();


    if (
      c == 'w' ||
      c == 'W'
    ) {

      keyUp = true;

      serialLog(
        "INPUT",
        "UP serial"
      );
    }


    if (
      c == 's' ||
      c == 'S'
    ) {

      keyDown = true;

      serialLog(
        "INPUT",
        "DOWN serial"
      );
    }


    if (
      c == 'a' ||
      c == 'A'
    ) {

      keyLeft = true;

      serialLog(
        "INPUT",
        "LEFT/BACK serial"
      );
    }


    if (
      c == 'd' ||
      c == 'D'
    ) {

      keyRight = true;

      serialLog(
        "INPUT",
        "RIGHT serial"
      );
    }


    if (
      c == 'e' ||
      c == 'E'
    ) {

      keyOk = true;

      serialLog(
        "INPUT",
        "OK serial"
      );
    }


    if (c == '?') {
      printDiagnostics();
    }


    if (c == '!') {
      scheduleDisplayRecovery("serial test");
    }
  }
}


void readInputs() {

  keyUp = false;
  keyDown = false;
  keyLeft = false;
  keyRight = false;
  keyOk = false;


  if (
    updateButtonState(
      BTN_UP,
      lastRawUp,
      stableUp,
      lastChangeUp
    )
  ) {

    keyUp = true;

    serialLog(
      "BUTTON",
      "UP"
    );
  }


  if (
    updateButtonState(
      BTN_DOWN,
      lastRawDown,
      stableDown,
      lastChangeDown
    )
  ) {

    keyDown = true;

    serialLog(
      "BUTTON",
      "DOWN"
    );
  }


  if (
    updateButtonState(
      BTN_LEFT,
      lastRawLeft,
      stableLeft,
      lastChangeLeft
    )
  ) {

    keyLeft = true;

    serialLog(
      "BUTTON",
      "LEFT / BACK"
    );
  }


  if (
    updateButtonState(
      BTN_RIGHT,
      lastRawRight,
      stableRight,
      lastChangeRight
    )
  ) {

    keyRight = true;

    serialLog(
      "BUTTON",
      "RIGHT"
    );
  }


  if (
    updateButtonState(
      BTN_OK,
      lastRawOk,
      stableOk,
      lastChangeOk
    )
  ) {

    keyOk = true;

    serialLog(
      "BUTTON",
      "OK"
    );
  }


  readSerialControl();
}


// =====================================================
// 13. Screen state
// =====================================================


#include "ui_screens.h"

constexpr unsigned long BATTERY_READ_INTERVAL_MS = 1000;
unsigned long lastBatteryReadMs = 0;
uint16_t filteredBatteryMillivolts = 0;
uint8_t pendingBatteryPercent = 0;
uint8_t pendingBatteryPercentSamples = 0;
uint8_t invalidBatterySamples = 0;

struct BatteryCurvePoint {
  uint16_t millivolts;
  uint8_t percent;
};

// Resting-voltage approximation for a single-cell Li-ion/LiPo battery.
// The display is deliberately quantized to 5% because voltage alone cannot
// provide fuel-gauge precision while the ESP32 and display load is changing.
constexpr BatteryCurvePoint BATTERY_CURVE[] = {
  {3200, 0}, {3350, 5}, {3450, 10}, {3520, 15}, {3570, 20},
  {3610, 25}, {3650, 30}, {3680, 35}, {3710, 40}, {3750, 45},
  {3790, 50}, {3830, 55}, {3870, 60}, {3910, 65}, {3950, 70},
  {3980, 75}, {4020, 80}, {4080, 85}, {4110, 90}, {4150, 95},
  {4200, 100}
};

uint8_t batteryPercentFromMillivolts(uint16_t mv) {
  if (mv <= BATTERY_CURVE[0].millivolts) return 0;
  constexpr size_t pointCount = sizeof(BATTERY_CURVE) / sizeof(BATTERY_CURVE[0]);
  for (size_t i = 1; i < pointCount; ++i) {
    if (mv > BATTERY_CURVE[i].millivolts) continue;
    const BatteryCurvePoint &low = BATTERY_CURVE[i - 1];
    const BatteryCurvePoint &high = BATTERY_CURVE[i];
    const uint16_t span = high.millivolts - low.millivolts;
    const uint16_t offset = mv - low.millivolts;
    const uint8_t interpolated = low.percent +
      ((uint32_t)offset * (high.percent - low.percent) + span / 2) / span;
    const uint8_t rounded = ((interpolated + 2) / 5) * 5;
    return rounded > 100 ? 100 : rounded;
  }
  return 100;
}

uint16_t readBatteryMillivolts() {
  // The divider node is high impedance, so discard initial conversions after
  // other ADC activity. Arduino-ESP32 then applies the chip's ADC calibration.
  for (uint8_t i = 0; i < 8; ++i) {
    analogReadMilliVolts(BATTERY_ADC_PIN);
    delayMicroseconds(100);
  }

  constexpr uint8_t SAMPLE_COUNT = 31;
  constexpr uint8_t TRIM_COUNT = 5;
  uint16_t samples[SAMPLE_COUNT];
  for (uint8_t i = 0; i < SAMPLE_COUNT; ++i) {
    samples[i] = (uint16_t)analogReadMilliVolts(BATTERY_ADC_PIN);
    delayMicroseconds(150);
  }
  for (uint8_t i = 1; i < SAMPLE_COUNT; ++i) {
    const uint16_t value = samples[i];
    int8_t j = i - 1;
    while (j >= 0 && samples[j] > value) {
      samples[j + 1] = samples[j];
      --j;
    }
    samples[j + 1] = value;
  }

  uint32_t trimmedSum = 0;
  for (uint8_t i = TRIM_COUNT; i < SAMPLE_COUNT - TRIM_COUNT; ++i)
    trimmedSum += samples[i];
  constexpr uint8_t KEPT_SAMPLES = SAMPLE_COUNT - 2 * TRIM_COUNT;
  const uint16_t adcMillivolts = (trimmedSum + KEPT_SAMPLES / 2) / KEPT_SAMPLES;
  return (uint32_t)adcMillivolts * BATTERY_DIVIDER_NUMERATOR *
         BATTERY_ADC_CALIBRATION_PERMILLE /
         (BATTERY_DIVIDER_DENOMINATOR * 1000UL);
}

bool updateBatteryReading(bool force = false) {
  const unsigned long now = millis();
  if (!force && now - lastBatteryReadMs < BATTERY_READ_INTERVAL_MS) return false;
  lastBatteryReadMs = now;

  const uint16_t measured = readBatteryMillivolts();
  const bool valid = measured >= 2500 && measured <= 4500;
  const bool wasValid = batteryReadingValid;

  // Do not blank the indicator for one noisy conversion.
  if (!valid && wasValid && ++invalidBatterySamples < 3) return false;
  if (valid) invalidBatterySamples = 0;

  if (!valid) {
    filteredBatteryMillivolts = 0;
  } else if (!wasValid || filteredBatteryMillivolts == 0) {
    filteredBatteryMillivolts = measured;
  } else {
    filteredBatteryMillivolts =
      ((uint32_t)filteredBatteryMillivolts * 7 + measured + 4) / 8;
  }

  const uint16_t displayedMillivolts = valid ?
    (uint16_t)(((filteredBatteryMillivolts + 5) / 10) * 10) : 0;
  const uint8_t candidatePercent = valid ?
    batteryPercentFromMillivolts(filteredBatteryMillivolts) : 0;
  uint8_t nextPercent = batteryPercent;
  if (!valid) {
    nextPercent = 0;
    pendingBatteryPercentSamples = 0;
  } else if (!wasValid) {
    nextPercent = candidatePercent;
    pendingBatteryPercent = candidatePercent;
    pendingBatteryPercentSamples = 0;
  } else if (candidatePercent == batteryPercent) {
    pendingBatteryPercent = candidatePercent;
    pendingBatteryPercentSamples = 0;
  } else if (candidatePercent != pendingBatteryPercent) {
    pendingBatteryPercent = candidatePercent;
    pendingBatteryPercentSamples = 1;
  } else if (++pendingBatteryPercentSamples >= 3) {
      nextPercent = candidatePercent;
    pendingBatteryPercentSamples = 0;
  }

  const bool changed = batteryReadingValid != valid ||
                       batteryPercent != nextPercent ||
                       batteryMillivolts != displayedMillivolts;
  batteryReadingValid = valid;
  batteryMillivolts = displayedMillivolts;
  batteryPercent = nextPercent;
  if (changed) ++batteryRevision;
  return changed;
}

// =====================================================
// 14. Pogo module bus
// =====================================================

constexpr unsigned long MODULE_POLL_INTERVAL_MS = 500;
// Two consecutive complete probe failures remove a module in 0.5-1.0 s.
// Keeping one confirmation prevents a single transient NACK from flickering
// the Modules entry while still making a physical disconnect feel immediate.
constexpr uint8_t MODULE_MISSES_BEFORE_DISCONNECT = 2;
constexpr uint16_t MODULE_I2C_TIMEOUT_MS = 20;
constexpr unsigned long MODULE_RECOVERY_COOLDOWN_MS = 500;
constexpr unsigned long MODULE_SETTLE_AFTER_RECOVERY_MS = 1200;
constexpr unsigned long DISPLAY_RECOVERY_DELAY_MS = 1500;
constexpr unsigned long DISPLAY_RECOVERY_REARM_MS = 5000;
unsigned long lastModulePollMs = 0;
unsigned long lastModuleRecoveryMs = 0;
unsigned long moduleProbeBlockedUntilMs = 0;
unsigned long displayRecoveryDueMs = 0;
unsigned long displayRecoveryAllowedMs = 0;
bool displayRecoveryArmed = true;
bool displayRecoveryPending = false;
uint8_t moduleMisses = 0;

void configureModuleBus() {
  Wire.begin(MODULE_SDA_PIN, MODULE_SCL_PIN);
  Wire.setClock(MODULE_I2C_HZ);
  Wire.setTimeOut(MODULE_I2C_TIMEOUT_MS);
}

void scheduleDisplayRecovery(const char *reason) {
  if (!screenDrawn) return;

  const unsigned long now = millis();
  unsigned long due = now + DISPLAY_RECOVERY_DELAY_MS;
  if (!displayRecoveryArmed &&
      (int32_t)(due - displayRecoveryAllowedMs) < 0) {
    due = displayRecoveryAllowedMs;
  }

  const bool newlyPending = !displayRecoveryPending;
  displayRecoveryPending = true;
  displayRecoveryDueMs = due;
  if (newlyPending) {
    serialLog("DISPLAY", String("ILI9488 recovery scheduled: ") + reason);
  }
}

void recoverModuleBus(const char *reason) {
  const unsigned long now = millis();
  if (now - lastModuleRecoveryMs < MODULE_RECOVERY_COOLDOWN_MS) return;
  lastModuleRecoveryMs = now;
  moduleProbeBlockedUntilMs = now + MODULE_SETTLE_AFTER_RECOVERY_MS;

  Wire.end();
  pinMode(MODULE_SDA_PIN, INPUT_PULLUP);
  pinMode(MODULE_SCL_PIN, INPUT_PULLUP);
  delayMicroseconds(50);

  // Clock a slave out of an incomplete byte. Only LOW is actively driven;
  // HIGH is provided by the existing 4.7k pull-up as required by I2C.
  for (uint8_t pulse = 0; pulse < 9 && digitalRead(MODULE_SDA_PIN) == LOW; ++pulse) {
    pinMode(MODULE_SCL_PIN, OUTPUT);
    digitalWrite(MODULE_SCL_PIN, LOW);
    delayMicroseconds(20);
    pinMode(MODULE_SCL_PIN, INPUT_PULLUP);
    delayMicroseconds(20);
  }

  // Generate a STOP condition: SDA rises while SCL is released HIGH.
  pinMode(MODULE_SDA_PIN, OUTPUT);
  digitalWrite(MODULE_SDA_PIN, LOW);
  delayMicroseconds(20);
  pinMode(MODULE_SCL_PIN, INPUT_PULLUP);
  delayMicroseconds(20);
  pinMode(MODULE_SDA_PIN, INPUT_PULLUP);
  delayMicroseconds(50);

  configureModuleBus();
  // GPIO1/2 and the ILI9488 SPI bus are independent. Recover only I2C here.
  // Resetting the LCD for a transient module miss caused visible reloads and
  // could freeze the panel while pogo contacts were still moving.
  serialLog("MODULE", String("I2C bus recovered: ") + reason);
}

void serviceDeferredDisplayRecovery() {
  const unsigned long now = millis();
  if (!displayRecoveryPending) {
    if (!displayRecoveryArmed &&
        (int32_t)(now - displayRecoveryAllowedMs) >= 0) {
      displayRecoveryArmed = true;
    }
    return;
  }
  if ((int32_t)(now - displayRecoveryDueMs) < 0) return;

  displayRecoveryPending = false;
  ili9488Init();
  screenDrawn = false;
  needRedraw = true;
  displayRecoveryArmed = false;
  displayRecoveryAllowedMs = millis() + DISPLAY_RECOVERY_REARM_MS;
  serialLog("DISPLAY", "ILI9488 reinitialized after power settle");
}

bool readModulePacket(uint8_t address, uint8_t expectedType, uint8_t packetSize,
                      ModuleView &detected) {
  const uint8_t received = Wire.requestFrom(address, packetSize);
  if (received != packetSize) {
    while (Wire.available()) Wire.read();
    return false;
  }

  const uint8_t magic0 = Wire.read();
  const uint8_t magic1 = Wire.read();
  const uint8_t version = Wire.read();
  const uint8_t flags = Wire.read();
  const uint8_t events = Wire.read();
  if (magic0 != 0x4C || magic1 != expectedType || version == 0) {
    while (Wire.available()) Wire.read();
    return false;
  }

  detected.connected = true;
  detected.kind = expectedType == 0x49 ? MODULE_IR :
                  expectedType == 0x43 ? MODULE_CRYPTO : MODULE_WIFI;
  detected.address = address;
  detected.version = version;
  detected.flags = flags;
  detected.events = events;
  for (uint8_t i = 0; i < 3; ++i)
    detected.resultTag[i] = Wire.available() ? Wire.read() : 0;
  while (Wire.available()) Wire.read();
  return true;
}

bool detectKnownModule(ModuleView &detected) {
  if (readModulePacket(IR_MODULE_ADDRESS, 0x49, 5, detected)) return true;
  if (readModulePacket(CRYPTO_MODULE_ADDRESS, 0x43, 8, detected)) return true;
  return readModulePacket(WIFI_MODULE_ADDRESS, 0x57, 5, detected);
}

void publishModuleState(const ModuleView &next) {
  // Protocol v2 includes the live rotary ADC value in resultTag[0..1]. A few
  // raw counts of normal ADC noise must not advance the UI revision every
  // 500 ms; doing so makes the screen look as if it continuously reloads.
  const bool cryptoAdcOnly = moduleView.connected && next.connected &&
                             moduleView.kind == MODULE_CRYPTO &&
                             next.kind == MODULE_CRYPTO &&
                             moduleView.version >= 2 && next.version >= 2 &&
                             moduleView.address == next.address &&
                             moduleView.version == next.version &&
                             moduleView.flags == next.flags &&
                             moduleView.events == next.events &&
                             moduleView.resultTag[2] == next.resultTag[2] &&
                             (moduleView.resultTag[0] != next.resultTag[0] ||
                              moduleView.resultTag[1] != next.resultTag[1]);
  if (cryptoAdcOnly) {
    moduleView.resultTag[0] = next.resultTag[0];
    moduleView.resultTag[1] = next.resultTag[1];
    return;
  }

  // The verified IR+LCD test redraws only for a connection transition or a
  // real packet change. Ignore default/stale metadata while disconnected.
  const bool changed = moduleView.connected != next.connected ||
                       (moduleView.connected && next.connected &&
                        (moduleView.kind != next.kind ||
                         moduleView.address != next.address ||
                         moduleView.version != next.version ||
                         moduleView.flags != next.flags ||
                         moduleView.events != next.events ||
                         moduleView.resultTag[0] != next.resultTag[0] ||
                         moduleView.resultTag[1] != next.resultTag[1] ||
                         moduleView.resultTag[2] != next.resultTag[2]));
  if (!changed) return;

  const bool identityChanged = moduleView.connected != next.connected ||
                               moduleView.kind != next.kind;
  const unsigned nextRevision = moduleView.revision + 1;
  moduleView = next;
  moduleView.revision = nextRevision;
  needRedraw = true;

  if (identityChanged) {
    const String message = !moduleView.connected ? "Module disconnected" :
                           moduleView.kind == MODULE_IR ? "IR module connected at 0x30" :
                           moduleView.kind == MODULE_CRYPTO ? "Crypto module connected at 0x31" :
                           "WiFi module connected at 0x32";
    serialLog("MODULE", message);
    moduleActionIndex = 0;
    moduleActionStatus = MODULE_ACTION_NONE;
  }
}

void pollModuleBus(bool force = false) {
  const unsigned long now = millis();
  if (!force && now - lastModulePollMs < MODULE_POLL_INTERVAL_MS) return;
  lastModulePollMs = now;
  if (!force && moduleProbeBlockedUntilMs != 0 &&
      (int32_t)(now - moduleProbeBlockedUntilMs) < 0) return;

  ModuleView detected;
  if (detectKnownModule(detected)) {
    moduleMisses = 0;
    publishModuleState(detected);
    return;
  }

  if (digitalRead(MODULE_SDA_PIN) == LOW || digitalRead(MODULE_SCL_PIN) == LOW) {
    recoverModuleBus("line held LOW");
    return;
  }

  if (moduleView.connected) {
    ++moduleMisses;
  }

  if (moduleView.connected && moduleMisses >= MODULE_MISSES_BEFORE_DISCONNECT) {
    moduleMisses = 0;
    ModuleView disconnected;
    publishModuleState(disconnected);
  }
}

bool sendModuleCommand(ModuleKind expectedKind, uint8_t command) {
  if (!moduleView.connected || moduleView.kind != expectedKind) return false;
  Wire.beginTransmission(moduleView.address);
  Wire.write(command);
  const bool sent = Wire.endTransmission() == 0;
  if (!sent) recoverModuleBus("command timeout");
  return sent;
}

const char *resetReasonName(esp_reset_reason_t reason) {
  switch (reason) {
    case ESP_RST_POWERON: return "power-on";
    case ESP_RST_EXT: return "external";
    case ESP_RST_SW: return "software";
    case ESP_RST_PANIC: return "panic";
    case ESP_RST_INT_WDT: return "interrupt-watchdog";
    case ESP_RST_TASK_WDT: return "task-watchdog";
    case ESP_RST_WDT: return "watchdog";
    case ESP_RST_DEEPSLEEP: return "deep-sleep";
    case ESP_RST_BROWNOUT: return "brownout";
    case ESP_RST_SDIO: return "sdio";
    default: return "unknown";
  }
}

void printDiagnostics() {
  const esp_reset_reason_t resetReason = esp_reset_reason();
  const char *moduleName = !moduleView.connected ? "none" :
                           moduleView.kind == MODULE_IR ? "IR" :
                           moduleView.kind == MODULE_CRYPTO ? "crypto" : "WiFi";

  Serial.printf("[DIAG] uptime_ms=%lu reset=%s(%d)\n",
                millis(), resetReasonName(resetReason), (int)resetReason);
  Serial.printf("[DIAG] flash=%lu psram=%lu free_heap=%lu\n",
                (unsigned long)ESP.getFlashChipSize(),
                (unsigned long)ESP.getPsramSize(),
                (unsigned long)ESP.getFreeHeap());
  Serial.printf("[DIAG] battery_valid=%u battery_mv=%u percent=%u\n",
                batteryReadingValid ? 1 : 0, batteryMillivolts, batteryPercent);
  Serial.printf("[DIAG] i2c_sda=%u i2c_scl=%u module=%s address=0x%02X misses=%u\n",
                digitalRead(MODULE_SDA_PIN), digitalRead(MODULE_SCL_PIN),
                moduleName, moduleView.address, moduleMisses);
  Serial.printf("[DIAG] display_pending=%u recovery_armed=%u screen_drawn=%u\n",
                displayRecoveryPending ? 1 : 0, displayRecoveryArmed ? 1 : 0,
                screenDrawn ? 1 : 0);
}

bool requestIRTestTransmission() {
  const bool sent = sendModuleCommand(MODULE_IR, IR_MODULE_COMMAND_TEST_TX);
  moduleActionStatus = sent ? MODULE_ACTION_TX_SENT : MODULE_ACTION_FAILED;
  needRedraw = true;
  serialLog("MODULE", sent ? "IR test command sent" : "IR test command failed");
  return sent;
}

bool clearIRModuleActivity() {
  const bool sent = sendModuleCommand(MODULE_IR, IR_MODULE_COMMAND_CLEAR);
  moduleActionStatus = sent ? MODULE_ACTION_CLEARED : MODULE_ACTION_FAILED;
  needRedraw = true;
  serialLog("MODULE", sent ? "IR activity cleared" : "IR clear command failed");
  return sent;
}

bool requestIRRecording() {
  const bool sent = sendModuleCommand(MODULE_IR, IR_MODULE_COMMAND_RECORD);
  moduleActionStatus = sent ? MODULE_ACTION_IR_RECORDING : MODULE_ACTION_FAILED;
  needRedraw = true;
  serialLog("MODULE", sent ? "IR recording armed; press one remote button" :
                             "IR recording command failed");
  return sent;
}

bool requestIRReplay() {
  const bool sent = sendModuleCommand(MODULE_IR, IR_MODULE_COMMAND_REPLAY);
  moduleActionStatus = sent ? MODULE_ACTION_IR_REPLAY_SENT : MODULE_ACTION_FAILED;
  needRedraw = true;
  serialLog("MODULE", sent ? "IR saved frame replay requested" :
                             "IR replay command failed");
  return sent;
}

bool eraseIRRecording() {
  const bool sent = sendModuleCommand(MODULE_IR, IR_MODULE_COMMAND_ERASE);
  moduleActionStatus = sent ? MODULE_ACTION_IR_ERASED : MODULE_ACTION_FAILED;
  needRedraw = true;
  serialLog("MODULE", sent ? "IR saved frame erase requested" :
                             "IR erase command failed");
  return sent;
}

bool requestCryptoDemo() {
  const bool sent = sendModuleCommand(MODULE_CRYPTO, CRYPTO_MODULE_COMMAND_RUN_DEMO);
  moduleActionStatus = sent ? MODULE_ACTION_CRYPTO_STARTED : MODULE_ACTION_FAILED;
  needRedraw = true;
  serialLog("MODULE", sent ? "Crypto demo command sent" : "Crypto demo command failed");
  return sent;
}

bool clearCryptoModuleState() {
  const bool sent = sendModuleCommand(MODULE_CRYPTO, CRYPTO_MODULE_COMMAND_CLEAR);
  moduleActionStatus = sent ? MODULE_ACTION_CLEARED : MODULE_ACTION_FAILED;
  needRedraw = true;
  serialLog("MODULE", sent ? "Crypto results cleared" : "Crypto clear command failed");
  return sent;
}

bool executeCryptoLab() {
  const uint8_t selection = cryptoSelection();
  LogicCubeCrypto::Result result;
  if (!LogicCubeCrypto::run(selection, cryptoPlain, cryptoKeySlot, result)) {
    cryptoResultAlgorithm = 0;
    cryptoCipherText = "";
    cryptoRecoveredText = "NO ROTARY SELECTION";
    cryptoResultVerified = false;
    serialLog("CRYPTO", "Cannot run: rotary selection is invalid");
    return false;
  }

  cryptoResultAlgorithm = selection;
  cryptoCipherText = "";
  for (uint8_t i = 0; i < result.cipherLength; ++i)
    cryptoCipherText += hexByte(result.cipher[i]);
  cryptoRecoveredText = result.recovered;
  cryptoResultVerified = result.verified;
  serialLog("CRYPTO", String(cryptoAlgorithmName(selection)) +
                      (result.verified ? " round trip verified" : " round trip failed"));
  return true;
}

bool requestWiFiModuleBlink() {
  const bool sent = sendModuleCommand(MODULE_WIFI, WIFI_MODULE_COMMAND_BLINK_STATUS);
  moduleActionStatus = sent ? MODULE_ACTION_WIFI_BLINK_SENT : MODULE_ACTION_FAILED;
  needRedraw = true;
  serialLog("MODULE", sent ? "WiFi module status LED command sent" :
                             "WiFi module status LED command failed");
  return sent;
}

void openWindowsRunDialog() {

  HidKeyboard.releaseAll();

  delay(300);


  HidKeyboard.press(
    KEY_LEFT_GUI
  );

  HidKeyboard.press(
    'r'
  );

  delay(200);

  HidKeyboard.releaseAll();

  delay(800);
}

void executeNotepadPayload() {

  openWindowsRunDialog();


  HidKeyboard.print(
    "notepad"
  );

  HidKeyboard.write(
    KEY_RETURN
  );


  delay(2500);


  HidKeyboard.println(
    "BadUSB test."
  );


  HidKeyboard.println(
    "LogicCube ESP32-S3 HID demo."
  );
}

void executeCmdPingPayload() {

  openWindowsRunDialog();


  HidKeyboard.print(
    "cmd /k ping 8.8.8.8"
  );


  HidKeyboard.write(
    KEY_RETURN
  );


  delay(1000);
}

void executeBadUSB() {

  serialLog(
    "BADUSB",
    String(
      badUsbPayloadNames[
        badUsbPayloadIndex
      ]
    )
  );


  delay(3000);


  if (
    badUsbPayloadIndex
    == BADUSB_NOTEPAD
  ) {

    executeNotepadPayload();

  } else {

    executeCmdPingPayload();
  }


  HidKeyboard.releaseAll();

  badUsbExecuted =
    true;
}

String encryptionText(
  wifi_auth_mode_t type
) {

  if (
    type ==
    WIFI_AUTH_OPEN
  )
    return "OPEN";


  if (
    type ==
    WIFI_AUTH_WPA_PSK
  )
    return "WPA";


  if (
    type ==
    WIFI_AUTH_WPA2_PSK
  )
    return "WPA2";


  if (
    type ==
    WIFI_AUTH_WPA_WPA2_PSK
  )
    return "WPA/WPA2";


  if (
    type ==
    WIFI_AUTH_WPA3_PSK
  )
    return "WPA3";


  return "SEC";
}

// Synchronous scans display their busy state before entering the radio API.
// Only copied result fields are retained after the library result is released.
void reserveScanStorage() {
  for (int i = 0; i < SCAN_MAX; ++i) {
    wifiScan.entries[i].name.reserve(32);
    wifiScan.entries[i].address.reserve(18);
    wifiScan.entries[i].security.reserve(12);
    bleScan.entries[i].name.reserve(64);
    bleScan.entries[i].address.reserve(18);
  }
}

void beginScan(ScanView &view) {
  view.count = 0;
  view.total = 0;
  view.selected = 0;
  view.stage = SCAN_RUNNING;
  ++view.revision;
  drawCurrentScreen();
}

void finishScan(ScanView &view, bool success) {
  view.stage = success ? SCAN_READY : SCAN_FAILED;
  ++view.revision;
  needRedraw = true;
}

void performWiFiScan() {
  beginScan(wifiScan);
  serialLog("WIFI", "Passive scan start");
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(300);
  const int n = WiFi.scanNetworks(false, true, true, 300);
  if (n > 0) {
    wifiScan.total = n;
    wifiScan.count = min(n, SCAN_MAX);
    for (int i = 0; i < wifiScan.count; ++i) {
      ScanEntry &entry = wifiScan.entries[i];
      entry.name = WiFi.SSID(i);
      if (!entry.name.length()) entry.name = "<hidden>";
      entry.rssi = WiFi.RSSI(i);
      entry.channel = WiFi.channel(i);
      entry.security = encryptionText(WiFi.encryptionType(i));
      entry.address = WiFi.BSSIDstr(i);
    }
  }
  WiFi.scanDelete();
  finishScan(wifiScan, n >= 0);
  serialLog("WIFI", n < 0 ? "Scan failed" : String("Found ") + String(n));
}

void performBLEScan() {
  beginScan(bleScan);
  serialLog("BLE", "Scan start");
  static bool initialized = false;
  if (!initialized) {
    BLEDevice::init("LogicCube");
    initialized = true;
  }
  BLEScan *scanner = BLEDevice::getScan();
  if (!scanner) { finishScan(bleScan, false); return; }
  scanner->setActiveScan(true);
  scanner->setInterval(100);
  scanner->setWindow(80);
  BLEScanResults *results = scanner->start(4, false);
  if (!results) { scanner->clearResults(); finishScan(bleScan, false); return; }
  const int n = results->getCount();
  bleScan.total = n;
  bleScan.count = min(n, SCAN_MAX);
  for (int i = 0; i < bleScan.count; ++i) {
    BLEAdvertisedDevice device = results->getDevice(i);
    ScanEntry &entry = bleScan.entries[i];
    entry.name = device.haveName() ? String(device.getName().c_str()).substring(0, 64) : "<no name>";
    if (!entry.name.length()) entry.name = "<no name>";
    entry.address = String(device.getAddress().toString().c_str());
    entry.rssi = device.getRSSI();
  }
  scanner->clearResults();
  finishScan(bleScan, true);
  serialLog("BLE", String("Found ") + String(n));
}

uint32_t boardFreeHeap() { return ESP.getFreeHeap(); }

void drawBootScreen() {

  fillScreen(
    C_BG
  );


  drawTopBar(
    "Boot"
  );


  drawCenteredText(
    85,
    "LogicCube",
    C_ACCENT,
    C_BG,
    5
  );


  drawCenteredText(
    150,
    "Security Education Platform",
    C_WHITE,
    C_BG,
    2
  );


  drawCenteredText(
    205,
    FIRMWARE_VER,
    C_WARNING,
    C_BG,
    1
  );


  drawCenteredText(
    238,
    "SYSTEM READY",
    C_SUCCESS,
    C_BG,
    2
  );


  delay(1000);
}

void setup() {

  Serial.begin(
    115200
  );


  delay(
    1200
  );


  Serial.println();
  Serial.println(
    "============================"
  );

  Serial.print(
    "LogicCube "
  );
  Serial.println(
    FIRMWARE_VER
  );

  Serial.println(
    "============================"
  );


  Serial.println(
    "Button GPIO:"
  );

  Serial.println(
    "UP    = GPIO4"
  );

  Serial.println(
    "DOWN  = GPIO5"
  );

  Serial.println(
    "LEFT  = GPIO6 (BACK)"
  );

  Serial.println(
    "RIGHT = GPIO7"
  );

  Serial.println(
    "OK    = GPIO15"
  );

  Serial.println(
    "POWER = Physical Switch"
  );


  // ---------------------------------
  // Button
  // ---------------------------------

  pinMode(
    BTN_UP,
    INPUT_PULLUP
  );

  pinMode(
    BTN_DOWN,
    INPUT_PULLUP
  );

  pinMode(
    BTN_LEFT,
    INPUT_PULLUP
  );

  pinMode(
    BTN_RIGHT,
    INPUT_PULLUP
  );

  pinMode(
    BTN_OK,
    INPUT_PULLUP
  );

  pinMode(BATTERY_ADC_PIN, INPUT);
  analogReadResolution(12);
  analogSetPinAttenuation(BATTERY_ADC_PIN, ADC_11db);
  updateBatteryReading(true);


  // ---------------------------------
  // Four-pin pogo module bus
  // ---------------------------------

  configureModuleBus();

  serialLog("MODULE", "Auto detection ready: IR=0x30 Crypto=0x31 WiFi=0x32");

  // ---------------------------------
  // LCD
  // ---------------------------------

  pinMode(
    TFT_SCK,
    OUTPUT
  );

  pinMode(
    TFT_MOSI,
    OUTPUT
  );

  pinMode(
    TFT_RST,
    OUTPUT
  );

  pinMode(
    TFT_DC,
    OUTPUT
  );


  digitalWrite(
    TFT_DC,
    HIGH
  );

  digitalWrite(
    TFT_RST,
    HIGH
  );


  SPI.begin(
    TFT_SCK,
    -1,
    TFT_MOSI,
    -1
  );


  SPI.beginTransaction(
    SPISettings(
      SPI_SPEED,
      MSBFIRST,
      SPI_MODE0
    )
  );


  ili9488Init();


  // ---------------------------------
  // USB HID
  // ---------------------------------

  HidKeyboard.begin();

  USB.begin();


  // ---------------------------------
  // Preferences
  // ---------------------------------

  prefs.begin(
    "logiccube",
    false
  );


  // ---------------------------------
  // Start
  // ---------------------------------

  reserveScanStorage();

  pollModuleBus(true);


  drawBootScreen();


  currentScreen =
    SCREEN_MAIN_MENU;


  needRedraw =
    true;


  serialLog(
    "BOOT",
    "System ready"
  );
}

void loop() {

  pollModuleBus();

  serviceDeferredDisplayRecovery();

  if (updateBatteryReading()) needRedraw = true;

  readInputs();


  handleCurrentScreen();


  if (
    needRedraw
  ) {

    drawCurrentScreen();
  }


  delay(
    10
  );
}

