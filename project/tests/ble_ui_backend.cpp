// Dedicated BLE framebuffer backend; legacy GPS test adapters remain separate.
// Host framebuffer tests compile the firmware screen renderer and navigation.
// No ESP32 radio, GPIO or HID code runs in this program.
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
using std::min;
class String : public std::string {
public:
  using std::string::string;
  String() = default;
  String(const std::string &s) : std::string(s) {}
  String(int n) : std::string(std::to_string(n)) {}
  String(unsigned n) : std::string(std::to_string(n)) {}
  String(unsigned long n) : std::string(std::to_string(n)) {}
  String substring(unsigned begin, unsigned end) const {
    if (begin > end) std::swap(begin, end);
    if (begin >= size()) return "";
    return substr(begin, min<size_t>(end, size()) - begin);
  }
  String substring(unsigned begin) const { return substring(begin, size()); }
};
#define PROGMEM
#include "hardware_config.h"
#include "ui_theme.h"
#include "font5x7.h"
#define FIRMWARE_VER "v4.3 Crypto"
#define C_BG UiTheme::background
#define C_PANEL UiTheme::panel
#define C_PANEL_HI UiTheme::selected
#define C_LINE UiTheme::line
#define C_ACCENT UiTheme::accent
#define C_WHITE UiTheme::text
#define C_MUTED UiTheme::muted
#define C_WARNING UiTheme::warning
#define C_DANGER UiTheme::danger

std::vector<uint16_t> pixels(TFT_W * TFT_H);
int fullClears = 0;
unsigned long writtenPixels = 0;
void fillRect(int x, int y, int w, int h, uint16_t color) {
  assert(x >= 0 && y >= 0 && w > 0 && h > 0 && x + w <= TFT_W && y + h <= TFT_H);
  if (x == 0 && y == 0 && w == TFT_W && h == TFT_H) ++fullClears;
  writtenPixels += w * h;
  for (int row = y; row < y + h; ++row)
    std::fill(pixels.begin() + row*TFT_W + x, pixels.begin() + row*TFT_W + x + w, color);
}
void fillScreen(uint16_t c) { fillRect(0, 0, TFT_W, TFT_H, c); }
void drawFastHLine(int x, int y, int w, uint16_t c) { fillRect(x,y,w,1,c); }
void drawFastVLine(int x, int y, int h, uint16_t c) { fillRect(x,y,1,h,c); }
void drawRect(int x, int y, int w, int h, uint16_t c) {
  drawFastHLine(x,y,w,c); drawFastHLine(x,y+h-1,w,c);
  drawFastVLine(x,y,h,c); drawFastVLine(x+w-1,y,h,c);
}
void drawChar(int x, int y, char c, uint16_t color, uint16_t bg, int scale) {
  assert(scale >= 1 && scale <= 5);
  assert(x >= 0 && y >= 0 && x + 6*scale <= TFT_W && y + 8*scale <= TFT_H);
  if (static_cast<unsigned char>(c) < 32 || static_cast<unsigned char>(c) > 127) c = '?';
  for (int yy = 0; yy < 8; ++yy) for (int xx = 0; xx < 6; ++xx) {
    bool on = xx < 5 && ((font5x7[(c-32)*5+xx] >> yy) & 1);
    fillRect(x+xx*scale,y+yy*scale,scale,scale,on ? color : bg);
  }
}
// These two functions are extracted verbatim from the current sketch by the runner.
#include "text_primitives.h"
bool badUsbExecuted = false;
bool keyUp=false, keyDown=false, keyLeft=false, keyRight=false, keyOk=false;
#include "ui_screens.h"
int wifiCalls=0, bleCalls=0, hidCalls=0, irTxCalls=0, irClearCalls=0;
int cryptoCalls=0, cryptoClearCalls=0;
void performWiFiScan() { ++wifiCalls; }
void openC5WiFiTools() { goToScreen(SCREEN_C5_WIFI_TOOLS); }
void toggleC5WiFiAP() {} // Firmware/I2C operation is outside this UI-only backend.
void performBLEScan() { ++bleCalls; }
void executeBadUSB() { ++hidCalls; badUsbExecuted=true; }
uint32_t boardFreeHeap() { return 192 * 1024; }
bool requestIRTestTransmission() {
  ++irTxCalls;
  moduleActionStatus = MODULE_ACTION_TX_SENT;
  moduleView.flags |= IR_MODULE_FLAG_TX_TESTED;
  ++moduleView.revision;
  needRedraw = true;
  return true;
}
bool clearIRModuleActivity() {
  ++irClearCalls;
  moduleActionStatus = MODULE_ACTION_CLEARED;
  moduleView.flags &= ~IR_MODULE_FLAG_ACTIVITY;
  moduleView.events = 0;
  ++moduleView.revision;
  needRedraw = true;
  return true;
}
bool requestCryptoDemo() {
  ++cryptoCalls;
  moduleActionStatus = MODULE_ACTION_CRYPTO_STARTED;
  moduleView.flags = CRYPTO_MODULE_FLAG_SELF_TEST_PASS | CRYPTO_MODULE_FLAG_RESULT_READY;
  moduleView.events++;
  moduleView.resultTag[0]=0x12; moduleView.resultTag[1]=0x34; moduleView.resultTag[2]=0x56;
  ++moduleView.revision;
  needRedraw = true;
  return true;
}
bool clearCryptoModuleState() {
  ++cryptoClearCalls;
  moduleActionStatus = MODULE_ACTION_CLEARED;
  moduleView.flags = 0; moduleView.events = 0;
  moduleView.resultTag[0]=moduleView.resultTag[1]=moduleView.resultTag[2]=0;
  ++moduleView.revision;
  needRedraw = true;
  return true;
}

void press(char key) {
  keyUp=key=='U'; keyDown=key=='D'; keyLeft=key=='L'; keyRight=key=='R'; keyOk=key=='O';
  handleCurrentScreen();
  keyUp=keyDown=keyLeft=keyRight=keyOk=false;
  if (needRedraw) drawCurrentScreen();
}
void fresh(ScreenState screen) {
  currentScreen=screen; screenDrawn=false; drawCurrentScreen();
}
void parity(const char* label) {
  const auto partial=pixels;
  screenDrawn=false; drawCurrentScreen();
  if (pixels != partial) { std::cerr << "Partial/full mismatch: " << label << '\n'; std::abort(); }
}
void save(const char *name) {
  std::ofstream f(std::string(name)+".ppm", std::ios::binary);
  f << "P6\n480 320\n255\n";
  for (auto c : pixels) {
    unsigned char rgb[] = {static_cast<unsigned char>(((c>>11)&31)*255/31),
      static_cast<unsigned char>(((c>>5)&63)*255/63), static_cast<unsigned char>((c&31)*255/31)};
    f.write(reinterpret_cast<char*>(rgb), 3);
  }
}
void fixture(ScanView &v, bool wifi) {
  v.count=6; v.total=8; v.selected=0; v.stage=SCAN_READY; ++v.revision;
  const char *names[] = {"Lab_Network", "Classroom_AP", "Guest_WiFi", "Long_Network_Name_1234567890123456", "<hidden>", "Test_6"};
  for (int i=0;i<6;++i) {
    v.entries[i].name = wifi ? names[i] : i==0 ? "Demo Sensor" : i==1 ? "Classroom Tag" : i==2 ? "<no name>" : names[i];
    v.entries[i].address="02:11:22:33:44:55";
    v.entries[i].rssi=-52-i*9; v.entries[i].channel=i+1;
    v.entries[i].security=i==2 ? "OPEN" : "WPA2";
  }
}
