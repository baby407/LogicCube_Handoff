// Arduino UNO + 4-pin RGB LED test.
// D9 -- 330 ohm -- R, D10 -- 330 ohm -- G, D11 -- 330 ohm -- B.
// Common-anode LED: connect the long common lead to UNO 5V.
// Each R/G/B lead needs its own 330 ohm resistor.

constexpr uint8_t RED_PIN = 9;
constexpr uint8_t GREEN_PIN = 10;
constexpr uint8_t BLUE_PIN = 11;
constexpr bool COMMON_ANODE = true;
constexpr uint8_t BRIGHTNESS = 255; // 0..255; full PWM brightness
constexpr uint8_t FRAME_DELAY_MS = 12; // About 3 seconds per transition

const uint8_t COLORS[][3] = {
  {255, 0, 0},
  {255, 80, 0},
  {255, 255, 0},
  {0, 255, 0},
  {0, 0, 255},
  {20, 0, 130},
  {255, 0, 80}
};

void setColor(uint8_t red, uint8_t green, uint8_t blue) {
  red = (uint16_t(red) * BRIGHTNESS) / 255;
  green = (uint16_t(green) * BRIGHTNESS) / 255;
  blue = (uint16_t(blue) * BRIGHTNESS) / 255;
  analogWrite(RED_PIN, COMMON_ANODE ? 255 - red : red);
  analogWrite(GREEN_PIN, COMMON_ANODE ? 255 - green : green);
  analogWrite(BLUE_PIN, COMMON_ANODE ? 255 - blue : blue);
}

void setup() {
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  setColor(0, 0, 0);
}

void loop() {
  constexpr uint8_t COLOR_COUNT = sizeof(COLORS) / sizeof(COLORS[0]);
  for (uint8_t color = 0; color < COLOR_COUNT; ++color) {
    uint8_t next = (color + 1) % COLOR_COUNT;
    for (uint16_t step = 0; step <= 255; ++step) {
      uint8_t mixed[3];
      for (uint8_t channel = 0; channel < 3; ++channel) {
        // Use 32-bit multiplication to avoid overflow on the UNO.
        mixed[channel] = COLORS[color][channel] +
          (int32_t(COLORS[next][channel]) - COLORS[color][channel]) * step / 255;
      }
      setColor(mixed[0], mixed[1], mixed[2]);
      delay(FRAME_DELAY_MS);
    }
  }
}
