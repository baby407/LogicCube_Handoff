#include <Arduino.h>
#include <SPI.h>
#include <pgmspace.h>
#include <Preferences.h>
#include <WiFi.h>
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

#define PROJECT_NAME "LogicCube"
#define BOARD_NAME "ESP32-S3"
#define DISPLAY_NAME "ILI9488 SPI TFT"
#define FIRMWARE_VER "v4.1 UI"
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
void beginScan(ScanView &view);
void finishScan(ScanView &view, bool success);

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
    "v4.1 UI / Physical Power",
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

  Serial.println(
    "LogicCube v4.1 UI"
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


  serialLog("MODULE", "PLANNED: GPIO configuration disabled");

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

