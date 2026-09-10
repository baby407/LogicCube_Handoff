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

성공 로그에는 `Device signature = 1E 93 0B`와 flash written이 모두 나타나야 한다. `Sketch uses 2184 bytes`만 나온 것은 컴파일 성공이며 업로드 성공을 뜻하지 않는다. `00 FF 00`, `FF 00 FF`, `00 00 FF` 같은 서명은 ISP 접촉·배선 또는 주변 회로 간섭이다. `-F`로 강제 진행하지 않는다.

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

## 현재 실물 상태와 해결할 항목

2026-09-10 현재 Crypto Module은 UNO ISP의 D10~D13이 ATtiny85에 연결되어 있을 때만 메인 UI에 나타난다. 이것은 정상 최종 상태가 아니다. UNO 연결이 RESET 또는 SDA/SCL의 누락된 풀업·접촉 경로를 대신하는 것으로 보고 다음 순서로 분리한다.

1. ESP32와 모듈 전원을 끈다.
2. UNO 5V/GND와 D10~D13을 모두 제거한다.
3. ATtiny85 실제 1번 RESET의 `10kΩ → 3.3V`를 확인한다.
4. 실제 5번 SDA와 실제 7번 SCL이 포고핀까지 직접 이어지고 각각 `4.7kΩ → 3.3V`인지 확인한다.
5. D10, D11, D12, D13을 하나씩 제거하는 진단에서는 D10이 RESET, D11이 SDA, D13이 SCL 원인을 가리킨다. D12/PB1은 Crypto 실행에 필요하지 않아야 한다.

UNO 5V 출력 신호와 ESP32의 3.3V I²C 버스를 동시에 연결한 상태로 모듈을 사용하지 않는다.
