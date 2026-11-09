// Temporary LogicCube LCD/power diagnostic. No radio, I2C, HID or host wait.
// Target: ESP32-S3. Keep lcd_driver.h and font5x7.h in this sketch folder.
#include <Arduino.h>
#include <SPI.h>
#include <esp_system.h>
#include "font5x7.h"

constexpr int TFT_SCK = 9, TFT_MOSI = 10, TFT_RST = 11, TFT_DC = 12;
constexpr int TFT_W = 480, TFT_H = 320;
constexpr int BUTTON_OK = 15, BUTTON_LEFT = 6;
constexpr uint16_t BLACK = 0x0000, WHITE = 0xFFFF;
#include "lcd_driver.h"

uint32_t spiFrequency = 8000000;
uint32_t lastCounterMs = 0, lastButtonMs = 0;
bool previousOK = HIGH, previousLeft = HIGH;
bool spiStarted = false;

void diagnosticText(int x, int y, const char *text, int scale = 2) {
  while (*text && x + 6 * scale <= TFT_W) {
    drawChar(x, y, *text++, WHITE, BLACK, scale);
    x += 6 * scale;
  }
}

void startDisplay(uint32_t frequency) {
  Serial0.printf("[LCD-DIAG] init start spi_hz=%lu\n", (unsigned long)frequency);
  if (spiStarted) SPI.endTransaction();
  spiFrequency = frequency;
  SPI.beginTransaction(SPISettings(frequency, MSBFIRST, SPI_MODE0));
  spiStarted = true;
  ili9488Init();
  fillScreen(BLACK);
  diagnosticText(18, 18, "LOGICCUBE LCD / POWER TEST");
  char line[48];
  snprintf(line, sizeof(line), "SPI: %lu MHz  RESET: %d",
           (unsigned long)(frequency / 1000000), (int)esp_reset_reason());
  diagnosticText(18, 48, line);
  fillRect(0, 85, 160, 90, 0xF800);
  fillRect(160, 85, 160, 90, 0x07E0);
  fillRect(320, 85, 160, 90, 0x001F);
  diagnosticText(18, 193, "USB host is not required");
  diagnosticText(18, 222, "OK: retry LCD at 1 MHz");
  diagnosticText(18, 250, "LEFT: retry LCD at 8 MHz");
  lastCounterMs = 0;
  Serial0.printf("[LCD-DIAG] draw commands complete spi_hz=%lu\n", (unsigned long)frequency);
}

void setup() {
  Serial0.begin(115200);
  Serial0.printf("[LCD-DIAG] boot reset_reason=%d\n", (int)esp_reset_reason());
  Serial0.println("[LCD-DIAG] UART commands: r=retry 1MHz, f=retry 8MHz");
  // Hold reset LOW while the firmware starts; do not depend on USB serial.
  pinMode(TFT_RST, OUTPUT);
  digitalWrite(TFT_RST, LOW);
  pinMode(TFT_DC, OUTPUT);
  digitalWrite(TFT_DC, HIGH);
  pinMode(BUTTON_OK, INPUT_PULLUP);
  pinMode(BUTTON_LEFT, INPUT_PULLUP);
  delay(1200);
  SPI.begin(TFT_SCK, -1, TFT_MOSI, -1);
  startDisplay(8000000);
}

void loop() {
  // Bounded UART command processing; no USB connection or input is required.
  for (uint8_t count = 0; count < 16 && Serial0.available(); ++count) {
    const char command = (char)Serial0.read();
    if (command == 'r') startDisplay(1000000);
    else if (command == 'f') startDisplay(8000000);
  }
  const uint32_t now = millis();
  const bool ok = digitalRead(BUTTON_OK);
  const bool left = digitalRead(BUTTON_LEFT);
  if (now - lastButtonMs >= 80) {
    if (ok == LOW && previousOK == HIGH) {
      lastButtonMs = now;
      startDisplay(1000000);
    } else if (left == LOW && previousLeft == HIGH) {
      lastButtonMs = now;
      startDisplay(8000000);
    }
    previousOK = ok;
    previousLeft = left;
  }
  if (millis() - lastCounterMs >= 1000) {
    lastCounterMs = millis();
    char line[40];
    snprintf(line, sizeof(line), "UPTIME: %lu seconds", (unsigned long)(millis() / 1000));
    fillRect(18, 285, 444, 20, BLACK);
    diagnosticText(18, 285, line);
    Serial0.printf("[LCD-DIAG] uptime_ms=%lu spi_hz=%lu heap=%lu\n",
                   (unsigned long)millis(), (unsigned long)spiFrequency,
                   (unsigned long)ESP.getFreeHeap());
  }
  delay(10);
}
