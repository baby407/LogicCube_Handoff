#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <pgmspace.h>
#include "font5x7.h"

// LogicCube IR pogo + LCD integration test
// Keeps the configuration from the verified pogo-only test.
constexpr uint8_t MODULE_SDA_PIN = 1;
constexpr uint8_t MODULE_SCL_PIN = 2;
constexpr uint8_t IR_MODULE_ADDRESS = 0x30;
constexpr uint32_t MODULE_I2C_HZ = 25000;

constexpr uint8_t TFT_SCK = 9;
constexpr uint8_t TFT_MOSI = 10;
constexpr uint8_t TFT_RST = 11;
constexpr uint8_t TFT_DC = 12;
constexpr uint8_t BTN_OK = 15;
constexpr uint16_t TFT_W = 480;
constexpr uint16_t TFT_H = 320;
constexpr uint32_t SPI_SPEED = 8000000;

constexpr uint8_t COMMAND_CLEAR_ACTIVITY = 0x01;
constexpr uint8_t COMMAND_TEST_TRANSMIT = 0x02;

constexpr uint16_t C_BG = 0x08A3;
constexpr uint16_t C_PANEL = 0x1105;
constexpr uint16_t C_LINE = 0x322A;
constexpr uint16_t C_ACCENT = 0x371A;
constexpr uint16_t C_WHITE = 0xF7BE;
constexpr uint16_t C_MUTED = 0xADD8;
constexpr uint16_t C_WARNING = 0xF62D;
constexpr uint16_t C_DANGER = 0xF38F;

bool connected = false;
uint8_t moduleVersion = 0;
uint8_t moduleFlags = 0;
uint8_t moduleEvents = 0;
bool lastOkLevel = HIGH;
unsigned long lastOkChangeMs = 0;
unsigned long lastPollMs = 0;
String notice = "WAITING FOR MODULE";

void writeCommand(uint8_t value) {
  digitalWrite(TFT_DC, LOW);
  SPI.transfer(value);
}

void writeData(uint8_t value) {
  digitalWrite(TFT_DC, HIGH);
  SPI.transfer(value);
}

void writeData16(uint16_t value) {
  writeData(value >> 8);
  writeData(value & 0xFF);
}

void lcdReset() {
  digitalWrite(TFT_RST, HIGH); delay(100);
  digitalWrite(TFT_RST, LOW);  delay(120);
  digitalWrite(TFT_RST, HIGH); delay(150);
}

void ili9488Init() {
  lcdReset();
  writeCommand(0x01); delay(150);
  writeCommand(0x11); delay(150);

  writeCommand(0xE0);
  const uint8_t gammaP[] = {0x00,0x03,0x09,0x08,0x16,0x0A,0x3F,0x78,0x4C,0x09,0x0A,0x08,0x16,0x1A,0x0F};
  for (uint8_t v : gammaP) writeData(v);
  writeCommand(0xE1);
  const uint8_t gammaN[] = {0x00,0x16,0x19,0x03,0x0F,0x05,0x32,0x45,0x46,0x04,0x0E,0x0D,0x35,0x37,0x0F};
  for (uint8_t v : gammaN) writeData(v);

  writeCommand(0xC0); writeData(0x17); writeData(0x15);
  writeCommand(0xC1); writeData(0x41);
  writeCommand(0xC5); writeData(0x00); writeData(0x12); writeData(0x80);
  writeCommand(0x36); writeData(0x28);
  writeCommand(0x3A); writeData(0x66);
  writeCommand(0xB0); writeData(0x00);
  writeCommand(0xB1); writeData(0xA0);
  writeCommand(0xB4); writeData(0x02);
  writeCommand(0xB6); writeData(0x02); writeData(0x02); writeData(0x3B);
  writeCommand(0xB7); writeData(0xC6);
  writeCommand(0xF7); writeData(0xA9); writeData(0x51); writeData(0x2C); writeData(0x82);
  writeCommand(0x29); delay(100);
}

void setAddressWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
  writeCommand(0x2A); writeData16(x0); writeData16(x1);
  writeCommand(0x2B); writeData16(y0); writeData16(y1);
  writeCommand(0x2C);
}

void rgb565To888(uint16_t color, uint8_t &r, uint8_t &g, uint8_t &b) {
  r = ((color >> 11) & 0x1F) * 255 / 31;
  g = ((color >> 5) & 0x3F) * 255 / 63;
  b = (color & 0x1F) * 255 / 31;
}

void fillRect(int x, int y, int w, int h, uint16_t color) {
  if (x < 0) { w += x; x = 0; }
  if (y < 0) { h += y; y = 0; }
  if (x >= TFT_W || y >= TFT_H || w <= 0 || h <= 0) return;
  if (x + w > TFT_W) w = TFT_W - x;
  if (y + h > TFT_H) h = TFT_H - y;

  uint8_t r, g, b;
  rgb565To888(color, r, g, b);
  setAddressWindow(x, y, x + w - 1, y + h - 1);
  digitalWrite(TFT_DC, HIGH);
  constexpr int PIXELS = 128;
  static uint8_t block[PIXELS * 3];
  for (int i = 0; i < PIXELS; ++i) {
    block[i * 3] = r; block[i * 3 + 1] = g; block[i * 3 + 2] = b;
  }
  uint32_t total = uint32_t(w) * h;
  while (total) {
    uint32_t count = total > PIXELS ? PIXELS : total;
    SPI.writeBytes(block, count * 3);
    total -= count;
  }
}

void drawRect(int x, int y, int w, int h, uint16_t color) {
  fillRect(x, y, w, 1, color); fillRect(x, y + h - 1, w, 1, color);
  fillRect(x, y, 1, h, color); fillRect(x + w - 1, y, 1, h, color);
}

void drawChar(int x, int y, char c, uint16_t fg, uint16_t bg, int size) {
  if (c < 32 || c > 127) c = '?';
  const int w = 6 * size, h = 8 * size;
  if (x < 0 || y < 0 || x + w > TFT_W || y + h > TFT_H) return;
  uint8_t fr, fg8, fb, br, bg8, bb;
  rgb565To888(fg, fr, fg8, fb); rgb565To888(bg, br, bg8, bb);
  setAddressWindow(x, y, x + w - 1, y + h - 1);
  digitalWrite(TFT_DC, HIGH);
  static uint8_t line[6 * 4 * 3];
  for (int yy = 0; yy < h; ++yy) {
    int p = 0;
    for (int xx = 0; xx < w; ++xx) {
      const int fontX = xx / size, fontY = yy / size;
      bool on = false;
      if (fontX < 5 && fontY < 8) {
        const uint8_t col = pgm_read_byte(&font5x7[(c - 32) * 5 + fontX]);
        on = (col >> fontY) & 1;
      }
      line[p++] = on ? fr : br; line[p++] = on ? fg8 : bg8; line[p++] = on ? fb : bb;
    }
    SPI.writeBytes(line, w * 3);
  }
}

void drawText(int x, int y, const String &text, uint16_t fg, uint16_t bg, int size) {
  for (size_t i = 0; i < text.length(); ++i) {
    drawChar(x, y, text[i], fg, bg, size);
    x += 6 * size;
  }
}

void drawScreen() {
  fillRect(0, 0, TFT_W, TFT_H, C_BG);
  fillRect(0, 0, TFT_W, 42, C_PANEL);
  drawText(14, 11, "LogicCube", C_ACCENT, C_PANEL, 3);
  drawText(300, 13, "IR POGO TEST", C_WHITE, C_PANEL, 2);

  const uint16_t statusColor = connected ? C_ACCENT : C_DANGER;
  drawRect(14, 58, 452, 64, statusColor);
  drawText(30, 74, connected ? "MODULE CONNECTED" : "MODULE NOT FOUND", statusColor, C_BG, 3);

  fillRect(14, 136, 452, 126, C_PANEL);
  drawText(30, 151, "ADDRESS", C_MUTED, C_PANEL, 2);
  drawText(270, 151, "0x30", C_WHITE, C_PANEL, 2);
  drawText(30, 181, "I2C", C_MUTED, C_PANEL, 2);
  drawText(270, 181, "GPIO1/2  25kHz", C_WHITE, C_PANEL, 2);
  drawText(30, 211, "VERSION / EVENTS", C_MUTED, C_PANEL, 2);
  drawText(270, 211, connected ? String(moduleVersion) + " / " + String(moduleEvents) : "- / -", C_WHITE, C_PANEL, 2);
  drawText(30, 241, "TRANSMIT", C_MUTED, C_PANEL, 2);
  drawText(270, 241, connected ? ((moduleFlags & 0x02) ? "TESTED" : "READY") : "WAIT", connected ? C_WARNING : C_MUTED, C_PANEL, 2);

  fillRect(0, 282, TFT_W, 38, C_PANEL);
  drawText(14, 294, connected ? "OK or serial t: SEND IR TEST" : "CHECK 3.3V / GND / SDA / SCL", connected ? C_WHITE : C_DANGER, C_PANEL, 2);
}

bool sendCommand(uint8_t command) {
  Wire.beginTransmission(IR_MODULE_ADDRESS);
  Wire.write(command);
  return Wire.endTransmission() == 0;
}

bool readModule(uint8_t &version, uint8_t &flags, uint8_t &events) {
  const uint8_t received = Wire.requestFrom(IR_MODULE_ADDRESS, uint8_t(5));
  if (received != 5) { while (Wire.available()) Wire.read(); return false; }
  const uint8_t m0 = Wire.read(), m1 = Wire.read();
  version = Wire.read(); flags = Wire.read(); events = Wire.read();
  return m0 == 0x4C && m1 == 0x49;
}

void requestTestTransmit() {
  if (sendCommand(COMMAND_TEST_TRANSMIT)) {
    notice = "IR test command sent";
    Serial.println(notice);
  } else {
    notice = "IR module not responding";
    Serial.println(notice);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_OK, INPUT_PULLUP);
  pinMode(TFT_DC, OUTPUT); pinMode(TFT_RST, OUTPUT);
  SPI.begin(TFT_SCK, -1, TFT_MOSI, -1);
  SPI.beginTransaction(SPISettings(SPI_SPEED, MSBFIRST, SPI_MODE0));
  ili9488Init();

  Wire.begin(MODULE_SDA_PIN, MODULE_SCL_PIN);
  Wire.setClock(MODULE_I2C_HZ);
  Serial.println("LogicCube IR pogo + LCD test");
  Serial.println("SDA=GPIO1, SCL=GPIO2, address=0x30, LCD=ILI9488");
  drawScreen();
}

void loop() {
  while (Serial.available()) {
    const char c = Serial.read();
    if (c == 't' || c == 'T') requestTestTransmit();
    if (c == 'c' || c == 'C') sendCommand(COMMAND_CLEAR_ACTIVITY);
  }

  const bool okLevel = digitalRead(BTN_OK);
  if (okLevel != lastOkLevel && millis() - lastOkChangeMs > 35) {
    lastOkChangeMs = millis();
    lastOkLevel = okLevel;
    if (okLevel == LOW) requestTestTransmit();
  }

  if (millis() - lastPollMs >= 500) {
    lastPollMs = millis();
    uint8_t version = 0, flags = 0, events = 0;
    const bool found = readModule(version, flags, events);
    const bool changed =
        found != connected ||
        (found && (version != moduleVersion ||
                   flags != moduleFlags ||
                   events != moduleEvents));
    connected = found;
    if (found) { moduleVersion = version; moduleFlags = flags; moduleEvents = events; }
    if (changed) drawScreen();

    if (found) {
      Serial.printf("CONNECTED  version=%u  IR=%s  events=%u  TX=%s\n", version,
                    (flags & 0x01) ? "SEEN" : "IDLE", events,
                    (flags & 0x02) ? "TESTED" : "READY");
    } else {
      Serial.println("NOT FOUND  check 3.3V/GND/SDA/SCL");
    }
  }
}
