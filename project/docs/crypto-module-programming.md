# LogicCube ATtiny85 암호 모듈

## 2026-09-13 구현 상태

암호 모듈의 최종 회로 역할은 6단 로터리 스위치의 위치를 읽어 메인 ESP32-S3에 전달하는 알고리즘 선택기다. 문자와 키 입력, Caesar/Vigenère/XOR/XTEA/SPECK/LEA 계산 및 화면 시각화는 메인 모듈이 담당한다.

현재 `ATtiny85_Crypto_Module.ino`는 프로토콜 v2로 PB3 로터리 ADC를 읽는다. 메인 v4.5는 8자 입력, `WEAK KEY`/`KEY A`/`KEY B`, Caesar/Vigenère/XOR/XTEA/SPECK/LEA 실행과 복호화 왕복 확인을 담당한다. 기존 프로토콜 v1 모듈도 감지하면 과거 XTEA 자체 검사 화면으로 동작한다.

## 현재 확정 회로

```text
ESP32 3.3V  -> 포고 1 -> ATtiny85 실제 8번 VCC
ESP32 GND   -> 포고 2 -> ATtiny85 실제 4번 GND
ESP32 GPIO1 -> 포고 3 -> ATtiny85 실제 5번 PB0/SDA
ESP32 GPIO2 -> 포고 4 -> ATtiny85 실제 7번 PB2/SCL

ATtiny85 실제 1번 RESET -> 10kΩ -> 3.3V
ATtiny85 실제 8번 VCC와 4번 GND 사이 -> 0.1µF

ATtiny85 실제 2번 PB3/ADC3
  -> 로터리 공통단자 A
  -> 10kΩ -> GND
  -> 0.1µF -> GND

3.3V -> 1kΩ   -> 로터리 1번
3.3V -> 2.2kΩ -> 로터리 2번
3.3V -> 4.7kΩ -> 로터리 3번
3.3V -> 10kΩ  -> 로터리 4번
3.3V -> 22kΩ  -> 로터리 5번
3.3V -> 47kΩ  -> 로터리 6번
```

별도 레귤레이터와 상태 LED는 사용하지 않는다. 사용자 결정에 따라 전원 입구의 100µF 벌크 캐패시터도 추가하지 않는다. PB1과 PB4, 로터리 두 번째 극 B 및 7~12번은 사용하지 않는다.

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

`Tools > Burn Bootloader`를 한 번 성공시킨 다음 스케치를 `Sketch > Upload Using Programmer`로 업로드한다. 완료 후 UNO와 ISP 선을 모두 제거한다.

성공 로그에는 `Device signature = 1E 93 0B`와 flash written이 모두 나타나야 한다. `Sketch uses ... bytes`만 나온 것은 컴파일 성공이며 업로드 성공을 뜻하지 않는다. `00 FF 00`, `FF 00 FF`, `00 00 FF` 같은 서명은 ISP 접촉·배선 또는 주변 회로 간섭이다. `-F`로 강제 진행하지 않는다.

UNO 5V와 LogicCube 포고 버스의 3.3V를 동시에 공급하지 않는다.

## 프로토콜 v2 시험

ATtiny85와 메인 v4.5를 모두 업로드한 뒤 다음 순서로 시험한다.

1. 메인 화면에서 `Crypto Module`을 연다.
2. 로터리를 1~6으로 돌리고 화면에 Caesar, Vigenère, XOR Compare, XTEA, SPECK, LEA가 각각 표시되는지 확인한다.
3. 표시되는 ADC가 회로도의 예상값과 가까운지 기록한다.
4. `Open Crypto Lab`을 열고 LEFT/RIGHT로 위치를 옮기며 UP/DOWN으로 8자 연습 값을 편집한다.
5. OK를 누르고 `WEAK KEY`, `KEY A`, `KEY B` 중 하나를 선택한다.
6. OK로 실행해 `CIPHER HEX`, `RECOVERED`, `ROUND TRIP VERIFIED`를 확인한다.
7. 모듈 화면의 `Clear Change Count`가 변경 횟수를 0으로 만드는지 확인한다.

v2 상태 패킷은 8바이트다.

```text
0: 0x4C ('L')
1: 0x43 ('C')
2: protocol version = 2
3: bit0 selection valid, bit1 selection changed
4: rotary selection 1..6, invalid이면 0
5: filtered ADC high byte
6: filtered ADC low byte
7: selection change count
```

명령 `0x01`은 선택 변경 플래그와 변경 횟수를 초기화한다. 암호 계산은 메인에서 실행하며 키 슬롯은 공개된 교육용 값이므로 보안 키 저장소가 아니다.

## 로터리 판정과 보정

펌웨어는 PB3를 8회 평균하고 예상 ADC `930/838/696/512/320/179` 중 오차 110 이내의 가장 가까운 위치를 선택한다. 같은 판정이 25ms 간격으로 네 번 이어져야 선택을 확정한다.

실물 저항 오차로 특정 위치가 `NO SELECTION`이 되거나 옆 위치로 판정되면 여섯 위치의 ADC를 기록해 `expected[]`와 허용 오차를 보정한다. ATtiny85 v2와 메인 v4.5는 함께 업로드한다.

## 과거 인식 문제

UNO ISP의 D10~D13을 제거하면 모듈이 인식되지 않던 문제는 2026-09-11 사용자가 배선을 수정해 해결했다고 확인했다. 같은 증상이 재발하면 RESET 10kΩ 풀업, SDA/SCL 연결과 메인보드의 I²C 풀업을 우선 확인한다.
