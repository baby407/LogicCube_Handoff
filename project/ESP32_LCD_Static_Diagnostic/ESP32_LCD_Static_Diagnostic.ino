// Battery-only LCD isolation: draw once at 1MHz, then leave SPI quiet.
// Same LCD pins, initialization, orientation and pixel writer as the main app.
#include <Arduino.h>
#include <SPI.h>
#include <esp_system.h>
#include "font5x7.h"

constexpr int TFT_SCK = 9, TFT_MOSI = 10, TFT_RST = 11, TFT_DC = 12;
constexpr int TFT_W = 480, TFT_H = 320;
constexpr int BUTTON_OK = 15, BUTTON_LEFT = 6;
constexpr uint16_t BLACK = 0x0000, WHITE = 0xFFFF;
#include "lcd_driver.h"

constexpr uint32_t LCD_HZ = 1000000;
bool updating = false, markerOn = false;
bool lastOK = HIGH, lastLeft = HIGH;
uint32_t lastInputMs = 0, lastHeartbeatMs = 0, lastUpdateMs = 0;
uint32_t updateCount = 0;
bool automaticTest = true;
uint8_t automaticPhase = 0;
uint32_t phaseStartedMs = 0;

void drawStaticPattern() {
  updating = false;
  markerOn = false;
  updateCount = 0;
  Serial0.println("[LCD-STATIC] drawing at 1MHz");
  SPI.beginTransaction(SPISettings(LCD_HZ, MSBFIRST, SPI_MODE0));
  ili9488Init();
  fillScreen(BLACK);
  fillRect(0, 85, 160, 90, 0xF800);
  fillRect(160, 85, 160, 90, 0x07E0);
  fillRect(320, 85, 160, 90, 0x001F);
  digitalWrite(TFT_DC, HIGH);
  SPI.endTransaction();
  // Leave the LCD quiet for 30s before testing updates without a button press.
  automaticTest = true;
  automaticPhase = 0;
  phaseStartedMs = millis();
  Serial0.println("[LCD-STATIC] QUIET: RGB commands complete; LCD writes stopped");
  Serial0.println("[LCD-STATIC] AUTO: quiet 30s, updating 30s, then quiet indefinitely");
}

void setUpdating(bool enabled) {
  updating = enabled;
  lastUpdateMs = millis();
  Serial0.printf("[LCD-STATIC] mode=%s\n", updating ? "UPDATING" : "QUIET");
}

void setup() {
  Serial0.begin(115200);
  Serial0.printf("[LCD-STATIC] boot reset_reason=%d\n", (int)esp_reset_reason());
  Serial0.println("[LCD-STATIC] OK/r=restart automatic test; LEFT/u=manual toggle (cancels automatic test)");
  pinMode(TFT_RST, OUTPUT);
  digitalWrite(TFT_RST, LOW);
  pinMode(TFT_DC, OUTPUT);
  digitalWrite(TFT_DC, HIGH);
  pinMode(BUTTON_OK, INPUT_PULLUP);
  pinMode(BUTTON_LEFT, INPUT_PULLUP);
  delay(1200);
  SPI.begin(TFT_SCK, -1, TFT_MOSI, -1);
  drawStaticPattern();
  lastOK = digitalRead(BUTTON_OK);
  lastLeft = digitalRead(BUTTON_LEFT);
}

void loop() {
  for (uint8_t n = 0; n < 16 && Serial0.available(); ++n) {
    const char command = (char)Serial0.read();
    if (command == 'r') drawStaticPattern();
    else if (command == 'u') {
      automaticTest = false;
      setUpdating(!updating);
    }
  }
  if (millis() - lastInputMs >= 80) {
    lastInputMs = millis();
    const bool ok = digitalRead(BUTTON_OK);
    const bool left = digitalRead(BUTTON_LEFT);
    if (ok == LOW && lastOK == HIGH) drawStaticPattern();
    else if (left == LOW && lastLeft == HIGH) {
      automaticTest = false;
      setUpdating(!updating);
    }
    lastOK = ok;
    lastLeft = left;
  }
  if (automaticTest && automaticPhase < 2 && millis() - phaseStartedMs >= 30000) {
    ++automaticPhase;
    phaseStartedMs = millis();
    setUpdating(automaticPhase == 1);
    Serial0.printf("[LCD-STATIC] AUTO phase=%u\n", automaticPhase);
  }
  if (updating && millis() - lastUpdateMs >= 1000) {
    lastUpdateMs = millis();
    markerOn = !markerOn;
    SPI.beginTransaction(SPISettings(LCD_HZ, MSBFIRST, SPI_MODE0));
    fillRect(220, 230, 40, 40, markerOn ? WHITE : BLACK);
    digitalWrite(TFT_DC, HIGH);
    SPI.endTransaction();
    ++updateCount;
  }
  if (millis() - lastHeartbeatMs >= 1000) {
    lastHeartbeatMs = millis();
    Serial0.printf("[LCD-STATIC] uptime_ms=%lu mode=%s updates=%lu heap=%lu\n",
      (unsigned long)millis(), updating ? "UPDATING" : "QUIET",
      (unsigned long)updateCount, (unsigned long)ESP.getFreeHeap());
  }
  delay(10);
}
