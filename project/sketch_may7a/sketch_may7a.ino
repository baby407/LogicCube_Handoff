#define DETECT_PIN 10
#define RGB_LED_PIN 48

bool lastState = HIGH;

void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(DETECT_PIN, INPUT_PULLUP);

  Serial.println("LogicCube Pogo DETECT Test");
  Serial.println("Module Removed = HIGH");
  Serial.println("Module Connected = LOW");
}

void loop() {
  bool currentState = digitalRead(DETECT_PIN);

  if (currentState != lastState) {
    delay(50); // 간단한 디바운싱
    currentState = digitalRead(DETECT_PIN);

    if (currentState == LOW) {
      Serial.println("Module Connected");

      // 연결됨: 초록색 LED
      neopixelWrite(RGB_LED_PIN, 0, 50, 0);
    } else {
      Serial.println("Module Removed");

      // 제거됨: 빨간색 LED
      neopixelWrite(RGB_LED_PIN, 50, 0, 0);
    }

    lastState = currentState;
  }

  delay(20);
}