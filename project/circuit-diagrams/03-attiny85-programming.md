# ATtiny85 공통 프로그래밍 회로

IR 모듈과 암호 모듈의 ATtiny85를 Arduino UNO의 `Arduino as ISP`로 프로그래밍할 때 사용하는 임시 회로다. 이 배선은 포고핀으로 사용하는 동작 회로와 분리한다.

## UNO ISP 연결

```text
Arduino UNO                 ATtiny85 실제 핀

5V   ───────────────────── 8번 VCC
GND  ───────────────────── 4번 GND
D10  ───────────────────── 1번 RESET
D11  ───────────────────── 5번 PB0/MOSI
D12  ───────────────────── 6번 PB1/MISO
D13  ───────────────────── 7번 PB2/SCK
```

| UNO | ATtiny85 실제 핀 | ISP 기능 |
| --- | --- | --- |
| 5V | 8 VCC | 프로그래밍 전원 |
| GND | 4 GND | 공통 GND |
| D10 | 1 RESET | 대상 칩 선택 |
| D11 | 5 PB0 | MOSI |
| D12 | 6 PB1 | MISO |
| D13 | 7 PB2 | SCK |

## 프로그래밍 중 주변 회로 처리

```text
포고 1~4              모두 분리
LogicCube ESP32-S3     전원과 신호 모두 분리
KY-022                 가능하면 분리
IR 송신 트랜지스터     가능하면 분리
표시 LED               연결 상태에서도 보통 가능
```

PB0, PB1, PB2는 ISP 통신에도 사용되므로 주변 부품이 신호를 강제로 HIGH/LOW로 만들면 `00 FF 00`, `FF 00 FF`, `00 00 FF` 같은 잘못된 서명이 나올 수 있다.

## UNO 준비와 업로드 순서

1. UNO만 PC에 연결한다.
2. Arduino IDE에서 `File > Examples > 11.ArduinoISP > ArduinoISP`를 UNO에 일반 업로드한다.
3. 위 표대로 UNO와 ATtiny85를 연결한다.
4. ATtiny85 보드 설정을 선택한다.

```text
Board: ATtiny25/45/85
Processor: ATtiny85
Clock: Internal 8 MHz
Programmer: Arduino as ISP
```

5. 처음 8MHz로 설정할 때 `Tools > Burn Bootloader`를 한 번 실행한다.
6. 모듈 `.ino`를 열고 `Sketch > Upload Using Programmer`를 실행한다.
7. 성공 로그에서 `Device signature = 1E 93 0B`와 `bytes of flash written`을 확인한다.
8. 전원을 끄고 UNO의 5V, GND, D10, D11, D12, D13을 모두 제거한다.
9. 완성 모듈 회로에 연결하고 포고핀 3.3V로 동작시킨다.

## 업로드 판정

```text
정상 서명: Device signature = 1E 93 0B (ATtiny85)
정상 완료: ... bytes of flash written
```

`Sketch uses ... bytes`만 보이면 컴파일만 성공한 것이다. 잘못된 서명이 나오면 배선과 접촉을 고치며 `-F` 강제 옵션을 사용하지 않는다.

