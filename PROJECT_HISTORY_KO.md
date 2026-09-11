# LogicCube 프로젝트 작업 이력

이 문서는 2026-09-10까지 이 PC에서 확인 가능한 소스, 로그, 사진과 사용자 실물 보고를 바탕으로 작업 흐름을 정리한 기록이다. 테스트 상태의 최종 판단은 `CURRENT_STATE.md`를 따른다.

## 2026-09-10 메인 펌웨어 v4.4 Wi-Fi 모듈 통합

- 메인 모듈 탐색에 주소 `0x32`, 식별자 `LW`, 5바이트 상태 패킷 검증을 추가했다.
- Wi-Fi 모듈 연결 시 홈의 `Modules`가 `WiFi Module`로 바뀌도록 했다.
- 전용 화면에 준비 상태, 프로필 수, 상태 LED 점멸과 기존 WiFi Scan 진입 동작을 추가했다.
- C++ 프레임버퍼에서 홈·전용 화면, 버튼 이동, 부분/전체 렌더링 동등성을 검증했다.
- Arduino CLI와 ESP32 코어 3.3.8 전체 빌드에서 Flash 1,229,807/1,310,720 bytes, RAM 78,936/327,680 bytes로 통과했다.
- ATtiny85 실물 업로드는 잘못된 장치 서명으로 아직 완료되지 않았으며 메인 v4.4도 실물 보드에는 아직 업로드하지 않았다.

## 2026-09-10 모듈별 회로도 전용 폴더 추가

- `project/circuit-diagrams/`를 만들고 회로 자료를 펌웨어 및 일반 문서와 분리했다.
- 공통 4핀 포고 버스와 메인보드 SDA/SCL 풀업 회로를 정리했다.
- IR 모듈의 ATtiny85, KY-022, 표시 LED, S8050, IR LED 전체 연결과 부품표를 추가했다.
- Crypto 모듈의 최소 독립 동작 회로와 UNO ISP 선 제거 시 진단표를 추가했다.
- Arduino UNO를 이용한 ATtiny85 ISP 프로그래밍 전용 배선과 정상 업로드 판정 기준을 추가했다.
- ATtiny85 주소 `0x32`, 식별자 `LW`의 Wi-Fi 식별 모듈 스케치와 회로도를 추가하고 8MHz 설정으로 컴파일했다.

## 1. 메인 하드웨어 구성과 LCD 복구

- ESP32-S3 N16R8 계열 보드, ILI9488 480×320 SPI LCD, 5개 물리 버튼을 기준 하드웨어로 확정했다.
- 업로드는 ESP32 보드의 USB 연결과 Arduino IDE 일반 업로드를 사용했다. 컴파일 용량 출력과 실제 업로드 완료 로그를 구분했다.
- 초기 LCD는 백라이트만 켜진 흰 화면이었다. 전원, GND, SPI, DC/RESET/CS와 드라이버 설정을 나누어 확인했고 이후 사용자가 정상 화면 출력을 확인했다.
- ESP-ROM 부팅 로그는 115200bps에서 확인했다. 깨진 선두 문자는 부팅 시점/보레이트 영향으로 구분했다.

## 2. 버튼 UI와 화면 깜빡임

- 버튼은 UP GPIO4, DOWN GPIO5, LEFT GPIO6, RIGHT GPIO7, OK GPIO15로 정리했다.
- 버튼 이동 때 화면이 리셋되는 것처럼 보인다는 영상 보고를 분석했다. 실제 MCU 재부팅보다는 전체 화면 재그리기 현상이 중심이었고, 메뉴 선택 변경을 부분 갱신하도록 수정했다.
- 전체 화면 전환과 선택 행 갱신을 분리하고, 부분 렌더링 결과가 전체 렌더링 결과와 같은지 PC 프레임버퍼 테스트를 추가했다.

## 3. UI v4.1 재설계

- 사용자가 승인한 청록색/검은색 UI 시안을 바탕으로 2열 홈, 기능 설명, Wi-Fi/BLE 목록·상세, USB HID와 Board Info 화면을 구현했다.
- Wi-Fi/BLE 목록은 3행, 최대 6개 결과, 페이지 이동, 빈 결과·오류·검색 중 상태를 구분한다.
- 상세 화면의 RSSI, 채널/주소, 보안, BSSID 값을 3배 글꼴로 확대하고 라벨/안내는 2배로 유지했다.
- 디자인 값은 `design/logiccube-ui.json`에서 검증 후 `ui_theme.h`를 생성하도록 분리했다.
- 자체 5×7 ASCII 폰트와 ILI9488 직접 SPI 드라이버를 유지했다.

## 4. 전용 브라우저 미리보기 편집기

- 480×320 Canvas, 펌웨어와 같은 비트맵 폰트와 RGB565 색상, 5개 버튼/키보드 이동을 구현했다.
- 전체 화면과 Wi-Fi/BLE의 0/1/3/6개, 초과 결과, 오류, 긴 이름, 비ASCII 예제를 제공한다.
- 색상과 제한된 배치/글자 배율 편집, 즉시 갱신, 픽셀 격자, 원본/편집본 비교, 브라우저 검증까지 1~2단계를 완료했다.
- USB HID는 브라우저 내부 모의 실행만 제공하며 실제 PC 키 입력은 보내지 않는다.
- JSON 가져오기/내보내기, 임시 저장, 실행 취소/다시 실행, 변경 목록은 3단계로 남아 있다.
- 현재 브라우저 상태 모델은 v4.1 기본 화면 계약이며 v4.3 IR/Crypto 동적 모듈 화면은 아직 이식되지 않았다.

## 5. ATtiny85 프로그래밍 기반 확인

- Arduino UNO에 `ArduinoISP`를 일반 업로드하고 UNO D10/D11/D12/D13을 ATtiny85 RESET/MOSI/MISO/SCK에 연결하는 절차를 정리했다.
- ATtiny85 PB4 점멸 코드로 프로그래밍 성공을 LED로 확인했다.
- 정상 장치 서명은 `1E 93 0B`다. `FF 00 FF`, `00 FF 00`, `00 00 FF`는 배선, 접촉, MISO 또는 주변 회로 간섭으로 판단했다.
- `Missing programmer`는 ATtiny85에서 `Arduino as ISP` 선택 및 `Upload Using Programmer`를 사용하도록 구분했다. ESP32 메인 펌웨어는 일반 업로드를 사용한다.
- 100µF 캐패시터는 UNO ISP 자동 리셋 방지 시 `+ → UNO RESET`, `- → UNO GND`로 사용했다. ATtiny85 프로그래밍 후에는 ISP 선을 제거한다.

## 6. IR 기초 회로와 송수신 시험

- 일반 LED와 IR LED를 교체해 극성/출력 동작을 확인했다. IR LED는 가시광 LED처럼 육안으로 보이지 않으며 카메라 감도도 기기마다 다르다는 점을 구분했다.
- KY-022는 38kHz 적외선 수신 모듈이며 S 출력은 적외선 수신 시 LOW가 된다.
- KY-022 S를 분리했을 때 계속 켜져 있던 외부 LED가 꺼지는 것으로 입력 경로를 확인했다.
- ATtiny85의 `INPUT_PULLUP`으로 KY-022 입력이 동작해 외부 10kΩ KY-022 풀업은 최종 회로에서 생략했다.
- PB1에서 S8050 NPN 트랜지스터를 구동하고 IR LED에 38kHz 버스트를 보내는 회로를 구성했다.

## 7. IR 포고핀 모듈

- 포고핀 4개를 3.3V, GND, SDA, SCL로 정하고 ESP32 GPIO1/2를 I²C 버스로 사용했다.
- ATtiny85 IR 모듈은 주소 `0x30`, 식별자 `LI`, 프로토콜 버전 1을 반환한다.
- ESP32 단독 검사 스케치에서 `CONNECTED version=1 IR=IDLE events=0 TX=READY`를 확인했다.
- 시리얼 `t` 명령 뒤 `IR test command sent`, 이후 `TX=TESTED`를 확인했다. IR LED 송신 때 KY-022 내장 LED도 점멸했다.
- 메인 펌웨어에 모듈 자동 인식, `Send IR Test`, `Clear Activity`, 분리 감지를 통합했고 사용자가 정상 작동을 확인했다.

## 8. Crypto 포고핀 모듈

- ATtiny85 주소 `0x31`, 식별자 `LC`의 Crypto 모듈 펌웨어를 작성했다.
- 공개 데모 키를 사용하는 XTEA 64비트 암호화·복호화 왕복 자체 검사, 결과 TAG, 실행 횟수와 초기화 명령을 구현했다.
- 메인 UI에 `Crypto Module`, `Run Cipher Demo`, `Clear Results`, `SELF TEST PASS/FAIL`, `OPS`, `TAG` 표시를 추가했다.
- ATtiny85 스케치는 Flash 2184/8192 bytes, RAM 112/512 bytes로 컴파일됐다.
- 별도 v4.3 모듈 통합본에 저장소의 더 최신인 Wi-Fi/BLE 상세 3× 글꼴 개선을 병합했다.
- 병합된 메인 v4.3은 Flash 1,228,303/1,310,720 bytes, RAM 78,936/327,680 bytes로 다시 빌드됐다.
- PC UI 테스트에서 Crypto 연결, 실행, 결과 표시, 초기화와 부분/전체 렌더링 동등성을 확인했다.
- 실물에서는 UNO D10~D13을 연결한 상태에서만 Crypto Module이 나타난다. UNO가 RESET 또는 I²C 풀업/접촉 누락을 대신하는 상황으로 보고 있으며 독립 포고핀 동작은 미완료다.

## 9. 현재 진단 기준

Crypto 모듈은 다음 최소 회로에서 UNO 없이 동작해야 한다.

```text
ATtiny85 8 VCC   → 포고 3.3V
ATtiny85 4 GND   → 포고 GND
ATtiny85 5 PB0   → 포고 SDA, SDA → 4.7kΩ → 3.3V
ATtiny85 7 PB2   → 포고 SCL, SCL → 4.7kΩ → 3.3V
ATtiny85 1 RESET → 10kΩ → 3.3V
```

UNO D10 제거 시 실패하면 RESET 풀업, D11 제거 시 실패하면 SDA, D13 제거 시 실패하면 SCL을 우선 확인한다. D12/PB1은 Crypto 실행에 필요하지 않아야 한다. UNO의 5V 출력 핀을 ESP32 3.3V 버스와 함께 연결한 상태로 운영하지 않는다.

## 10. 기록된 산출물

- 최신 ESP32 메인 소스와 UI 헤더.
- ATtiny85 IR/Crypto 모듈 및 기초 테스트 스케치.
- TinyWireS 의존 라이브러리와 라이선스.
- 포고핀 회로도 SVG/PNG 및 부품 참고 이미지.
- 브라우저 미리보기 편집기, Node/Python/C++ 테스트.
- v4.1 기본 UI와 v4.3 IR/Crypto 모듈 화면 PNG.
- LCD, 배선, ATtiny85 프로그래밍과 포고핀 시제품 사진.
- 빌드 용량, 바이너리 해시, 테스트 결과와 현재 미해결 상태 문서.

빌드 캐시, `.o/.elf/.bin`, 중복 ZIP과 PC별 절대 경로 데이터는 Git 저장소에서 제외한다. 재현에 필요한 소스와 설정, 검증 수치와 해시는 보존한다.

## 2026-09-11 메인 회로 물리 스위치 및 독립 포트 2개 확정

- EasyEDA Pro 메인 회로에서 LTC2954 푸시버튼 전원 제어 IC, AO3401 MOSFET, 별도 BACK 버튼과 관련 수동소자를 제거했다.
- 전원 경로를 `3.7V 배터리 → TP4056 → MT3608 → MST-12D18G4 물리 스위치 → SYS_5V`로 변경했다.
- LCD를 GPIO9 SCK, GPIO10 MOSI, GPIO11 RESET, GPIO12 DC, CS GND로 정리하고 버튼 5개를 GPIO4/5/6/7/15와 GND 사이에 각각 연결했다.
- 보안 포트는 3.3V/GND/GPIO1 SDA/GPIO2 SCL, 기타 포트는 3.3V/GND/GPIO43 SDA/GPIO44 SCL의 독립 버스로 확정했다.
- 각 독립 버스에 SDA/SCL 4.7kΩ 풀업 한 쌍을 두고 EasyEDA 라이브 스냅샷으로 전원·LCD·버튼·포트 연결 24개를 모두 확인했다.
- 최신 EasyEDA Pro 원본 `project/easyeda/MainModule.eprj2`와 두 포트용 텍스트 넷리스트를 저장소에 추가했다.
- GPIO43/44 두 번째 `TwoWire` 펌웨어와 UART0/USB CDC 충돌 검증은 후속 작업으로 남겼다.
- UNO ISP 선을 제거하면 Crypto 모듈이 인식되지 않던 문제는 사용자가 실물 수정으로 해결했다고 확인했다.
