#pragma once

// The display primitives and Arduino String are supplied by the sketch.
// This same file is compiled by tests/ui_host.cpp with a framebuffer backend.
// No radio, GPIO or USB operation is performed by any drawing function.

enum ScreenState {
  SCREEN_MAIN_MENU, SCREEN_MODULE_SCAN, SCREEN_BADUSB, SCREEN_WIFI_SCAN,
  SCREEN_BLE_SCAN, SCREEN_BOARD_INFO, SCREEN_MENU_INFO,
  SCREEN_WIFI_DETAIL, SCREEN_BLE_DETAIL,
  SCREEN_CRYPTO_INPUT, SCREEN_CRYPTO_KEY, SCREEN_CRYPTO_RESULT
};
enum ScanStage { SCAN_IDLE, SCAN_RUNNING, SCAN_READY, SCAN_FAILED };
enum ModuleKind : uint8_t { MODULE_NONE, MODULE_IR, MODULE_CRYPTO, MODULE_WIFI };
enum ModuleActionStatus {
  MODULE_ACTION_NONE,
  MODULE_ACTION_TX_SENT,
  MODULE_ACTION_IR_RECORDING,
  MODULE_ACTION_IR_REPLAY_SENT,
  MODULE_ACTION_IR_ERASED,
  MODULE_ACTION_CRYPTO_STARTED,
  MODULE_ACTION_WIFI_BLINK_SENT,
  MODULE_ACTION_CLEARED,
  MODULE_ACTION_FAILED
};
constexpr int SCAN_MAX = 6;
struct ScanEntry {
  String name;
  String address;
  String security;
  int rssi = 0;
  int channel = 0;
};
struct ScanView {
  ScanEntry entries[SCAN_MAX];
  int count = 0;
  int total = 0;
  int selected = 0;
  unsigned revision = 0;
  ScanStage stage = SCAN_IDLE;
};
struct ModuleView {
  bool connected = false;
  ModuleKind kind = MODULE_NONE;
  uint8_t address = IR_MODULE_ADDRESS;
  uint8_t version = 0;
  uint8_t flags = 0;
  uint8_t events = 0;
  uint8_t resultTag[3] = {0, 0, 0};
  unsigned revision = 0;
};
struct RenderCache {
  int selected = -1;
  int page = -1;
  int stage = -1;
  int status = -1;
  unsigned revision = 0;
};

ScreenState currentScreen = SCREEN_MAIN_MENU;
ScreenState lastDrawnScreen = SCREEN_MAIN_MENU;
bool screenDrawn = false;
bool needRedraw = true;
RenderCache renderCache;
ScanView wifiScan;
ScanView bleScan;
ModuleView moduleView;
bool batteryReadingValid = false;
uint16_t batteryMillivolts = 0;
uint8_t batteryPercent = 0;
unsigned batteryRevision = 0;
unsigned batteryDrawnRevision = ~0U;
int moduleActionIndex = 0;
ModuleActionStatus moduleActionStatus = MODULE_ACTION_NONE;
int menuIndex = 0;
constexpr int menuCount = 5;
const char* menuTitles[menuCount] = {
  "WiFi Scan", "BLE Scan", "USB HID Demo", "Modules", "Board Info"
};
const char* menuCategories[menuCount] = {
  "DISCOVERY", "DISCOVERY", "USB EDUCATION", "EXPANSION", "SYSTEM"
};
const char* menuDescriptions[menuCount][3] = {
  {"Find nearby networks.", "Compare signal strength.", "Read channel and security."},
  {"Find advertising devices.", "Compare signal strength.", "Read names and addresses."},
  {"See keyboard input in action.", "Choose a harmless demo.", "Use your practice PC only."},
  {"Connect a pogo module.", "Auto detection is active.", "Use installed module tools."},
  {"Review board and firmware.", "Check display and buttons.", "View available memory."}
};
const char* menuBadges[menuCount] = {"2.4 GHz", "Bluetooth LE", "MANUAL", "AUTO DETECT", "ESP32-S3"};
const ScreenState menuScreens[menuCount] = {
  SCREEN_WIFI_SCAN, SCREEN_BLE_SCAN, SCREEN_BADUSB, SCREEN_MODULE_SCAN, SCREEN_BOARD_INFO
};

#define BADUSB_NOTEPAD 0
#define BADUSB_CMDPING 1
int badUsbPayloadIndex = BADUSB_NOTEPAD;
const char* badUsbPayloadNames[] = {"Notepad Test", "CMD Ping Test"};
bool badUsbRunning = false;

void performWiFiScan();
void performBLEScan();
void executeBadUSB();
uint32_t boardFreeHeap();
bool requestIRTestTransmission();
bool clearIRModuleActivity();
bool requestIRRecording();
bool requestIRReplay();
bool eraseIRRecording();
bool requestCryptoDemo();
bool clearCryptoModuleState();
bool requestWiFiModuleBlink();
bool executeCryptoLab();

char cryptoPlain[9] = "PAY10000";
uint8_t cryptoCursor = 0;
uint8_t cryptoKeySlot = 0;
unsigned cryptoEditRevision = 0;
uint8_t cryptoResultAlgorithm = 0;
String cryptoCipherText;
String cryptoRecoveredText;
bool cryptoResultVerified = false;

const char *cryptoAlgorithmName(uint8_t selection) {
  static const char *names[] = {
    "NO SELECTION", "Caesar", "Vigenere", "XOR Compare", "XTEA", "SPECK", "LEA"
  };
  return selection <= 6 ? names[selection] : names[0];
}

const char *cryptoKeyName(uint8_t slot) {
  static const char *names[] = {"WEAK KEY", "KEY A", "KEY B"};
  return names[slot < 3 ? slot : 0];
}

uint8_t cryptoSelection() {
  return moduleView.kind == MODULE_CRYPTO && moduleView.version >= 2 ? moduleView.events : 0;
}

uint16_t cryptoRawAdc() {
  return ((uint16_t)moduleView.resultTag[0] << 8) | moduleView.resultTag[1];
}

String asciiText(const String &value) {
  String result;
  result.reserve(value.length());
  for (unsigned i = 0; i < value.length(); ++i) {
    const uint8_t c = static_cast<uint8_t>(value[i]);
    // One '?' per unsupported UTF-8 sequence; never interpret control characters.
    if (c >= 128) {
      result += '?';
      while (i + 1 < value.length() &&
             (static_cast<uint8_t>(value[i + 1]) & 0xC0) == 0x80) ++i;
    } else {
      result += (c >= 32 && c <= 126) ? static_cast<char>(c) : '?';
    }
  }
  return result;
}

void uiText(int x, int y, const String &value, uint16_t color, uint16_t bg,
            int scale, int width) {
  drawText(x, y, fitText(asciiText(value), width / (6 * scale)), color, bg, scale);
}

void textRight(int edge, int y, const String &value, uint16_t color, uint16_t bg,
               int scale, int width) {
  const String text = fitText(asciiText(value), width / (6 * scale));
  drawText(edge - text.length() * 6 * scale, y, text, color, bg, scale);
}

String batteryTopText() {
  return batteryReadingValid ? String(batteryPercent) + "%" : "--%";
}

String batteryDetailText() {
  if (!batteryReadingValid) return "CHECK GPIO8";
  const uint8_t hundredths = (batteryMillivolts % 1000) / 10;
  const String decimals = hundredths < 10 ? String("0") + String(hundredths) : String(hundredths);
  return String(batteryMillivolts / 1000) + "." + decimals + "V  " +
         String(batteryPercent) + "%";
}

void drawBatteryStatus() {
  const int x = 184;
  fillRect(x, 4, 72, 30, C_BG);
  const uint16_t batteryColor = !batteryReadingValid ? C_MUTED :
                                batteryPercent <= 15 ? C_DANGER :
                                batteryPercent <= 35 ? C_WARNING : C_ACCENT;
  drawRect(x, 10, 22, 12, batteryColor);
  fillRect(x + 22, 13, 3, 6, batteryColor);
  if (batteryReadingValid) {
    const uint8_t filledSegments = (batteryPercent + 24) / 25;
    for (uint8_t segment = 0; segment < 4; ++segment) {
      if (segment < filledSegments)
        fillRect(x + 2 + segment * 5, 12, 4, 8, batteryColor);
    }
  }
  drawText(x + 30, 12, batteryTopText(),
           batteryColor,
           C_BG, 1);
}

void drawTopBar(const String &title) {
  fillRect(0, 0, TFT_W, UiTheme::headerHeight, C_BG);
  drawFastHLine(0, UiTheme::headerHeight - 1, TFT_W, C_LINE);
  uiText(UiTheme::margin, 10, "LogicCube", C_ACCENT, C_BG, UiTheme::titleScale, 150);
  textRight(TFT_W - UiTheme::margin, 10, title, C_WHITE, C_BG,
            title == "MAIN MENU" ? 1 : UiTheme::titleScale, 288);
  drawBatteryStatus();
}

void drawBottomBar(const String &left, const String &center, const String &right) {
  const int y = TFT_H - UiTheme::footerHeight;
  fillRect(0, y, TFT_W, UiTheme::footerHeight, C_BG);
  drawFastHLine(0, y, TFT_W, C_LINE);
  uiText(UiTheme::margin, y + 9, left, C_MUTED, C_BG, 2, 150);
  const String middle = fitText(asciiText(center), left.length() || right.length() ? 14 : 36);
  drawText((TFT_W - middle.length() * 12) / 2, y + 9, middle, C_WHITE, C_BG, 2);
  textRight(TFT_W - UiTheme::margin, y + 9, right, C_ACCENT, C_BG, 2, 132);
}

void beginScreen(const String &title) {
  fillScreen(C_BG);
  drawTopBar(title);
}

void drawBadge(int x, int y, const String &text, uint16_t color, uint16_t bg) {
  const int width = text.length() * 6 + 12;
  drawRect(x, y, width, 18, color);
  drawText(x + 6, y + 5, text, color, bg, 1);
}

void drawKeyboardMark(int x, int y, uint16_t color, uint16_t bg) {
  drawRect(x, y, 36, 24, color);
  for (int row = 0; row < 2; ++row)
    for (int col = 0; col < 5; ++col)
      fillRect(x + 4 + col * 6, y + 4 + row * 6, 3, 3, color);
  fillRect(x + 10, y + 17, 16, 3, color);
  (void)bg;
}

void drawWifiMark(int x, int y) {
  drawFastHLine(x + 8, y, 24, C_ACCENT);
  fillRect(x + 2, y + 3, 6, 3, C_ACCENT);
  fillRect(x + 32, y + 3, 6, 3, C_ACCENT);
  drawFastHLine(x + 12, y + 10, 16, C_ACCENT);
  fillRect(x + 8, y + 13, 4, 3, C_ACCENT);
  fillRect(x + 28, y + 13, 4, 3, C_ACCENT);
  fillRect(x + 17, y + 22, 6, 6, C_ACCENT);
}

void drawSignalBars(int x, int bottom, int rssi, uint16_t bg) {
  const int bars = rssi >= -50 ? 4 : rssi >= -65 ? 3 : rssi >= -75 ? 2 : 1;
  for (int i = 0; i < 4; ++i) {
    const int h = 4 + i * 4;
    fillRect(x + i * 12, bottom - h, 8, h, bg);
    if (i < bars) fillRect(x + i * 12, bottom - h, 8, h, C_ACCENT);
    else drawRect(x + i * 12, bottom - h, 8, h, C_MUTED);
  }
}

String moduleDisplayName() {
  if (moduleView.kind == MODULE_IR) return "IR Module";
  if (moduleView.kind == MODULE_CRYPTO) return "Crypto Module";
  if (moduleView.kind == MODULE_WIFI) return "WiFi Module";
  return "Modules";
}

const char *moduleOnlineBadge() {
  if (moduleView.kind == MODULE_IR) return "IR ONLINE";
  if (moduleView.kind == MODULE_CRYPTO) return "CRYPTO ONLINE";
  if (moduleView.kind == MODULE_WIFI) return "WIFI ONLINE";
  return "AUTO DETECT";
}

void drawHomeRow(int index) {
  const int x = UiTheme::margin;
  const int y = UiTheme::homeTop + index * (UiTheme::homeRowHeight + UiTheme::homeRowGap);
  const bool selected = index == menuIndex;
  const uint16_t bg = selected ? C_PANEL_HI : C_PANEL;
  fillRect(x, y, UiTheme::homeListWidth, UiTheme::homeRowHeight, bg);
  drawRect(x, y, UiTheme::homeListWidth, UiTheme::homeRowHeight, selected ? C_ACCENT : C_LINE);
  if (selected) {
    fillRect(x, y, 4, UiTheme::homeRowHeight, C_ACCENT);
    drawText(x + 8, y + 12, ">", C_ACCENT, bg, UiTheme::nameScale);
  }
  const String title = index == 3 && moduleView.connected ? moduleDisplayName() : menuTitles[index];
  uiText(x + 30, y + 12, title, selected ? C_ACCENT : C_WHITE,
         bg, UiTheme::nameScale,
         index == 3 && moduleView.connected ? UiTheme::homeListWidth - 36 :
         index == 3 ? 104 : UiTheme::homeListWidth - 36);
  if (index == 3 && !moduleView.connected) {
    const String badge = "AUTO";
    const int badgeWidth = badge.length() * 6 + 12;
    drawBadge(x + UiTheme::homeListWidth - badgeWidth - 6, y + 11, badge,
              C_MUTED, bg);
  }
}

void drawHomeDescription() {
  const int x = UiTheme::margin + UiTheme::homeListWidth + UiTheme::homeColumnGap;
  const int w = TFT_W - UiTheme::margin - x;
  const int y = UiTheme::homeTop;
  const int h = 5 * UiTheme::homeRowHeight + 4 * UiTheme::homeRowGap;
  fillRect(x, y, w, h, C_BG);
  drawFastVLine(x - 5, y, h, C_LINE);
  uiText(x + 10, y + 10, menuCategories[menuIndex], C_ACCENT, C_BG, 1, w - 20);
  const String title = menuIndex == 3 && moduleView.connected ? moduleDisplayName() : menuTitles[menuIndex];
  uiText(x + 10, y + 36, title, C_WHITE, C_BG, UiTheme::titleScale, w - 20);
  if (menuIndex == 3 && moduleView.connected) {
    if (moduleView.kind == MODULE_IR) {
      uiText(x + 10, y + 80, "IR module connected.", C_ACCENT, C_BG, 1, w - 20);
      uiText(x + 10, y + 100, moduleView.version >= 2 ?
             "Learn one remote frame." : "Receive IR activity.", C_MUTED, C_BG, 1, w - 20);
      uiText(x + 10, y + 120, moduleView.version >= 2 ?
             "Save and replay from EEPROM." : "Send a 38 kHz test.", C_MUTED, C_BG, 1, w - 20);
    } else if (moduleView.kind == MODULE_CRYPTO) {
      uiText(x + 10, y + 80, "Crypto module connected.", C_ACCENT, C_BG, 1, w - 20);
      uiText(x + 10, y + 100, moduleView.version >= 2 ?
             String("Selected: ") + cryptoAlgorithmName(cryptoSelection()) :
             "Legacy XTEA self test.", C_MUTED, C_BG, 1, w - 20);
      uiText(x + 10, y + 120, moduleView.version >= 2 ?
             "Edit text, choose key, compare." : "Update selector firmware to v2.",
             C_MUTED, C_BG, 1, w - 20);
    } else {
      uiText(x + 10, y + 80, "WiFi module connected.", C_ACCENT, C_BG, 1, w - 20);
      uiText(x + 10, y + 100, "Use the ESP32-S3 radio.", C_MUTED, C_BG, 1, w - 20);
      uiText(x + 10, y + 120, "Open WiFi discovery tools.", C_MUTED, C_BG, 1, w - 20);
    }
  } else {
    for (int line = 0; line < 3; ++line)
      uiText(x + 10, y + 80 + line * 20, menuDescriptions[menuIndex][line], C_MUTED, C_BG, 1, w - 20);
  }
  if (menuIndex == 0) drawWifiMark(x + w - 52, y + 148);
  if (menuIndex == 2) drawKeyboardMark(x + w - 48, y + 146, C_ACCENT, C_BG);
  const String badge = menuIndex == 3 && moduleView.connected ?
                       String(moduleOnlineBadge()) : menuBadges[menuIndex];
  drawBadge(x + 10, y + h - 24, badge,
            menuIndex == 3 && !moduleView.connected ? C_MUTED : C_ACCENT, C_BG);
  textRight(x + w - 4, y + h - 17, "OK OPEN", C_WHITE, C_BG, 1, 48);
}

void drawMainMenu(bool full) {
  if (full) {
    beginScreen("MAIN MENU");
    drawBottomBar("UP/DOWN Move", "RIGHT Info", "OK Open");
  }
  const bool moduleChanged = renderCache.revision != moduleView.revision;
  if (full || renderCache.selected != menuIndex || moduleChanged) {
    for (int i = 0; i < menuCount; ++i)
      if (full || i == menuIndex || i == renderCache.selected || (moduleChanged && i == 3)) drawHomeRow(i);
    drawHomeDescription();
  }
  renderCache.selected = menuIndex;
  renderCache.revision = moduleView.revision;
}

void drawModuleActionRow(int index, int y, const String &label, int height = 40) {
  const bool selected = index == moduleActionIndex;
  const uint16_t bg = selected ? C_PANEL_HI : C_PANEL;
  fillRect(24, y, 432, height, bg);
  drawRect(24, y, 432, height, selected ? C_ACCENT : C_LINE);
  if (selected) {
    fillRect(24, y, 4, height, C_ACCENT);
    drawText(34, y + (height - 16) / 2, ">", C_ACCENT, bg, 2);
  }
  uiText(58, y + (height - 16) / 2, label, selected ? C_ACCENT : C_WHITE, bg, 2, 330);
}

String moduleScreenTitle() {
  return moduleDisplayName();
}

String hexByte(uint8_t value) {
  const char digits[] = "0123456789ABCDEF";
  String result;
  result += digits[(value >> 4) & 0x0F];
  result += digits[value & 0x0F];
  return result;
}

void drawModuleScan(bool full) {
  const bool changed = full || renderCache.revision != moduleView.revision ||
                       renderCache.selected != moduleActionIndex ||
                       renderCache.status != moduleActionStatus;
  if (!changed) return;
  if (full) beginScreen(moduleScreenTitle());
  else drawTopBar(moduleScreenTitle());
  fillRect(0, UiTheme::headerHeight, TFT_W,
           TFT_H - UiTheme::headerHeight - UiTheme::footerHeight, C_BG);

  if (!moduleView.connected) {
    drawBadge(24, 54, "WAITING", C_MUTED, C_BG);
    drawText(24, 94, "No module connected.", C_WHITE, C_BG, 2);
    drawText(24, 132, "Attach a module to the 4-pin pogo port.", C_MUTED, C_BG, 1);
    drawText(24, 154, "3.3V / GND / SDA / SCL", C_ACCENT, C_BG, 1);
    drawRect(24, 194, 432, 58, C_LINE);
    drawText(40, 211, "The menu updates automatically.", C_MUTED, C_BG, 1);
    drawText(40, 231, "Supported: IR / Crypto / WiFi", C_MUTED, C_BG, 1);
    drawBottomBar("LEFT Back", "Auto detecting", "");
  } else {
    drawBadge(24, 48, "CONNECTED", C_ACCENT, C_BG);
    drawText(24, 76, moduleView.kind == MODULE_IR ? "IR Transceiver" :
             moduleView.kind == MODULE_CRYPTO ?
               (moduleView.version >= 2 ? "Crypto Selector" : "XTEA Demo Engine") :
               "WiFi Feature Module",
             C_WHITE, C_BG, 2);
    drawText(24, 100,
             String(moduleView.kind == MODULE_IR ? "I2C 0x30   Protocol v" :
                    moduleView.kind == MODULE_CRYPTO ? "I2C 0x31   Protocol v" :
                                                       "I2C 0x32   Protocol v") +
             String(moduleView.version), C_MUTED, C_BG, 1);

    drawRect(24, 120, 432, 46, C_LINE);
    if (moduleView.kind == MODULE_IR) {
      if (moduleView.version >= 2) {
        const bool recording = moduleView.flags & IR_MODULE_FLAG_RECORDING;
        const bool stored = moduleView.flags & IR_MODULE_FLAG_STORED;
        const bool error = moduleView.flags & IR_MODULE_FLAG_ERROR;
        drawText(38, 128, recording ? "WAIT FOR REMOTE" : error ? "RECORD ERROR" :
                 stored ? "FRAME SAVED" : "NO RECORDING",
                 error ? C_DANGER : recording ? C_WARNING : stored ? C_ACCENT : C_MUTED,
                 C_BG, 1);
        textRight(442, 128, stored ? String(moduleView.events) + " PULSES" : "EEPROM SLOT 1",
                  C_WHITE, C_BG, 1, 150);
        drawText(38, 148, (moduleView.flags & IR_MODULE_FLAG_TX_TESTED) ?
                 "LAST ACTION: REPLAYED" : "READY TO LEARN", C_MUTED, C_BG, 1);
      } else {
        drawText(38, 134, (moduleView.flags & IR_MODULE_FLAG_ACTIVITY) ? "IR SEEN" : "IR IDLE",
                 (moduleView.flags & IR_MODULE_FLAG_ACTIVITY) ? C_ACCENT : C_MUTED, C_BG, 2);
        textRight(442, 134, String("EVENTS ") + String(moduleView.events), C_WHITE, C_BG, 2, 180);
      }
    } else if (moduleView.kind == MODULE_CRYPTO) {
      if (moduleView.version >= 2) {
        const bool valid = moduleView.flags & CRYPTO_MODULE_V2_FLAG_SELECTION_VALID;
        drawText(38, 128, valid ? cryptoAlgorithmName(cryptoSelection()) : "NO SELECTION",
                 valid ? C_ACCENT : C_WARNING, C_BG, 1);
        textRight(442, 128, String("ADC ") + String(cryptoRawAdc()), C_WHITE, C_BG, 1, 100);
        drawText(38, 148, String("ROTARY CHANGES ") + String(moduleView.resultTag[2]),
                 C_MUTED, C_BG, 1);
      } else {
        const bool passed = moduleView.flags & CRYPTO_MODULE_FLAG_SELF_TEST_PASS;
        const bool failed = moduleView.flags & CRYPTO_MODULE_FLAG_SELF_TEST_FAIL;
        drawText(38, 128, failed ? "SELF TEST FAIL" : passed ? "SELF TEST PASS" : "READY",
                 failed ? C_DANGER : passed ? C_ACCENT : C_MUTED, C_BG, 1);
        textRight(442, 128, String("OPS ") + String(moduleView.events), C_WHITE, C_BG, 1, 100);
        const String tag = String("TAG ") + hexByte(moduleView.resultTag[0]) + " " +
                           hexByte(moduleView.resultTag[1]) + " " + hexByte(moduleView.resultTag[2]);
        drawText(38, 148, (moduleView.flags & CRYPTO_MODULE_FLAG_RESULT_READY) ? tag : "TAG -- -- --",
                 C_MUTED, C_BG, 1);
      }
    } else {
      const bool ready = moduleView.flags & WIFI_MODULE_FLAG_READY;
      drawText(38, 134, ready ? "WIFI READY" : "NOT READY",
               ready ? C_ACCENT : C_WARNING, C_BG, 2);
      textRight(442, 134, String("PROFILES ") + String(moduleView.events),
                C_WHITE, C_BG, 1, 130);
    }

    if (moduleView.kind == MODULE_IR && moduleView.version >= 2) {
      drawModuleActionRow(0, 168, "Record Remote", 32);
      drawModuleActionRow(1, 204, "Replay Saved", 32);
      drawModuleActionRow(2, 240, "Erase Saved", 32);
    } else {
      drawModuleActionRow(0, 176,
                          moduleView.kind == MODULE_IR ? "Send IR Test" :
                          moduleView.kind == MODULE_CRYPTO ?
                            (moduleView.version >= 2 ? "Open Crypto Lab" : "Run Cipher Demo") :
                            "Blink Status LED");
      drawModuleActionRow(1, 224,
                          moduleView.kind == MODULE_IR ? "Clear Activity" :
                          moduleView.kind == MODULE_CRYPTO ?
                            (moduleView.version >= 2 ? "Clear Change Count" : "Clear Results") :
                            "Open WiFi Scan");
    }

    const char *message = moduleActionStatus == MODULE_ACTION_TX_SENT ? "IR test command sent." :
                          moduleActionStatus == MODULE_ACTION_CRYPTO_STARTED ? "Cipher demo command sent." :
                          moduleActionStatus == MODULE_ACTION_WIFI_BLINK_SENT ? "Status LED command sent." :
                          moduleActionStatus == MODULE_ACTION_CLEARED ? "Module results cleared." :
                          moduleActionStatus == MODULE_ACTION_FAILED ? "Command failed; check pogo pins." : "Ready.";
    if (!(moduleView.kind == MODULE_IR && moduleView.version >= 2))
      drawText(24, 270, message,
               moduleActionStatus == MODULE_ACTION_FAILED ? C_DANGER : C_MUTED, C_BG, 1);
    drawBottomBar("LEFT Back", "UP/DOWN Select", "OK Run");
  }
  renderCache.revision = moduleView.revision;
  renderCache.selected = moduleActionIndex;
  renderCache.status = moduleActionStatus;
}

void drawBadUSBScreen(bool full) {
  if (full) {
    beginScreen("USB HID Demo");
    drawText(16, 52, "Choose a demo", C_WHITE, C_BG, UiTheme::titleScale);
    fillRect(16, 226, 6, 8, C_WARNING);
    drawText(28, 226, "Use only on your practice PC.", C_WARNING, C_BG, 1);
  }
  if (full || renderCache.selected != badUsbPayloadIndex) {
    for (int i = 0; i < 2; ++i) {
      const int y = UiTheme::usbTop + i * (UiTheme::usbRowHeight + UiTheme::usbRowGap);
      const bool selected = i == badUsbPayloadIndex;
      const uint16_t bg = selected ? C_PANEL_HI : C_PANEL;
      fillRect(16, y, 448, UiTheme::usbRowHeight, bg);
      drawRect(16, y, 448, UiTheme::usbRowHeight, selected ? C_ACCENT : C_LINE);
      if (selected) {
        fillRect(16, y, 4, UiTheme::usbRowHeight, C_ACCENT);
        drawText(24, y + 18, ">", C_ACCENT, bg, UiTheme::nameScale);
      }
      uiText(46, y + 18, badUsbPayloadNames[i], selected ? C_ACCENT : C_WHITE,
             bg, UiTheme::nameScale, 348);
      drawKeyboardMark(412, y + 14, C_WHITE, bg);
    }
  }
  const int status = badUsbRunning ? 2 : badUsbExecuted ? 1 : 0;
  if (full || renderCache.status != status) {
    fillRect(16, 246, 448, 8, C_BG);
    drawText(16, 246, status == 2 ? "Running the selected demo..." :
             status == 1 ? "Demo sequence finished." : "Runs only after pressing OK.",
             status == 0 ? C_MUTED : C_ACCENT, C_BG, 1);
    if (badUsbRunning) drawBottomBar("", "Running... please wait", "");
    else drawBottomBar("LEFT Back", "UP/DOWN Select", "OK Run");
  }
  renderCache.selected = badUsbPayloadIndex;
  renderCache.status = status;
}

void drawScanRow(const ScanView &view, int index, bool wifi) {
  const int row = index % UiTheme::rowsPerPage;
  const int x = UiTheme::margin;
  const int y = UiTheme::listTop + row * (UiTheme::listRowHeight + UiTheme::listRowGap);
  const int w = TFT_W - 2 * x;
  const bool selected = index == view.selected;
  const uint16_t bg = selected ? C_PANEL_HI : C_PANEL;
  const ScanEntry &entry = view.entries[index];
  fillRect(x, y, w, UiTheme::listRowHeight, bg);
  drawRect(x, y, w, UiTheme::listRowHeight, selected ? C_ACCENT : C_LINE);
  if (selected) fillRect(x, y, 4, UiTheme::listRowHeight, C_ACCENT);
  uiText(x + 16, y + 10, entry.name, C_WHITE, bg, UiTheme::nameScale, 288);
  textRight(x + w - 14, y + 12, String(entry.rssi) + " dBm", C_WHITE, bg, 2, 120);
  if (wifi) {
    drawText(x + 16, y + 38, String("CH ") + String(entry.channel), C_MUTED, bg, 2);
    uiText(x + 94, y + 38, entry.security, entry.security == "OPEN" ? C_WARNING : C_MUTED, bg, 2, 170);
  } else {
    uiText(x + 16, y + 38, entry.address, C_MUTED, bg, 2, 280);
  }
  drawSignalBars(x + w - 60, y + UiTheme::listRowHeight - 10, entry.rssi, bg);
}

void drawScanScreen(ScanView &view, bool wifi, bool full) {
  if (full) beginScreen(wifi ? "WiFi Scan" : "BLE Scan");
  const int page = view.selected / UiTheme::rowsPerPage;
  const bool newData = full || renderCache.revision != view.revision || renderCache.stage != view.stage;
  const bool newPage = newData || renderCache.page != page;
  if (newPage) {
    fillRect(UiTheme::margin, 46, TFT_W - 2 * UiTheme::margin, 24, C_BG);
    String summary;
    if (view.stage == SCAN_READY) {
      summary = String(view.total) + (wifi ? " AP found" : " devices found");
      if (view.count > 0) summary += String("   ") + String(page * 3 + 1) + "-" +
          String(min(page * 3 + 3, view.count)) + "/" + String(view.count) + " stored";
    } else summary = view.stage == SCAN_RUNNING ? "Searching nearby..." :
                          view.stage == SCAN_FAILED ? "Scan failed" : "Ready to scan";
    uiText(UiTheme::margin, 48, summary, C_MUTED, C_BG, 1, 360);
    textRight(TFT_W - UiTheme::margin, 48, view.stage == SCAN_READY ? "DONE" :
              view.stage == SCAN_RUNNING ? "SCAN" : view.stage == SCAN_FAILED ? "ERROR" : "IDLE",
              view.stage == SCAN_FAILED ? C_DANGER : C_ACCENT, C_BG, 1, 54);
    if (view.stage == SCAN_READY && view.count > 0)
      drawText(UiTheme::margin, 60, "UP/DOWN Select", C_MUTED, C_BG, 1);
    const int h = 3 * UiTheme::listRowHeight + 2 * UiTheme::listRowGap;
    fillRect(UiTheme::margin, UiTheme::listTop, TFT_W - 2 * UiTheme::margin, h, C_BG);
    if (view.stage == SCAN_READY && view.count > 0) {
      for (int i = page * 3; i < min(page * 3 + 3, view.count); ++i) drawScanRow(view, i, wifi);
    } else {
      const char* message = view.stage == SCAN_RUNNING ? "Scanning..." :
          view.stage == SCAN_FAILED ? "Unable to scan." :
          view.stage == SCAN_READY ? (wifi ? "No networks found." : "No devices found.") : "Press OK to scan.";
      drawText(28, 116, message, view.stage == SCAN_FAILED ? C_DANGER : C_WHITE, C_BG, 2);
      drawText(28, 152, view.stage == SCAN_RUNNING ?
          (wifi ? "Passive 2.4 GHz scan. Please wait." : "BLE advertising scan: 4 seconds.") :
          view.stage == SCAN_FAILED ? "Press OK to retry." :
          view.stage == SCAN_READY ? "Press OK to scan again." : "Results will appear here.", C_MUTED, C_BG, 1);
    }
  } else if (renderCache.selected != view.selected) {
    if (renderCache.selected >= page * 3 && renderCache.selected < min(page * 3 + 3, view.count))
      drawScanRow(view, renderCache.selected, wifi);
    if (view.count > 0) drawScanRow(view, view.selected, wifi);
  }
  if (newData) {
    if (view.stage == SCAN_RUNNING) drawBottomBar("", "Scanning... please wait", "");
    else drawBottomBar("LEFT Back", view.count > 0 ? "RIGHT Detail" : "", "OK Scan");
  }
  renderCache.page = page;
  renderCache.selected = view.selected;
  renderCache.revision = view.revision;
  renderCache.stage = view.stage;
}

void drawDetail(ScanView &view, bool wifi, bool full) {
  if (full) {
    beginScreen(wifi ? "WiFi Detail" : "BLE Detail");
    drawBottomBar("LEFT List", "UP/DOWN Move", "OK List");
  }
  if (!full && renderCache.selected == view.selected && renderCache.revision == view.revision) return;
  fillRect(24, 48, 432, 222, C_BG);
  if (view.count <= 0) {
    drawText(24, 64, "No result selected.", C_WHITE, C_BG, 2);
    return;
  }
  const ScanEntry &entry = view.entries[view.selected];
  const String name = asciiText(entry.name);
  uiText(24, 56, name.substring(0, 34), C_WHITE, C_BG, 2, 432);
  uiText(24, 80, name.substring(34), C_WHITE, C_BG, 2, 432);
  drawText(24, 124, "Signal", C_MUTED, C_BG, 2);
  drawText(144, 124, String(entry.rssi) + " dBm", C_WHITE, C_BG, 3);
  drawText(24, 158, wifi ? "Channel" : "Address", C_MUTED, C_BG, 2);
  uiText(144, 158, wifi ? String(entry.channel) : entry.address, C_WHITE, C_BG, 3, 312);
  if (wifi) {
    drawText(24, 188, "Security", C_MUTED, C_BG, 2);
    uiText(144, 188, entry.security, entry.security == "OPEN" ? C_WARNING : C_ACCENT, C_BG, 3, 312);
    drawText(24, 218, "BSSID", C_MUTED, C_BG, 2);
    uiText(144, 218, entry.address, C_WHITE, C_BG, 3, 312);
  }
  drawText(24, 252, wifi ? "Discovery only; no connection." : "Advertising devices only.", C_MUTED, C_BG, 2);
  renderCache.selected = view.selected;
  renderCache.revision = view.revision;
}

void drawMenuInfo(bool full) {
  if (!full) return;
  beginScreen("About this activity");
  drawBottomBar("LEFT Back", "", "OK Open");
  const String title = menuIndex == 3 && moduleView.connected ? moduleDisplayName() : menuTitles[menuIndex];
  uiText(24, 58, title, C_WHITE, C_BG, 2, 432);
  drawBadge(24, 98, menuIndex == 3 ?
            moduleOnlineBadge() : "IMPLEMENTED",
            menuIndex == 3 && !moduleView.connected ? C_MUTED : C_ACCENT, C_BG);
  if (menuIndex == 3 && moduleView.connected) {
    if (moduleView.kind == MODULE_IR) {
      uiText(24, 142, "IR transceiver detected at I2C 0x30.", C_ACCENT, C_BG, 1, 432);
      uiText(24, 168, "Read activity and event count.", C_MUTED, C_BG, 1, 432);
      uiText(24, 194, "Send a 38 kHz transmitter test.", C_MUTED, C_BG, 1, 432);
    } else if (moduleView.kind == MODULE_CRYPTO) {
      uiText(24, 142, "Crypto module detected at I2C 0x31.", C_ACCENT, C_BG, 1, 432);
      uiText(24, 168, moduleView.version >= 2 ?
             "The rotary selects one of six algorithms." :
             "Legacy firmware runs an XTEA self test.", C_MUTED, C_BG, 1, 432);
      uiText(24, 194, moduleView.version >= 2 ?
             "ESP32 edits text, applies keys and verifies." :
             "Install selector protocol v2 for Crypto Lab.", C_MUTED, C_BG, 1, 432);
    } else {
      uiText(24, 142, "WiFi module detected at I2C 0x32.", C_ACCENT, C_BG, 1, 432);
      uiText(24, 168, "Blink its LED to verify the pogo link.", C_MUTED, C_BG, 1, 432);
      uiText(24, 194, "Use ESP32-S3 for WiFi discovery.", C_MUTED, C_BG, 1, 432);
    }
  } else {
    for (int line = 0; line < 3; ++line)
      uiText(24, 142 + line * 26, menuDescriptions[menuIndex][line], C_MUTED, C_BG, 1, 432);
  }
  uiText(24, 246, menuIndex == 2 ? "OK opens the demo menu; it does not run it." :
         "OK opens the activity screen.", C_MUTED, C_BG, 1, 432);
}

void drawBoardInfo(bool full) {
  if (full) {
    beginScreen("Board Info");
    drawBottomBar("LEFT Back", "", "OK Refresh");
    drawText(24, 54, "LogicCube Hardware", C_WHITE, C_BG, 2);
    drawRect(24, 86, 432, 182, C_LINE);
    const char* labels[] = {"Board", "Firmware", "Display", "Buttons", "Module bus", "Power", "Free heap"};
    const char* values[] = {"ESP32-S3 N16R8", FIRMWARE_VER, "ILI9488 480x320", "4/5/6/7/15", "I2C GPIO1/2", ""};
    for (int i = 0; i < 7; ++i) {
      drawText(40, 102 + i * 23, labels[i], C_MUTED, C_BG, 1);
      if (i < 6) drawText(176, 102 + i * 23, values[i], C_WHITE, C_BG, 1);
    }
  }
  fillRect(300, 194, 136, 8, C_BG);
  textRight(436, 194, moduleView.connected ? moduleOnlineBadge() : "READY",
            moduleView.connected ? C_ACCENT : C_MUTED, C_BG, 1, 120);
  fillRect(176, 217, 260, 8, C_BG);
  drawText(176, 217, batteryDetailText(),
           batteryReadingValid ? C_ACCENT : C_WARNING, C_BG, 1);
  fillRect(176, 240, 260, 8, C_BG);
  drawText(176, 240, String(boardFreeHeap() / 1024) + " KB", C_ACCENT, C_BG, 1);
  renderCache.revision = moduleView.revision;
}

void drawCryptoInput(bool full) {
  if (!full && renderCache.selected == cryptoCursor &&
      renderCache.revision == moduleView.revision &&
      renderCache.status == (int)cryptoEditRevision) return;
  if (full) beginScreen("Crypto Input");
  fillRect(20, 46, 440, 224, C_BG);
  drawBadge(24, 52, cryptoAlgorithmName(cryptoSelection()),
            cryptoSelection() ? C_ACCENT : C_WARNING, C_BG);
  textRight(456, 57, String("ADC ") + String(cryptoRawAdc()), C_MUTED, C_BG, 1, 90);
  drawText(24, 88, "Edit an 8-character practice value", C_WHITE, C_BG, 1);
  for (uint8_t i = 0; i < 8; ++i) {
    const int x = 52 + i * 47;
    const bool selected = i == cryptoCursor;
    fillRect(x, 116, 40, 48, selected ? C_PANEL_HI : C_PANEL);
    drawRect(x, 116, 40, 48, selected ? C_ACCENT : C_LINE);
    drawText(x + 11, 128, String(cryptoPlain[i]),
             selected ? C_ACCENT : C_WHITE, selected ? C_PANEL_HI : C_PANEL, 3);
  }
  drawText(24, 190, "UP/DOWN change   LEFT/RIGHT move", C_MUTED, C_BG, 1);
  drawText(24, 214, "Use practice data only. Default: PAY10000", C_WARNING, C_BG, 1);
  drawBottomBar("LEFT@0 Back", "UP/DOWN Character", "OK Key");
  renderCache.selected = cryptoCursor;
  renderCache.revision = moduleView.revision;
  renderCache.status = (int)cryptoEditRevision;
}

void drawCryptoKey(bool full) {
  if (!full && renderCache.selected == cryptoKeySlot &&
      renderCache.revision == moduleView.revision) return;
  if (full) beginScreen("Crypto Key");
  fillRect(20, 46, 440, 224, C_BG);
  drawText(24, 54, String("PLAIN  ") + cryptoPlain, C_WHITE, C_BG, 2);
  drawText(24, 86, String("ALGO   ") + cryptoAlgorithmName(cryptoSelection()),
           cryptoSelection() ? C_ACCENT : C_WARNING, C_BG, 2);
  drawText(24, 124, "Choose an educational key slot", C_MUTED, C_BG, 1);
  for (uint8_t i = 0; i < 3; ++i) {
    const int y = 148 + i * 34;
    const bool selected = i == cryptoKeySlot;
    fillRect(24, y, 432, 28, selected ? C_PANEL_HI : C_PANEL);
    drawRect(24, y, 432, 28, selected ? C_ACCENT : C_LINE);
    drawText(38, y + 10, String(selected ? "> " : "  ") + cryptoKeyName(i),
             selected ? C_ACCENT : C_WHITE, selected ? C_PANEL_HI : C_PANEL, 1);
  }
  drawBottomBar("LEFT Edit", "UP/DOWN Key", "OK Encrypt");
  renderCache.selected = cryptoKeySlot;
  renderCache.revision = moduleView.revision;
}

void drawCryptoResult(bool full) {
  if (!full && renderCache.revision == moduleView.revision &&
      renderCache.status == (cryptoResultVerified ? 1 : 0)) return;
  if (full) beginScreen("Crypto Result");
  fillRect(20, 46, 440, 224, C_BG);
  drawBadge(24, 50, cryptoAlgorithmName(cryptoResultAlgorithm), C_ACCENT, C_BG);
  textRight(456, 55, cryptoKeyName(cryptoKeySlot), C_MUTED, C_BG, 1, 100);
  drawText(24, 84, "PLAIN", C_MUTED, C_BG, 1);
  drawText(120, 80, cryptoPlain, C_WHITE, C_BG, 2);
  drawText(24, 118, "CIPHER HEX", C_MUTED, C_BG, 1);
  uiText(24, 138, cryptoCipherText, C_ACCENT, C_BG, 2, 432);
  drawText(24, 178, "RECOVERED", C_MUTED, C_BG, 1);
  drawText(120, 174, cryptoRecoveredText, C_WHITE, C_BG, 2);
  drawText(24, 216, cryptoResultVerified ? "ROUND TRIP VERIFIED" : "ROUND TRIP FAILED",
           cryptoResultVerified ? C_ACCENT : C_DANGER, C_BG, 2);
  drawText(24, 248, "Demo only: encryption does not provide authentication.", C_WARNING, C_BG, 1);
  drawBottomBar("LEFT Edit", "RIGHT Key", "OK Run Again");
  renderCache.revision = moduleView.revision;
  renderCache.status = cryptoResultVerified ? 1 : 0;
}

void drawCurrentScreen() {
  const bool full = !screenDrawn || lastDrawnScreen != currentScreen;
  if (full) renderCache = RenderCache();
  switch (currentScreen) {
    case SCREEN_MAIN_MENU: drawMainMenu(full); break;
    case SCREEN_MODULE_SCAN: drawModuleScan(full); break;
    case SCREEN_BADUSB: drawBadUSBScreen(full); break;
    case SCREEN_WIFI_SCAN: drawScanScreen(wifiScan, true, full); break;
    case SCREEN_BLE_SCAN: drawScanScreen(bleScan, false, full); break;
    case SCREEN_BOARD_INFO: drawBoardInfo(full); break;
    case SCREEN_MENU_INFO: drawMenuInfo(full); break;
    case SCREEN_WIFI_DETAIL: drawDetail(wifiScan, true, full); break;
    case SCREEN_BLE_DETAIL: drawDetail(bleScan, false, full); break;
    case SCREEN_CRYPTO_INPUT: drawCryptoInput(full); break;
    case SCREEN_CRYPTO_KEY: drawCryptoKey(full); break;
    case SCREEN_CRYPTO_RESULT: drawCryptoResult(full); break;
  }
  if (full || batteryDrawnRevision != batteryRevision) {
    drawBatteryStatus();
    batteryDrawnRevision = batteryRevision;
  }
  lastDrawnScreen = currentScreen;
  screenDrawn = true;
  needRedraw = false;
}

void goToScreen(ScreenState screen) {
  currentScreen = screen;
  needRedraw = true;
}

int movedIndex(int value, int count) {
  if (count <= 0) return 0;
  if (keyUp && !keyDown) return (value + count - 1) % count;
  if (keyDown && !keyUp) return (value + 1) % count;
  return value;
}

void handleScan(ScanView &view, bool wifi) {
  if (view.stage == SCAN_RUNNING) return;
  if (keyLeft) { goToScreen(SCREEN_MAIN_MENU); return; }
  const int next = movedIndex(view.selected, view.count);
  if (next != view.selected) { view.selected = next; needRedraw = true; }
  if (keyRight && view.count > 0) {
    goToScreen(wifi ? SCREEN_WIFI_DETAIL : SCREEN_BLE_DETAIL);
    return;
  }
  if (keyOk) {
    if (wifi) performWiFiScan();
    else performBLEScan();
  }
}

void handleDetail(ScanView &view, bool wifi) {
  if (keyLeft || keyOk) { goToScreen(wifi ? SCREEN_WIFI_SCAN : SCREEN_BLE_SCAN); return; }
  const int next = movedIndex(view.selected, view.count);
  if (next != view.selected) { view.selected = next; needRedraw = true; }
}

void handleCurrentScreen() {
  switch (currentScreen) {
    case SCREEN_MAIN_MENU: {
      const int next = movedIndex(menuIndex, menuCount);
      if (next != menuIndex) { menuIndex = next; needRedraw = true; }
      if (keyRight) goToScreen(SCREEN_MENU_INFO);
      else if (keyOk) goToScreen(menuScreens[menuIndex]);
      // LEFT intentionally does nothing at the root.
      break;
    }
    case SCREEN_MENU_INFO:
      if (keyLeft) goToScreen(SCREEN_MAIN_MENU);
      else if (keyOk) goToScreen(menuScreens[menuIndex]);
      break;
    case SCREEN_MODULE_SCAN:
      if (keyLeft) {
        moduleActionStatus = MODULE_ACTION_NONE;
        goToScreen(SCREEN_MAIN_MENU);
      } else if (moduleView.connected) {
        const int actionCount = moduleView.kind == MODULE_IR && moduleView.version >= 2 ? 3 : 2;
        const int next = movedIndex(moduleActionIndex, actionCount);
        if (next != moduleActionIndex) {
          moduleActionIndex = next;
          moduleActionStatus = MODULE_ACTION_NONE;
          needRedraw = true;
        }
        if (keyOk) {
          if (moduleView.kind == MODULE_IR) {
            if (moduleView.version >= 2) {
              if (moduleActionIndex == 0) requestIRRecording();
              else if (moduleActionIndex == 1) requestIRReplay();
              else eraseIRRecording();
            } else if (moduleActionIndex == 0) requestIRTestTransmission();
            else clearIRModuleActivity();
          } else if (moduleView.kind == MODULE_CRYPTO) {
            if (moduleActionIndex == 0 && moduleView.version >= 2)
              goToScreen(SCREEN_CRYPTO_INPUT);
            else if (moduleActionIndex == 0) requestCryptoDemo();
            else clearCryptoModuleState();
          } else if (moduleView.kind == MODULE_WIFI) {
            if (moduleActionIndex == 0) requestWiFiModuleBlink();
            else goToScreen(SCREEN_WIFI_SCAN);
          }
        }
      }
      break;
    case SCREEN_BOARD_INFO:
      if (keyLeft) goToScreen(SCREEN_MAIN_MENU);
      else if (keyOk) needRedraw = true;
      break;
    case SCREEN_WIFI_SCAN: handleScan(wifiScan, true); break;
    case SCREEN_BLE_SCAN: handleScan(bleScan, false); break;
    case SCREEN_WIFI_DETAIL: handleDetail(wifiScan, true); break;
    case SCREEN_BLE_DETAIL: handleDetail(bleScan, false); break;
    case SCREEN_CRYPTO_INPUT: {
      if (keyLeft) {
        if (cryptoCursor == 0) goToScreen(SCREEN_MODULE_SCAN);
        else { --cryptoCursor; needRedraw = true; }
      } else if (keyRight && cryptoCursor < 7) {
        ++cryptoCursor;
        needRedraw = true;
      } else if (keyUp || keyDown) {
        const char charset[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
        const uint8_t count = sizeof(charset) - 1;
        uint8_t index = 0;
        while (index < count && charset[index] != cryptoPlain[cryptoCursor]) ++index;
        if (index >= count) index = 0;
        index = keyUp ? (index + 1) % count : (index + count - 1) % count;
        cryptoPlain[cryptoCursor] = charset[index];
        cryptoCipherText = "";
        ++cryptoEditRevision;
        needRedraw = true;
      } else if (keyOk) {
        goToScreen(SCREEN_CRYPTO_KEY);
      }
      break;
    }
    case SCREEN_CRYPTO_KEY:
      if (keyLeft) goToScreen(SCREEN_CRYPTO_INPUT);
      else {
        const int next = movedIndex(cryptoKeySlot, 3);
        if (next != cryptoKeySlot) {
          cryptoKeySlot = (uint8_t)next;
          cryptoCipherText = "";
          needRedraw = true;
        }
        if (keyOk && executeCryptoLab()) goToScreen(SCREEN_CRYPTO_RESULT);
      }
      break;
    case SCREEN_CRYPTO_RESULT:
      if (keyLeft) goToScreen(SCREEN_CRYPTO_INPUT);
      else if (keyRight) goToScreen(SCREEN_CRYPTO_KEY);
      else if (keyOk) { executeCryptoLab(); needRedraw = true; }
      break;
    case SCREEN_BADUSB: {
      if (badUsbRunning) break;
      if (keyLeft) { badUsbExecuted = false; goToScreen(SCREEN_MAIN_MENU); break; }
      const int next = movedIndex(badUsbPayloadIndex, 2);
      if (next != badUsbPayloadIndex) {
        badUsbPayloadIndex = next;
        badUsbExecuted = false;
        needRedraw = true;
      }
      if (keyOk) {
        badUsbRunning = true;
        drawCurrentScreen();
        executeBadUSB();
        badUsbRunning = false;
        needRedraw = true;
      }
      break;
    }
  }
}
