# LogicCube IR 서브 모듈 프로그래밍 순서

## 준비

최종 모듈에서 KY-022 S 신호의 외부 10kΩ 풀업은 제거한다. ATtiny85 펌웨어가 `INPUT_PULLUP`을 사용한다. SDA와 SCL의 4.7kΩ 풀업 두 개, RESET의 10kΩ 풀업은 유지한다.

2026-09-11 최종 회로는 별도 상태 LED를 사용하지 않는다. 현재 펌웨어가 PB4에 상태를 출력하더라도 PB4가 미연결이면 회로 동작에는 영향이 없다. 실제 리모컨 프레임 녹화·저장·재송신은 아직 구현 전이며 현재 코드는 활동 감지와 고정 시험 패턴 송신만 제공한다.

## 1. TinyWireS 라이브러리 설치

Arduino IDE에서 `Sketch > Include Library > Manage Libraries`를 열고 `TinyWireS`를 검색한다. `TinyWireS by Nadav Matalon`을 설치한다.

## 2. ATtiny85 프로그래밍

포고핀과 ESP32-S3 연결을 먼저 분리한다. ATtiny85를 UNO ISP에 연결한다.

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
Port: UNO의 COM 포트
```

클럭을 1MHz에서 8MHz로 변경하므로 `Tools > Burn Bootloader`를 한 번 실행한다. 이후 `ATtiny85_IR_Module.ino`를 열고 `Sketch > Upload Using Programmer`로 업로드한다.

업로드가 끝나면 전원을 끄고 UNO의 5V, GND, D10, D11, D12, D13을 모두 제거한다.

## 3. 포고핀 연결

```text
ESP32 3.3V  ↔ 포고 1 ↔ ATtiny85 8번 VCC
ESP32 GND   ↔ 포고 2 ↔ ATtiny85 4번 GND
ESP32 GPIO1 ↔ 포고 3 ↔ ATtiny85 5번 PB0/SDA
ESP32 GPIO2 ↔ 포고 4 ↔ ATtiny85 7번 PB2/SCL
```

ATtiny85에는 UNO 5V가 아닌 포고핀의 3.3V만 공급한다.

## 4. ESP32-S3 임시 검사 코드 업로드

`ESP32_IR_Module_Test.ino`를 열고 다음 설정으로 일반 업로드한다.

```text
Board: ESP32S3 Dev Module
USB CDC On Boot: Enabled
Flash Size: 16MB
PSRAM: OPI PSRAM
Serial Monitor: 115200 baud
```

시리얼 모니터에서 다음 메시지가 반복되면 포고핀과 I2C 통신이 정상이다.

```text
CONNECTED  version=1  IR=IDLE  events=0  TX=READY
```

`NOT FOUND`가 나오면 포고핀의 3.3V, GND, SDA, SCL 순서와 4.7kΩ 풀업을 확인한다.

시리얼 모니터에 `t`를 입력하면 ATtiny85가 IR 시험 신호를 송신한다. `c`를 입력하면 IR 수신 기록을 지운다.

이 ESP32 코드는 포고핀 통신을 검증하기 위한 임시 코드다.

## 5. LogicCube 메인 UI 사용

검증이 끝나면 `LogicCube_main/LogicCube_main.ino`를 ESP32-S3에 업로드한다. 메인 펌웨어 v4.3부터 GPIO1/2의 모듈 버스를 0.5초마다 확인하고 IR 및 암호 모듈을 구분한다.

- 모듈 없음: 메인 메뉴 `Modules` 항목에 `AUTO` 표시
- IR 모듈 연결: `IR` 표시 및 `IR Module` 화면 활성화
- `Send IR Test`: ATtiny85에 38kHz IR 시험 송신 명령 전달
- `Clear Activity`: IR 수신 플래그와 이벤트 수 초기화
- 포고핀 분리: 세 번 연속 응답 실패 후 약 1.5초 안에 연결 해제 반영

IR 모듈은 식별 패킷 `4C 49 01 flags events`를 I2C 주소 `0x30`에서 반환한다. ESP32는 이 식별값이 일치할 때만 IR 기능을 활성화한다.
