  #pragma once
#include "wifi_module_protocol.h"
#include "ble_module_protocol.h"

// The display primitives and Arduino String are supplied by the sketch.
// This same file is compiled by tests/ui_host.cpp with a framebuffer backend.
// No radio, GPIO or USB operation is performed by any drawing function.

enum ScreenState {
  SCREEN_MAIN_MENU, SCREEN_MODULE_SCAN, SCREEN_BADUSB, SCREEN_WIFI_SCAN,
  SCREEN_BLE_SCAN, SCREEN_BOARD_INFO, SCREEN_MENU_INFO,
  SCREEN_WIFI_DETAIL, SCREEN_BLE_DETAIL,
  SCREEN_CRYPTO_INPUT, SCREEN_CRYPTO_KEY, SCREEN_CRYPTO_RESULT, SCREEN_C5_WIFI_TOOLS, SCREEN_C5_NETWORK
};
enum ScanStage { SCAN_IDLE, SCAN_RUNNING, SCAN_READY, SCAN_FAILED };
enum ModuleKind : uint8_t { MODULE_NONE, MODULE_IR, MODULE_CRYPTO, MODULE_WIFI, MODULE_BLE };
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
constexpr int SCAN_MAX = LogicCubeWiFi::MaxResults;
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
  uint8_t port = 0; // 0=left GPIO1/2, 1=right GPIO42/41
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
ScreenState wifiScanReturnScreen = SCREEN_MAIN_MENU;
ScreenState bleScanReturnScreen = SCREEN_MAIN_MENU;
bool screenDrawn = false;
bool needRedraw = true;
RenderCache renderCache;
ScanView wifiScan;
bool wifiScanFromModule = false;
uint8_t wifiScanBand = LogicCubeWiFi::BothBands;
uint8_t wifiResultsBand = LogicCubeWiFi::BothBands;
uint8_t wifiAPBand = LogicCubeWiFi::Band2G;
uint8_t wifiAPState = LogicCubeWiFi::APOff;
uint8_t wifiAPClients = 0;
uint8_t wifiAPChannel = 0;
bool wifiAPKnown = false;
int wifiToolIndex = 0;
int c5NetworkIndex = 0;
String c5NetworkInfo = "STA offline 0.0.0.0";
String c5NetworkMessage = "Configure using :sta on serial";
bool c5WebRunning = false;
void requestC5Network(uint8_t op, const uint8_t *payload, uint16_t length);
void runC5NetworkMenuAction(int index);
ScanView bleScan;
bool bleScanFromModule = false;
uint8_t bleResultsPort = 0;
ModuleView moduleView;
ModuleView moduleSlots[2];
uint8_t selectedModulePort = 0;
// Demo-only UI routing. Keep the real identity version for I2C capability checks.
bool isLegacyWiFiDemo(const ModuleView &module) {
  return module.connected && module.kind == MODULE_WIFI && module.version < LogicCubeWiFi::ScanVersion;
}
bool hasWiFiToolsMenu(const ModuleView &module) {
  return module.connected && module.kind == MODULE_WIFI &&
      (module.version >= LogicCubeWiFi::APVersion || isLegacyWiFiDemo(module));
}

bool batteryReadingValid = false;
uint16_t batteryMillivolts = 0;
uint8_t batteryPercent = 0;
unsigned batteryRevision = 0;
unsigned batteryDrawnRevision = ~0U;
int moduleActionIndex = 0;
ModuleActionStatus moduleActionStatus = MODULE_ACTION_NONE;
int menuIndex = 0;
// Stable IDs: left/right modules, BLE, USB, board information.
int homeEntries[5] = {2, 3, 4, 0, 1};
int menuCount = 3;
bool homeLayoutDirty = true;

bool refreshHomeEntries() {
  const int previous = homeEntries[menuIndex];
  int entries[5], count = 0;
  for (int port = 0; port < 2; ++port)
    if (moduleSlots[port].connected) entries[count++] = port;
  entries[count++] = 2;
  entries[count++] = 3;
  entries[count++] = 4;
  bool changed = count != menuCount;
  for (int i = 0; i < count; ++i) {
    if (homeEntries[i] != entries[i]) changed = true;
    homeEntries[i] = entries[i];
  }
  menuCount = count;
  if (changed) {
    homeLayoutDirty = true;
    menuIndex = 0;
    for (int i = 0; i < count; ++i)
      if (homeEntries[i] == previous) menuIndex = i;
  }
  return changed;
}

bool homeCardEnabled(int entry) {
  return entry >= 2 && entry <= 4 || entry >= 0 && entry < 2 && moduleSlots[entry].connected;
}

int movedHomeCardIndex() {
  const int entry = homeEntries[menuIndex], row = entry / 3, col = entry % 3;
  int target = entry;
  if (keyLeft != keyRight) {
    const int direction = keyRight ? 1 : -1;
    for (int step = 1; step < 3; ++step) {
      const int candidate = row * 3 + (col + direction * step + 6) % 3;
      if (homeCardEnabled(candidate)) { target = candidate; break; }
    }
  } else if (keyUp != keyDown) {
    const int otherRow = 1 - row;
    // Prefer the same column; skip unavailable slots toward the nearest card.
    for (int distance = 0; distance < 3; ++distance) {
      const int leftCol = col - distance, rightCol = col + distance;
      if (leftCol >= 0 && homeCardEnabled(otherRow * 3 + leftCol)) {
        target = otherRow * 3 + leftCol; break;
      }
      if (rightCol < 3 && homeCardEnabled(otherRow * 3 + rightCol)) {
        target = otherRow * 3 + rightCol; break;
      }
    }
  }
  for (int i = 0; i < menuCount; ++i)
    if (homeEntries[i] == target) return i;
  return menuIndex;
}

String homeEntryTitle(int entry) {
  if (entry < 2) {
    const ModuleKind kind = moduleSlots[entry].kind;
    return kind == MODULE_WIFI ? "WiFi" : kind == MODULE_IR ? "IR" :
        kind == MODULE_CRYPTO ? "Crypto" : kind == MODULE_BLE ? "BLE Module" : "Module";
  }
  return entry == 2 ? "BLE Scan" : entry == 3 ? "USB HID Demo" : "Board Info";
}

String homeEntryDescription(int entry) {
  if (entry < 2) {
    const ModuleView &module = moduleSlots[entry];
    if (module.kind == MODULE_WIFI) return "WiFi scan / results / access point";
    if (module.kind == MODULE_BLE) return "Nearby BLE devices / name / address / RSSI";
    if (module.kind == MODULE_IR) return module.version >= 2 ? "Record / replay IR signals" : "IR receiver / transmitter test";
    if (module.kind == MODULE_CRYPTO) return "Encryption tools / key / verification";
    return "Open connected module tools";
  }
  return entry == 2 ? "Find nearby Bluetooth LE devices" :
      entry == 3 ? "Choose a USB keyboard demonstration" : "Firmware / hardware / memory";
}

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
void openC5WiFiTools();
void openBLEModuleResults(bool startScan);
void toggleC5WiFiAP();
void selectModulePort(uint8_t port);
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
  const int x = currentScreen == SCREEN_MAIN_MENU ? 388 : 184;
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
  if (title != "MAIN MENU")
    textRight(TFT_W - UiTheme::margin, 10, title, C_WHITE, C_BG, UiTheme::titleScale, 288);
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
  if (moduleView.kind == MODULE_BLE) return "BLE Module";
  return "Modules";
}

const char *moduleOnlineBadge() {
  if (moduleView.kind == MODULE_IR) return "IR ONLINE";
  if (moduleView.kind == MODULE_CRYPTO) return "CRYPTO ONLINE";
  if (moduleView.kind == MODULE_WIFI) return "WIFI ONLINE";
  if (moduleView.kind == MODULE_BLE) return "BLE ONLINE";
  return "AUTO DETECT";
}

// Rounded cards use the existing LCD primitives, with no bitmap assets.
void fillHomeRoundedRect(int x, int y, int w, int h, uint16_t color) {
  const int inset[8] = {8, 4, 3, 2, 1, 1, 0, 0};
  fillRect(x, y + 8, w, h - 16, color);
  for (int row = 0; row < 8; ++row) {
    drawFastHLine(x + inset[row], y + row, w - 2 * inset[row], color);
    drawFastHLine(x + inset[row], y + h - 1 - row, w - 2 * inset[row], color);
  }
}

void drawHomeIconLine(int x0, int y0, int x1, int y1, uint16_t color) {
  const int dx = x1 > x0 ? x1 - x0 : x0 - x1;
  const int dy = -(y1 > y0 ? y1 - y0 : y0 - y1);
  const int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
  int error = dx + dy;
  while (true) {
    fillRect(x0, y0, 2, 2, color);
    if (x0 == x1 && y0 == y1) break;
    const int twice = 2 * error;
    if (twice >= dy) { error += dy; x0 += sx; }
    if (twice <= dx) { error += dx; y0 += sy; }
  }
}

void drawHomeIcon(int entry, int x, int y, uint16_t color, uint16_t bg) {
  if (entry < 2 && moduleSlots[entry].connected) {
    if (moduleSlots[entry].kind == MODULE_WIFI) { drawWifiMark(x - 2, y); return; }
    if (moduleSlots[entry].kind == MODULE_BLE) {
      drawHomeIconLine(x + 18, y, x + 18, y + 30, color);
      drawHomeIconLine(x + 18, y, x + 29, y + 8, color);
      drawHomeIconLine(x + 29, y + 8, x + 7, y + 24, color);
      drawHomeIconLine(x + 7, y + 6, x + 29, y + 22, color);
      drawHomeIconLine(x + 29, y + 22, x + 18, y + 30, color);
      return;
    }
    if (moduleSlots[entry].kind == MODULE_IR) {
      drawRect(x + 8, y, 20, 30, color);
      for (int row = 0; row < 2; ++row)
        for (int col = 0; col < 2; ++col) fillRect(x + 13 + col * 7, y + 5 + row * 7, 3, 3, color);
      drawRect(x + 14, y + 21, 8, 5, color);
      return;
    }
    // Lock icon for Crypto / other security modules.
    drawRect(x + 10, y, 16, 16, color);
    fillRect(x + 5, y + 12, 26, 19, color);
    fillRect(x + 16, y + 18, 4, 8, bg);
  } else if (entry == 2) {
    drawHomeIconLine(x + 18, y, x + 18, y + 30, color);
    drawHomeIconLine(x + 18, y, x + 29, y + 8, color);
    drawHomeIconLine(x + 29, y + 8, x + 7, y + 24, color);
    drawHomeIconLine(x + 7, y + 6, x + 29, y + 22, color);
    drawHomeIconLine(x + 29, y + 22, x + 18, y + 30, color);
  } else if (entry == 3) drawKeyboardMark(x, y + 3, color, bg);
  else if (entry == 4) {
    fillHomeRoundedRect(x + 4, y, 28, 30, color);
    fillHomeRoundedRect(x + 6, y + 2, 24, 26, bg);
    fillRect(x + 16, y + 6, 4, 4, color);
    fillRect(x + 16, y + 14, 4, 10, color);
  } else {
    fillRect(x + 16, y + 3, 4, 26, color);
    fillRect(x + 5, y + 14, 26, 4, color);
  }
}

void homeCardText(int x, int y, const String &value, uint16_t color, uint16_t bg, int scale) {
  const String text = fitText(asciiText(value), 128 / (6 * scale));
  drawText(x + (144 - text.length() * 6 * scale) / 2, y, text, color, bg, scale);
}

void drawHomeCard(int entry) {
  const int x = 12 + (entry % 3) * 156, y = 44 + (entry / 3) * 120;
  const bool connected = entry >= 2 || moduleSlots[entry].connected;
  const bool enabled = connected && entry != 5;
  const bool selected = enabled && homeEntries[menuIndex] == entry;
  const uint16_t bg = selected ? C_PANEL_HI : C_PANEL;
  const uint16_t color = !enabled ? C_MUTED : selected ? C_ACCENT : C_WHITE;
  fillRect(x, y, 144, 112, C_BG);
  fillHomeRoundedRect(x, y, 144, 112, selected ? C_ACCENT : C_LINE);
  fillHomeRoundedRect(x + 2, y + 2, 140, 108, bg);
  if (entry == 5) {
    // A dashed edge distinguishes the non-interactive reserved tile.
    for (int offset = 14; offset < 130; offset += 12) {
      fillRect(x + offset, y, 6, 2, C_BG);
      fillRect(x + offset, y + 110, 6, 2, C_BG);
    }
    for (int offset = 14; offset < 98; offset += 12) {
      fillRect(x, y + offset, 2, 6, C_BG);
      fillRect(x + 142, y + offset, 2, 6, C_BG);
    }
  }
  drawHomeIcon(entry, x + 54, y + 10, color, bg);
  const String title = entry == 5 ? "Reserved" : entry == 3 ? "USB HID" :
      entry < 2 && !connected ? (entry == 0 ? "Left Slot" : "Right Slot") : homeEntryTitle(entry);
  homeCardText(x, y + 48, title, color, bg, 2);
  if (entry < 2) {
    homeCardText(x, y + 74, connected ? (entry == 0 ? "LEFT CONNECTED" : "RIGHT CONNECTED") :
        "NOT CONNECTED", connected ? C_ACCENT : C_MUTED, bg, 1);
    const ModuleView &module = moduleSlots[entry];
    const String detail = !connected ? "Connect a module" : module.kind == MODULE_WIFI ?
        (module.version >= LogicCubeWiFi::APVersion ? "2.4 / 5 GHz - AP" : "WiFi scan") :
        module.kind == MODULE_IR ? "Record / Replay" :
        module.kind == MODULE_BLE ? "Scan / RSSI / Address" : "Encryption tools";
    homeCardText(x, y + 94, detail, C_MUTED, bg, 1);
  } else homeCardText(x, y + 84, entry == 2 ? "Nearby devices" : entry == 3 ? "Keyboard demo" :
      entry == 4 ? "System status" : "Future features", C_MUTED, bg, 1);
}

void drawMainMenu(bool full) {
  static String portKeys[2];
  refreshHomeEntries();
  const int selected = homeEntries[menuIndex];
  if (full) {
    beginScreen("MAIN MENU");
    const int y = TFT_H - UiTheme::footerHeight;
    drawFastHLine(0, y, TFT_W, C_LINE);
    drawText(16, y + 12, "D-PAD Move", C_MUTED, C_BG, 1);
    textRight(TFT_W - 16, y + 12, "OK Open", C_ACCENT, C_BG, 1, 180);
  }
  for (int entry = 0; entry < 6; ++entry) {
    bool changed = false;
    if (entry < 2) {
      const ModuleView &module = moduleSlots[entry];
      const String key = String(module.connected) + ":" + String(module.kind) + ":" + String(module.version);
      changed = key != portKeys[entry];
      portKeys[entry] = key;
    }
    const bool selectionChanged = selected != renderCache.selected &&
        (entry == selected || entry == renderCache.selected);
    if (full || changed || selectionChanged) drawHomeCard(entry);
  }
  homeLayoutDirty = false;
  renderCache.selected = selected;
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
  const unsigned dataRevision = moduleView.revision;
  const bool changed = full || renderCache.revision != dataRevision ||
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
    drawText(24, 154, "LEFT GPIO1/2   RIGHT GPIO42/41", C_ACCENT, C_BG, 1);
    drawRect(24, 194, 432, 58, C_LINE);
    drawText(40, 211, "The menu updates automatically.", C_MUTED, C_BG, 1);
    drawText(40, 231, "Supported: IR / Crypto / WiFi / BLE", C_MUTED, C_BG, 1);
    drawBottomBar("LEFT Back", "Auto detecting", "");
  } else {
    drawBadge(24, 48, "CONNECTED", C_ACCENT, C_BG);
    textRight(446, 54, selectedModulePort == 0 ? "LEFT PORT" : "RIGHT PORT",
              C_ACCENT, C_BG, 1, 110);
    drawText(24, 76, moduleView.kind == MODULE_IR ? "IR Transceiver" :
             moduleView.kind == MODULE_CRYPTO ?
               (moduleView.version >= 2 ? "Crypto Selector" : "XTEA Demo Engine") :
             moduleView.kind == MODULE_BLE ? "ESP32-C3 BLE Scanner" : "WiFi Feature Module",
             C_WHITE, C_BG, 2);
    drawText(24, 100,
             String(moduleView.kind == MODULE_IR ? "I2C 0x30   Protocol v" :
                    moduleView.kind == MODULE_CRYPTO ? "I2C 0x31   Protocol v" :
                    moduleView.kind == MODULE_BLE ? "I2C 0x33   Protocol v" : "I2C 0x32   Protocol v") +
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
    } else if (moduleView.kind == MODULE_BLE) {
      drawText(38, 128, (moduleView.flags & LogicCubeBLE::Busy) ? "SCANNING" :
        (moduleView.flags & LogicCubeBLE::Failed) ? "SCAN FAILED" : "BLE READY",
        (moduleView.flags & LogicCubeBLE::Failed) ? C_DANGER : C_ACCENT, C_BG, 2);
      drawText(38, 150, String("Saved devices: ") + String(moduleView.events), C_MUTED, C_BG, 1);
    } else if (moduleView.kind == MODULE_WIFI) {
      const bool ready = moduleView.flags & WIFI_MODULE_FLAG_READY;
      drawText(38, 134, (moduleView.flags & 0x02) ? "SCANNING" : ready ? "WIFI READY" : "NOT READY",
               ready ? C_ACCENT : C_WARNING, C_BG, 2);
      textRight(442, 134, String("SCAN SAVED ") + String(moduleView.events),
                C_WHITE, C_BG, 1, 130);
    }

    if (moduleView.kind == MODULE_WIFI && moduleView.version >= 3) {
      drawModuleActionRow(0, 168, "Start WiFi Scan", 32);
      drawModuleActionRow(1, 204, "View WiFi Results", 32);
      drawModuleActionRow(2, 240, "WiFi Band / Create AP", 32);
    } else if (moduleView.kind == MODULE_IR && moduleView.version >= 2) {
      drawModuleActionRow(0, 168, "Record Remote", 32);
      drawModuleActionRow(1, 204, "Replay Saved", 32);
      drawModuleActionRow(2, 240, "Erase Saved", 32);
    } else {
      drawModuleActionRow(0, 176,
                          moduleView.kind == MODULE_IR ? "Send IR Test" :
                          moduleView.kind == MODULE_CRYPTO ?
                            (moduleView.version >= 2 ? "Open Crypto Lab" : "Run Cipher Demo") :
                            moduleView.kind == MODULE_BLE ? "Start BLE Scan" : "Start WiFi Scan");
      drawModuleActionRow(1, 224,
                          moduleView.kind == MODULE_IR ? "Clear Activity" :
                          moduleView.kind == MODULE_CRYPTO ?
                            (moduleView.version >= 2 ? "Clear Change Count" : "Clear Results") :
                            moduleView.kind == MODULE_BLE ? "View BLE Results" : "View WiFi Results");
    }

    const char *message = moduleActionStatus == MODULE_ACTION_TX_SENT ? "IR test command sent." :
                          moduleActionStatus == MODULE_ACTION_CRYPTO_STARTED ? "Cipher demo command sent." :
                          moduleActionStatus == MODULE_ACTION_WIFI_BLINK_SENT ? "Status LED command sent." :
                          moduleActionStatus == MODULE_ACTION_CLEARED ? "Module results cleared." :
                          moduleActionStatus == MODULE_ACTION_FAILED ? "Command failed; check pogo pins." : "Ready.";
    if (!(moduleView.kind == MODULE_IR && moduleView.version >= 2) &&
        !(moduleView.kind == MODULE_WIFI && moduleView.version >= 3))
      drawText(24, 270, message,
               moduleActionStatus == MODULE_ACTION_FAILED ? C_DANGER : C_MUTED, C_BG, 1);
    drawBottomBar("LEFT Back", "UP/DOWN Select",
                  moduleView.kind == MODULE_WIFI ? "OK / RIGHT Run" :
                  moduleSlots[1 - selectedModulePort].connected ? "R Swap / OK Run" : "OK Run");
  }
  renderCache.revision = dataRevision;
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
    uiText(x + 110, y + 38, entry.security, entry.security == "OPEN" ? C_WARNING : C_MUTED, bg, 1, 108);
    drawText(x + 226, y + 38, entry.channel > 14 ? "5 GHz" : "2.4 GHz", C_ACCENT, bg, 1);
  } else {
    uiText(x + 16, y + 38, entry.address, C_MUTED, bg, 2, 280);
  }
  drawSignalBars(x + w - 60, y + UiTheme::listRowHeight - 10, entry.rssi, bg);
}

void drawScanScreen(ScanView &view, bool wifi, bool full) {
  if (full) beginScreen(wifi ? (wifiScanFromModule ? "C5 WiFi Scan" : "S3 WiFi Scan") :
                       bleScanFromModule ? "C3 BLE Scan" : "S3 BLE Scan");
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
    if (wifi)
      drawText(UiTheme::margin, 60, String("Band: ") +
               (wifiScanFromModule ? LogicCubeWiFi::bandText(wifiResultsBand) : "2.4 GHz"), C_MUTED, C_BG, 1);
    else drawText(UiTheme::margin, 60, bleScanFromModule ?
      (bleResultsPort == 0 ? "Source: LEFT BLE module" : "Source: RIGHT BLE module") :
      "Source: main ESP32-S3", C_MUTED, C_BG, 1);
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
          (wifi ? (wifiScanFromModule ? "C5 scan. Please wait." :
                   "S3 2.4 GHz scan. Please wait.") :
                   bleScanFromModule ? "C3 scan / transfer. Please wait." : "BLE advertising scan: 4 seconds.") :
          view.stage == SCAN_FAILED ? "Press OK to retry." :
          view.stage == SCAN_READY ? "Press OK to scan again." : "Results will appear here.", C_MUTED, C_BG, 1);
    }
  } else if (renderCache.selected != view.selected) {
    if (renderCache.selected >= page * 3 && renderCache.selected < min(page * 3 + 3, view.count))
      drawScanRow(view, renderCache.selected, wifi);
    if (view.count > 0) drawScanRow(view, view.selected, wifi);
  }
  if (newData) {
    if (view.stage == SCAN_RUNNING) drawBottomBar(!wifi && bleScanFromModule ? "LEFT Back" : "", "Scanning... please wait", "");
    else drawBottomBar("LEFT Back", view.count > 0 ? "RIGHT Detail" : "", "OK Scan");
  }
  renderCache.page = page;
  renderCache.selected = view.selected;
  renderCache.revision = view.revision;
  renderCache.stage = view.stage;
}

void drawWiFiToolRow(int index, int y, const String &label, const String &value) {
  const bool selected = wifiToolIndex == index;
  const uint16_t bg = selected ? C_PANEL_HI : C_PANEL;
  fillRect(16, y, 212, 30, bg);
  drawRect(16, y, 212, 30, selected ? C_ACCENT : C_LINE);
  if (selected) fillRect(16, y, 4, 30, C_ACCENT);
  uiText(28, y + 4, label, C_MUTED, bg, 1, 188);
  uiText(28, y + 14, value, selected ? C_ACCENT : C_WHITE, bg, 2, 188);
}

void drawC5WiFiTools(bool full) {
  static String previousLabels[6], previousValues[6], previousPanel;
  const int rowY[6] = {64, 98, 132, 184, 218, 252};
  const String labels[6] = {"Band / OK to change", "Stops an active AP",
      String("Saved networks: ") + String(wifiScan.count), "Band / OK to change", "OK / RIGHT to run", "Requires C5 protocol v6"};
  const String values[6] = {LogicCubeWiFi::bandText(wifiScanBand), "Start Scan", "View Results",
      LogicCubeWiFi::bandText(wifiAPBand),
      wifiAPKnown && wifiAPState == LogicCubeWiFi::APRunning ? "Stop AP" : "Create AP", "Network Tools"};
  if (full) {
    beginScreen("WiFi Module");
    drawText(16, 48, "SCAN NETWORKS", C_ACCENT, C_BG, 1);
    drawText(16, 168, "CREATE ACCESS POINT", C_ACCENT, C_BG, 1);
    drawBottomBar("LEFT Back", "UP/DOWN Select", "OK / RIGHT");
  }
  for (int i = 0; i < 6; ++i) {
    const bool selectionChanged = renderCache.selected != wifiToolIndex &&
        (i == renderCache.selected || i == wifiToolIndex);
    if (full || selectionChanged || labels[i] != previousLabels[i] || values[i] != previousValues[i])
      drawWiFiToolRow(i, rowY[i], labels[i], values[i]);
    previousLabels[i] = labels[i];
    previousValues[i] = values[i];
  }
  renderCache.selected = wifiToolIndex;
  const bool ready = moduleSlots[selectedModulePort].connected &&
      moduleSlots[selectedModulePort].kind == MODULE_WIFI && hasWiFiToolsMenu(moduleSlots[selectedModulePort]);
  const char *status = isLegacyWiFiDemo(moduleSlots[selectedModulePort]) && wifiAPState == LogicCubeWiFi::APFailed && wifiAPBand == LogicCubeWiFi::Band5G ? "5 GHz REQUIRES C5" : !ready ? "CONNECT C5 v3" : !wifiAPKnown ? "CHECKING AP..." :
      wifiAPState == LogicCubeWiFi::APStarting ? "AP changing..." :
      wifiAPState == LogicCubeWiFi::APRunning ? "AP RUNNING" :
      wifiAPState == LogicCubeWiFi::APFailed ? "AP FAILED" : "AP OFF";
  const String panelKey = String(isLegacyWiFiDemo(moduleSlots[selectedModulePort])) + ":" + String(ready) + ":" + String(wifiAPKnown) + ":" + String(wifiAPState) +
      ":" + String(wifiAPBand) + ":" + String(wifiAPChannel) + ":" + String(wifiAPClients) +
      ":" + String(wifiScan.stage == SCAN_RUNNING);
  if (!full && panelKey == previousPanel) return;
  previousPanel = panelKey;
  fillRect(244, 48, 220, 226, C_PANEL);
  drawRect(244, 48, 220, 226, C_LINE);
  drawText(256, 62, wifiScan.stage == SCAN_RUNNING ? "SCAN IN PROGRESS" : status,
           !ready || wifiAPState == LogicCubeWiFi::APFailed ? C_WARNING : C_ACCENT, C_PANEL, 1);
  const uint8_t band = wifiAPState == LogicCubeWiFi::APRunning ?
      (wifiAPChannel > 14 ? LogicCubeWiFi::Band5G : LogicCubeWiFi::Band2G) : wifiAPBand;
  drawText(256, 94, "NETWORK NAME", C_MUTED, C_PANEL, 1);
  uiText(256, 112, moduleSlots[selectedModulePort].version >= LogicCubeWiFi::NetworkVersion ? "See AP configuration" : LogicCubeWiFi::apSSID(band), C_WHITE, C_PANEL, 1, 196);
  drawText(256, 140, "PASSWORD", C_MUTED, C_PANEL, 1);
  uiText(256, 158, moduleSlots[selectedModulePort].version >= LogicCubeWiFi::NetworkVersion ? "Configured in C5" : LogicCubeWiFi::APPassword, C_WHITE, C_PANEL, 2, 196);
  drawText(256, 192, isLegacyWiFiDemo(moduleSlots[selectedModulePort]) ? "DEMO / S3 2.4 GHz ONLY" : "LOCAL AP / NO INTERNET", C_MUTED, C_PANEL, 1);
  drawText(256, 210, "192.168.4.1", C_WHITE, C_PANEL, 2);
  drawText(256, 250, wifiAPKnown && wifiAPState == LogicCubeWiFi::APRunning ?
      String("CH ") + String(wifiAPChannel) + "   Clients: " + String(wifiAPClients) :
      String("Connect after AP starts"), C_MUTED, C_PANEL, 1);
}

void drawC5Network(bool full) {
  const char *actions[15] = {"Connect saved WiFi", "Disconnect WiFi", "Start web server", "Stop web server",
    "Open TCP", "Send TCP HELLO", "Read TCP data", "Close TCP", "Open UDP :1024", "Send UDP HELLO",
    "Read UDP data", "Close UDP", "HTTP GET endpoint", "Read web message", "Stop all networking"};
  if (full) { beginScreen("C5 Network"); drawBottomBar("LEFT Back", "UP/DOWN", "OK Run"); }
  const int page = c5NetworkIndex / 4;
  const bool pageChanged = full || renderCache.page != page;
  const String status = c5NetworkInfo + (c5WebRunning ? " WEB" : "");
  static String oldStatus, oldMessage;
  if (full || status != oldStatus || c5NetworkMessage != oldMessage) {
    fillRect(16, 44, 448, 34, C_BG);
    uiText(20, 46, status, C_ACCENT, C_BG, 1, 440);
    uiText(20, 64, c5NetworkMessage, C_MUTED, C_BG, 1, 440);
    oldStatus = status; oldMessage = c5NetworkMessage;
  }
  if (pageChanged) fillRect(16, 82, 448, 192, C_BG);
  for (int row = 0; row < 4; ++row) {
    const int index = page * 4 + row;
    if (index >= 15) continue;
    if (!pageChanged && renderCache.selected == c5NetworkIndex) continue;
    if (!pageChanged && index != c5NetworkIndex && index != renderCache.selected) continue;
    const bool selected = index == c5NetworkIndex;
    const uint16_t bg = selected ? C_PANEL_HI : C_PANEL;
    const int y = 82 + row * 46;
    fillRect(16, y, 448, 42, bg); drawRect(16, y, 448, 42, selected ? C_ACCENT : C_LINE);
    uiText(28, y + 13, actions[index], selected ? C_ACCENT : C_WHITE, bg, 2, 424);
  }
  renderCache.page = page; renderCache.selected = c5NetworkIndex;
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
  refreshHomeEntries();
  beginScreen("About this activity");
  drawBottomBar("LEFT Back", "RIGHT Open", "OK Open");
  uiText(24, 58, homeEntryTitle(homeEntries[menuIndex]), C_WHITE, C_BG, 2, 432);
  uiText(24, 110, homeEntryDescription(homeEntries[menuIndex]), C_MUTED, C_BG, 1, 432);
}

void drawBoardInfo(bool full) {
  if (full) {
    beginScreen("Board Info");
    drawBottomBar("LEFT Back", "", "OK Refresh");
    drawText(24, 54, "LogicCube Hardware", C_WHITE, C_BG, 2);
    drawRect(24, 86, 432, 182, C_LINE);
    const char* labels[] = {"Board", "Firmware", "Display", "Buttons", "Module bus", "Power", "Free heap"};
    const char* values[] = {"ESP32-S3 N16R8", FIRMWARE_VER, "ILI9488 480x320", "4/5/6/7/15", "I2C/UART GPIO1/2", ""};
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
    case SCREEN_C5_WIFI_TOOLS: drawC5WiFiTools(full); break;
    case SCREEN_C5_NETWORK: drawC5Network(full); break;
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
  if (screen == SCREEN_MODULE_SCAN && moduleView.connected && moduleView.kind == MODULE_WIFI &&
      (moduleView.version >= LogicCubeWiFi::APVersion || isLegacyWiFiDemo(moduleView))) {
    openC5WiFiTools();
    return;
  }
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
  if (keyLeft) { goToScreen(wifi ? wifiScanReturnScreen : bleScanReturnScreen); return; }
  if (view.stage == SCAN_RUNNING) return;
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
      if (refreshHomeEntries()) needRedraw = true;
      const int next = movedHomeCardIndex();
      if (next != menuIndex) { menuIndex = next; needRedraw = true; }
      if (keyOk) {
        const int entry = homeEntries[menuIndex];
        if (entry < 2) {
          selectModulePort(entry);
          goToScreen(SCREEN_MODULE_SCAN);
        } else {
          if (entry == 2) bleScanReturnScreen = SCREEN_MAIN_MENU;
          goToScreen(entry == 2 ? SCREEN_BLE_SCAN : entry == 3 ? SCREEN_BADUSB : SCREEN_BOARD_INFO);
        }
      }
      break;
    }
    case SCREEN_MENU_INFO:
      if (keyLeft) goToScreen(SCREEN_MAIN_MENU);
      else if (keyOk || keyRight) {
        refreshHomeEntries();
        const int entry = homeEntries[menuIndex];
        if (entry < 2) {
          selectModulePort(entry);
          goToScreen(SCREEN_MODULE_SCAN);
        } else {
          if (entry == 2) bleScanReturnScreen = SCREEN_MAIN_MENU;
          goToScreen(entry == 2 ? SCREEN_BLE_SCAN : entry == 3 ? SCREEN_BADUSB : SCREEN_BOARD_INFO);
        }
      }
      break;
    case SCREEN_MODULE_SCAN:
      if (moduleView.connected && moduleView.kind == MODULE_WIFI &&
          (moduleView.version >= LogicCubeWiFi::APVersion || isLegacyWiFiDemo(moduleView))) {
        if (keyLeft) goToScreen(SCREEN_MAIN_MENU);
        else openC5WiFiTools();
        break;
      }
      if (keyLeft) {
        moduleActionStatus = MODULE_ACTION_NONE;
        goToScreen(SCREEN_MAIN_MENU);
      } else if (keyRight && moduleView.kind != MODULE_WIFI && moduleSlots[1 - selectedModulePort].connected) {
        selectModulePort(1 - selectedModulePort);
      } else if (moduleView.connected) {
        const int actionCount = (moduleView.kind == MODULE_IR && moduleView.version >= 2) ||
                                (moduleView.kind == MODULE_WIFI && moduleView.version >= 3) ? 3 : 2;
        const int next = movedIndex(moduleActionIndex, actionCount);
        if (next != moduleActionIndex) {
          moduleActionIndex = next;
          moduleActionStatus = MODULE_ACTION_NONE;
          needRedraw = true;
        }
        if (keyOk || (keyRight && moduleView.kind == MODULE_WIFI)) {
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
            if (moduleActionIndex == 2) openC5WiFiTools();
            else {
              wifiScanReturnScreen = SCREEN_MODULE_SCAN;
              goToScreen(SCREEN_WIFI_SCAN);
              if (moduleActionIndex == 0) performWiFiScan();
            }
          } else if (moduleView.kind == MODULE_BLE) {
            openBLEModuleResults(moduleActionIndex == 0);
          }
        }
      }
      break;
    case SCREEN_BOARD_INFO:
      if (keyLeft) goToScreen(SCREEN_MAIN_MENU);
      else if (keyOk) needRedraw = true;
      break;
    case SCREEN_WIFI_SCAN: handleScan(wifiScan, true); break;
    case SCREEN_C5_WIFI_TOOLS: {
      if (keyLeft) { goToScreen(SCREEN_MAIN_MENU); break; }
      const int next = movedIndex(wifiToolIndex, 6);
      if (next != wifiToolIndex) { wifiToolIndex = next; needRedraw = true; }
      if (!keyOk && !keyRight) break;
      if (wifiToolIndex == 5) {
        if (moduleSlots[selectedModulePort].version >= LogicCubeWiFi::NetworkVersion || isLegacyWiFiDemo(moduleSlots[selectedModulePort])) goToScreen(SCREEN_C5_NETWORK);
        break;
      }
      if (wifiToolIndex == 2) {
        wifiScanReturnScreen = SCREEN_C5_WIFI_TOOLS;
        goToScreen(SCREEN_WIFI_SCAN);
        break;
      }
      if (wifiScan.stage == SCAN_RUNNING || wifiAPState == LogicCubeWiFi::APStarting) break;
      if (!moduleSlots[selectedModulePort].connected ||
          moduleSlots[selectedModulePort].kind != MODULE_WIFI ||
          !hasWiFiToolsMenu(moduleSlots[selectedModulePort])) break;
      if (wifiToolIndex == 0 || wifiToolIndex == 3) {
        if (wifiToolIndex == 0) {
          wifiScanBand = (wifiScanBand + 1) % 3;
        } else wifiAPBand = wifiAPBand == LogicCubeWiFi::Band2G ? LogicCubeWiFi::Band5G : LogicCubeWiFi::Band2G;
        needRedraw = true;
      } else if (wifiToolIndex == 4) toggleC5WiFiAP();
      else if (wifiToolIndex == 1) {
        wifiScanReturnScreen = SCREEN_C5_WIFI_TOOLS;
        goToScreen(SCREEN_WIFI_SCAN);
        performWiFiScan();
      }
      break;
    }
    case SCREEN_C5_NETWORK: {
      if (keyLeft) { goToScreen(SCREEN_C5_WIFI_TOOLS); break; }
      const int next = movedIndex(c5NetworkIndex, 15);
      if (next != c5NetworkIndex) { c5NetworkIndex = next; needRedraw = true; }
      if (keyOk) runC5NetworkMenuAction(c5NetworkIndex);
      break;
    }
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
