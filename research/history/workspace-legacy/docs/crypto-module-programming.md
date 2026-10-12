# LogicCube ATtiny85 암호 모듈

## 역할

암호 모듈은 I2C 주소 `0x31`에서 식별자 `LC`를 반환한다. 현재 펌웨어는 ATtiny85에서 XTEA 64비트 블록 암호화와 복호화를 실행하고 원문 복원 여부를 자체 검사한다. 키는 펌웨어에 공개된 데모 값이므로 교육 및 하드웨어 검증용이다.

## ATtiny85 프로그래밍

UNO에 `ArduinoISP` 예제를 먼저 올리고 다음 ISP 배선을 연결한다.

| UNO | ATtiny85 실제 핀 |
| --- | --- |
| 5V | 8 VCC |
| GND | 4 GND |
| D10 | 1 RESET |
| D11 | 5 MOSI/PB0 |
| D12 | 6 MISO/PB1 |
| D13 | 7 SCK/PB2 |

Arduino IDE 설정:

```text
Board: ATtiny25/45/85
Processor: ATtiny85
Clock: Internal 8 MHz
Programmer: Arduino as ISP
```

`Tools > Burn Bootloader`를 한 번 성공시킨 다음 `ATtiny85_Crypto_Module.ino`를 `Sketch > Upload Using Programmer`로 업로드한다. 완료 후 UNO와 ISP 선을 모두 제거한다.

## 포고핀 연결

```text
ESP32 3.3V  -> 포고 1 -> ATtiny85 실제 8번 VCC
ESP32 GND   -> 포고 2 -> ATtiny85 실제 4번 GND
ESP32 GPIO1 -> 포고 3 -> ATtiny85 실제 5번 PB0/SDA
ESP32 GPIO2 -> 포고 4 -> ATtiny85 실제 7번 PB2/SCL
```

ESP32 쪽 SDA와 SCL에는 각각 3.3V로 연결되는 4.7k옴 풀업 저항을 둔다.

```text
ATtiny85 실제 1번 RESET -> 10k옴 -> 3.3V
ATtiny85 실제 8번과 4번 사이 -> 0.1uF
전원 입구 3.3V와 GND 사이 -> 10~100uF 전해 캐패시터
```

선택 상태 LED:

```text
ATtiny85 실제 3번 PB4 -> 330옴 -> LED 긴 다리(+)
LED 짧은 다리(-) -> GND
```

## 메인 UI 시험

`LogicCube_main.ino`를 ESP32-S3에 업로드하고 암호 모듈을 연결한다. 메인 메뉴가 `Crypto Module`로 바뀌어야 한다.

1. `Crypto Module`을 연다.
2. `Run Cipher Demo`에서 OK를 누른다.
3. 약 0.5초 뒤 `SELF TEST PASS`, `OPS 1`, `TAG XX XX XX`가 표시되는지 확인한다.
4. `Clear Results`를 실행해 `READY`, `OPS 0`, `TAG -- -- --`로 돌아오는지 확인한다.

## I2C 패킷

상태 패킷은 8바이트다.

```text
0: 0x4C ('L')
1: 0x43 ('C')
2: protocol version
3: status flags
4: operation count
5..7: encrypted result tag
```

명령은 `0x10`이 암호 데모 실행, `0x01`이 결과 초기화다.
