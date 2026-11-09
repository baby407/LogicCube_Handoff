#pragma once
// Copied verbatim from the current LogicCube LCD driver.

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
  // ILI9488 MADCTL: the previous 0x28 orientation plus MX and MY flips
  // both axes, rotating the existing 480x320 UI by 180 degrees.
  writeData(0xE8);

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
