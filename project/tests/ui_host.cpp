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
  String(char c) : std::string(1, c) {}
  String substring(unsigned begin, unsigned end) const {
    if (begin > end) std::swap(begin, end);
    if (begin >= size()) return "";
    return substr(begin, min<size_t>(end, size()) - begin);
  }
  String substring(unsigned begin) const { return substring(begin, size()); }
};
#define PROGMEM
#include "hardware_config.h"
#include "crypto_engine.h"
#include "ui_theme.h"
#include "font5x7.h"
#define FIRMWARE_VER "v5.1.1 GPS Fix Diagnostics"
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
int irRecordCalls=0, irReplayCalls=0, irEraseCalls=0;
int cryptoCalls=0, cryptoClearCalls=0, wifiBlinkCalls=0;
void performWiFiScan() { ++wifiCalls; }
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
bool requestIRRecording() {
  ++irRecordCalls;
  moduleActionStatus = MODULE_ACTION_IR_RECORDING;
  moduleView.flags = IR_MODULE_FLAG_RECORDING;
  ++moduleView.revision;
  needRedraw = true;
  return true;
}
bool requestIRReplay() {
  ++irReplayCalls;
  moduleActionStatus = MODULE_ACTION_IR_REPLAY_SENT;
  moduleView.flags = IR_MODULE_FLAG_STORED | IR_MODULE_FLAG_TX_TESTED;
  ++moduleView.revision;
  needRedraw = true;
  return true;
}
bool eraseIRRecording() {
  ++irEraseCalls;
  moduleActionStatus = MODULE_ACTION_IR_ERASED;
  moduleView.flags = 0;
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
bool executeCryptoLab() {
  LogicCubeCrypto::Result result;
  if (!LogicCubeCrypto::run(cryptoSelection(), cryptoPlain, cryptoKeySlot, result)) return false;
  cryptoResultAlgorithm = cryptoSelection();
  cryptoCipherText = "";
  for (uint8_t i = 0; i < result.cipherLength; ++i)
    cryptoCipherText += hexByte(result.cipher[i]);
  cryptoRecoveredText = result.recovered;
  cryptoResultVerified = result.verified;
  return true;
}
bool requestWiFiModuleBlink() {
  ++wifiBlinkCalls;
  moduleActionStatus = MODULE_ACTION_WIFI_BLINK_SENT;
  needRedraw = true;
  return true;
}
bool saveGpsClassroom() {
  if (!gpsView.fixValid) return false;
  gpsClassroomSaved = true;
  gpsClassroomLatitude = gpsView.latitude;
  gpsClassroomLongitude = gpsView.longitude;
  gpsDistanceFromClassroom = 0.0;
  gpsGeofenceOutside = false;
  gpsGeofenceStateValid = true;
  ++gpsView.revision;
  needRedraw = true;
  return true;
}
void adjustGpsFenceRadius(int deltaMeters) {
  int next = (int)gpsFenceRadiusMeters + deltaMeters;
  if (next < 10) next = 10;
  if (next > 500) next = 500;
  gpsFenceRadiusMeters = (uint16_t)next;
  ++gpsView.revision;
  needRedraw = true;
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
int main() {
  assert(asciiText("abc\n\t") == "abc??");
  assert(asciiText("\xEA\xB0\x80\xEB\x82\x98") == "??");
  assert(logicCubePinsUnique());
  for (uint8_t algorithm = 1; algorithm <= 6; ++algorithm) {
    LogicCubeCrypto::Result result;
    assert(LogicCubeCrypto::run(algorithm, "PAY10000", 1, result));
    assert(result.verified);
    assert(std::string(result.recovered) == "PAY10000");
    assert(result.cipherLength == (algorithm == 6 ? 16 : 8));
  }
  fresh(SCREEN_MAIN_MENU); save("home");
  press('L'); assert(currentScreen==SCREEN_MAIN_MENU);
  press('U'); assert(menuIndex==4); press('D'); assert(menuIndex==0);
  for (int i=0;i<10;++i) {
    const int clears=fullClears; press('D'); assert(fullClears==clears); parity("home move");
  }
  menuIndex=2; fresh(SCREEN_MAIN_MENU);
  press('R'); assert(currentScreen==SCREEN_MENU_INFO && hidCalls==0); save("activity-info");
  press('O'); assert(currentScreen==SCREEN_BADUSB && hidCalls==0); save("usb");
  press('R'); assert(hidCalls==0);
  int clears=fullClears; press('D'); assert(fullClears==clears && hidCalls==0); parity("USB move");
  press('O'); assert(hidCalls==1); parity("USB status");
  press('D'); assert(hidCalls==1 && !badUsbExecuted); parity("USB new choice is not executed");
  press('L'); assert(currentScreen==SCREEN_MAIN_MENU);
  fresh(SCREEN_WIFI_SCAN); save("wifi-idle");
  press('R'); assert(currentScreen==SCREEN_WIFI_SCAN);
  press('O'); assert(wifiCalls==1);
  fixture(wifiScan,true); fresh(SCREEN_WIFI_SCAN); save("wifi");
  for(int i=0;i<12;++i) {
    clears=fullClears; press('D'); assert(fullClears==clears); parity("WiFi move/page/wrap");
  }
  wifiScan.selected=3; fresh(SCREEN_WIFI_SCAN); save("wifi-page2");
  press('R'); assert(currentScreen==SCREEN_WIFI_DETAIL); save("wifi-detail");
  press('D'); assert(wifiScan.selected==4); parity("WiFi detail move");
  press('L'); assert(currentScreen==SCREEN_WIFI_SCAN && wifiScan.selected==4);
  press('L'); assert(currentScreen==SCREEN_MAIN_MENU);
  fixture(bleScan,false); fresh(SCREEN_BLE_SCAN); save("ble");
  for(int i=0;i<12;++i) { clears=fullClears; press('D'); assert(fullClears==clears); parity("BLE move/page/wrap"); }
  bleScan.entries[0].name=String(100,'X');
  press('R'); save("ble-detail-long"); press('D'); parity("BLE detail long to short"); press('O');
  press('O'); assert(bleCalls==1);
  for (auto stage : {SCAN_RUNNING,SCAN_READY,SCAN_FAILED,SCAN_IDLE}) {
    wifiScan.count=0; wifiScan.total=0; wifiScan.selected=0; wifiScan.stage=stage; ++wifiScan.revision;
    if(currentScreen!=SCREEN_WIFI_SCAN) fresh(SCREEN_WIFI_SCAN); else drawCurrentScreen();
    parity("WiFi state transition");
    save(stage==SCAN_RUNNING ? "wifi-busy" : stage==SCAN_READY ? "wifi-empty" : stage==SCAN_FAILED ? "wifi-error" : "wifi-idle");
    if (stage==SCAN_RUNNING) { int calls=wifiCalls; press('O'); press('L'); assert(wifiCalls==calls && currentScreen==SCREEN_WIFI_SCAN); }
    press('R'); assert(currentScreen==SCREEN_WIFI_SCAN);
  }
  fresh(SCREEN_MODULE_SCAN); save("modules-empty");
  press('O'); assert(currentScreen==SCREEN_MODULE_SCAN && irTxCalls==0);
  moduleView.connected=true; moduleView.kind=MODULE_IR; moduleView.address=IR_MODULE_ADDRESS;
  moduleView.version=2; ++moduleView.revision; needRedraw=true;
  drawCurrentScreen(); save("modules-ir"); parity("IR module connected");
  press('O'); assert(irRecordCalls==1 && moduleActionStatus==MODULE_ACTION_IR_RECORDING);
  parity("IR recording status");
  moduleView.flags=IR_MODULE_FLAG_STORED; moduleView.events=68; ++moduleView.revision; needRedraw=true;
  drawCurrentScreen(); parity("IR frame stored");
  press('D'); press('O'); assert(irReplayCalls==1 && (moduleView.flags & IR_MODULE_FLAG_TX_TESTED));
  parity("IR replay status");
  press('D'); press('O'); assert(irEraseCalls==1 && moduleView.events==0);
  parity("IR erase status");
  moduleView.version=1; moduleView.flags=0; moduleActionIndex=0;
  moduleActionStatus=MODULE_ACTION_NONE; ++moduleView.revision; needRedraw=true;
  drawCurrentScreen(); parity("legacy IR module connected");
  press('O'); assert(irTxCalls==1 && moduleActionStatus==MODULE_ACTION_TX_SENT);
  press('D'); press('O'); assert(irClearCalls==1);
  parity("legacy IR actions");
  moduleView.connected=false; moduleView.kind=MODULE_NONE; moduleView.version=0; moduleView.flags=0;
  ++moduleView.revision; needRedraw=true;
  drawCurrentScreen(); parity("IR module disconnected");
  moduleView.connected=true; moduleView.kind=MODULE_CRYPTO; moduleView.address=CRYPTO_MODULE_ADDRESS;
  moduleView.version=2; moduleView.flags=CRYPTO_MODULE_V2_FLAG_SELECTION_VALID;
  moduleView.events=4; moduleView.resultTag[0]=0x02; moduleView.resultTag[1]=0x00;
  moduleView.resultTag[2]=3; ++moduleView.revision; moduleActionIndex=0; moduleActionStatus=MODULE_ACTION_NONE;
  needRedraw=true; drawCurrentScreen(); save("modules-crypto"); parity("Crypto module connected");
  press('O'); assert(currentScreen==SCREEN_CRYPTO_INPUT); save("crypto-input");
  press('R'); press('U'); parity("Crypto input edit"); press('O');
  assert(currentScreen==SCREEN_CRYPTO_KEY); save("crypto-key");
  press('D'); press('O'); assert(currentScreen==SCREEN_CRYPTO_RESULT && cryptoResultVerified);
  save("crypto-result"); parity("Crypto result"); press('R');
  assert(currentScreen==SCREEN_CRYPTO_KEY); press('L'); assert(currentScreen==SCREEN_CRYPTO_INPUT);
  cryptoCursor=0; press('L'); assert(currentScreen==SCREEN_MODULE_SCAN);
  press('D'); press('O'); assert(cryptoClearCalls==1);
  parity("Crypto clear change count"); press('L');
  moduleView.connected=true; moduleView.kind=MODULE_WIFI; moduleView.address=WIFI_MODULE_ADDRESS;
  moduleView.version=1; moduleView.flags=WIFI_MODULE_FLAG_READY; moduleView.events=0;
  ++moduleView.revision; moduleActionIndex=0; moduleActionStatus=MODULE_ACTION_NONE;
  menuIndex=3; fresh(SCREEN_MAIN_MENU); save("home-wifi"); parity("WiFi module home menu");
  fresh(SCREEN_MODULE_SCAN); save("modules-wifi"); parity("WiFi module connected");
  press('O'); assert(wifiBlinkCalls==1 && moduleActionStatus==MODULE_ACTION_WIFI_BLINK_SENT);
  parity("WiFi module blink status");
  press('D'); press('O'); assert(currentScreen==SCREEN_WIFI_SCAN);

  moduleView.connected=true; moduleView.kind=MODULE_GPS; moduleView.address=0;
  moduleView.version=1; ++moduleView.revision; moduleActionIndex=0;
  moduleActionStatus=MODULE_ACTION_NONE;
  gpsView.connected=true; gpsView.nmeaValid=true; gpsView.fixValid=true;
  gpsView.latitude=37.566535; gpsView.longitude=126.977969;
  gpsView.satellites=9; gpsView.utc[0]='1'; gpsView.utc[1]='2';
  gpsView.utc[2]='3'; gpsView.utc[3]='4'; gpsView.utc[4]='5'; gpsView.utc[5]='6';
  gpsView.utc[6]='\0'; ++gpsView.revision;
  fresh(SCREEN_MODULE_SCAN); save("modules-gps"); parity("GPS module connected");
  press('O'); assert(currentScreen==SCREEN_GPS_DASHBOARD); save("gps-dashboard");
  const uint16_t oldRadius=gpsFenceRadiusMeters;
  press('U'); assert(gpsFenceRadiusMeters==oldRadius+10); parity("GPS radius change");
  press('O'); assert(gpsClassroomSaved && gpsGeofenceStateValid && !gpsGeofenceOutside);
  parity("GPS classroom saved");
  gpsDistanceFromClassroom=gpsFenceRadiusMeters+25;
  gpsGeofenceOutside=true; gpsGeofenceStateValid=true; ++gpsView.revision; needRedraw=true;
  screenDrawn=false;
  drawCurrentScreen(); parity("GPS geofence outside alert");
  press('R'); assert(currentScreen==SCREEN_GPS_LESSON); save("gps-lesson");
  press('O'); assert(currentScreen==SCREEN_GPS_DASHBOARD);
  press('L'); assert(currentScreen==SCREEN_MODULE_SCAN);

  fresh(SCREEN_BOARD_INFO); save("board-info"); clears=fullClears; press('O'); assert(fullClears==clears); parity("board refresh");
  for(int i=0;i<menuCount;++i) { menuIndex=i; fresh(SCREEN_MAIN_MENU); fresh(SCREEN_MENU_INFO); }
  std::cout << "PASS: UI bounds, navigation, state transitions, explicit execution, partial/full framebuffer parity\n";
}
