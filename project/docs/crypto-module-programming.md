# LogicCube ATtiny85 암호 모듈

## 2026-09-11 설계 상태

암호 모듈의 최종 회로 역할은 6단 로터리 스위치의 위치를 읽어 메인 ESP32-S3에 전달하는 알고리즘 선택기다. 문자와 키 입력, Caesar/Vigenère/XOR/XTEA/SPECK/LEA 계산 및 화면 시각화는 메인 모듈이 담당한다.

현재 저장소의 `ATtiny85_Crypto_Module.ino`는 이전 단계의 프로토콜 v1 구현이다. 공개 데모 키로 고정 XTEA 암호화·복호화 자체 검사를 실행하며 아직 로터리 ADC를 읽지 않는다. 따라서 아래의 프로그래밍 절차는 현재 v1을 업로드하는 절차이고, 새 로터리 기능은 후속 펌웨어 작업이다.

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

## 현재 구현된 v1 시험

현재 펌웨어와 메인 UI를 그대로 시험할 때는 다음 순서를 사용한다.

1. 메인 화면에서 `Crypto Module`을 연다.
2. `Run Cipher Demo`에서 OK를 누른다.
3. 약 0.5초 뒤 `SELF TEST PASS`, `OPS 1`, `TAG XX XX XX`가 표시되는지 확인한다.
4. `Clear Results`를 실행해 `READY`, `OPS 0`, `TAG -- -- --`로 돌아오는지 확인한다.

v1 상태 패킷은 8바이트다.

```text
0: 0x4C ('L')
1: 0x43 ('C')
2: protocol version = 1
3: status flags
4: operation count
5..7: encrypted result tag
```

명령은 `0x10`이 고정 XTEA 데모 실행, `0x01`이 결과 초기화다. 키는 공개된 교육용 값이며 보안 키 저장소가 아니다.

## 로터리 펌웨어 후속 작업

1. PB3에서 ADC 값을 여러 번 읽어 평균 또는 중앙값을 구한다.
2. 6개 위치의 실측 ADC 값을 기록한다.
3. 인접 실측값 사이의 중간점을 판정 경계로 사용한다.
4. 경계 부근 떨림을 막기 위해 히스테리시스와 짧은 디바운스를 적용한다.
5. 프로토콜 버전을 올리고 선택 위치 `1~6`과 유효 상태를 메인 모듈에 전달한다.
6. 메인 ESP32-S3에서 선택 위치를 Caesar, Vigenère, XOR, XTEA, SPECK, LEA에 매핑한다.
7. 메인 화면의 5개 버튼으로 가상 업무 예제 또는 최대 8자의 영문·숫자와 교육용 키 슬롯을 선택한다.

기존 v1 메인 펌웨어는 8바이트 패킷과 고정 XTEA 결과를 기대하므로 ATtiny85만 먼저 변경하지 않는다. ATtiny85 프로토콜과 메인 펌웨어를 같은 변경에서 함께 갱신하고 검증해야 한다.

## 과거 인식 문제

UNO ISP의 D10~D13을 제거하면 모듈이 인식되지 않던 문제는 2026-09-11 사용자가 배선을 수정해 해결했다고 확인했다. 같은 증상이 재발하면 RESET 10kΩ 풀업, SDA/SCL 연결과 메인보드의 I²C 풀업을 우선 확인한다.
