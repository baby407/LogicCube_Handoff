# 2026-11-09 최신 갱신 — LCD GND 진단 및 외부 BLE

일반 메인은 **v5.5.0 External BLE**, 데모는 **v5.5.0 Legacy WiFi + BLE Demo**다. ESP32-C3-DevKitM-1 BLE 모듈(SDA4/SCL5, 주소0x33) 인식·광고 검색·이름/주소/RSSI·최대20개 결과 전송을 두 버전에 추가했다. 최신 GPIO는 왼쪽 SDA1/SCL2, 오른쪽 SDA42/SCL41, 배터리ADC8이다.

배터리 LCD 자동 진단은 짧은 **ESP32 GND ↔ LCD GND 선 추가 후 사용자 통과 보고**가 있다. 특정 납땜점이나 모든 전원 부하의 정상까지 확정한 것은 아니다. BLE C3/메인/데모는 컴파일·호스트 시험 통과이며, BLE 추가본의 실물 업로드·포고핀/BLE 통신 성공 보고는 아직 없다. BLE 이전 메인 v5.4 복원본의 USB 업로드·UART 메뉴 갱신 시험은 통과했지만 배터리 메인 UI 최종 보고는 없다.

자세한 변경·검증표·다음 시험은 [UPDATES_2026_11_09_KO.md](UPDATES_2026_11_09_KO.md), 업로드는 [C3 BLE 안내](project/ESP32_C3_BLE_Module/README.md)를 따른다. 아래 기존 본문은 당시 기록이며 최신 상태와 충돌하면 이 갱신과 실제 소스를 우선한다.

---

# 2026-10-12 논문 자료집 갱신

현재 소스는 **메인 v5.4.0 C5 Network Services**, C5 문서상 펌웨어v14/프로토콜v6이다. 최신 GPIO는 왼쪽 SDA1/SCL2, 오른쪽 SDA42/SCL41, 배터리ADC8이다. GPIO43/44를 쓰던 이전 넷리스트와 구분한다. GPS의 UART/NMEA/교실 기능은 역사적 실험이며 최신 메인에는 없다. IR은 현재 한 프레임을 한 번 재생하며 공기청정기 재생 성공은 아직 확인하지 못했다. 최신 C5 전체 기능의 컴파일/업로드/실물 동작은 미검증이다.

논문 자료는 [research/README.md](research/README.md)에서 시작한다. 설계·프로토콜·역사·성공/실패 로그·검증·실험계획·KiCad 초안을 포함한다. 아래 기존 문서 본문은 이전 v4.x 인수인계 기록이며, 최신 판단에는 실제 소스와 research의 증거 수준을 우선한다. 과거 결과를 최신 버전의 실물 검증으로 사용하지 않는다.

---

# LogicCube 현재 상태

기준일: 2026-09-17. 판단 우선순위는 이 문서, 실제 `project/` 소스, 최신 사용자 실물 보고, 과거 참고 자료 순이다.

## 현재 결론

- 최신 메인 펌웨어는 `project/LogicCube_main/LogicCube_main.ino`의 **v4.9.0 IR Learn Replay 통합본**이다. v4.8.1의 배터리 표시, GPIO1/2·25kHz 포고 동작과 빠른 분리 표시를 유지하면서 IR 학습·EEPROM 저장·재송신 기능을 추가했다.
- ILI9488 LCD와 5개 버튼 UI, Wi-Fi/BLE 탐색, USB HID 교육 데모를 유지한다.
- 메인 회로에는 보안 포트 GPIO1/2와 기타 포트 GPIO43/44의 독립 3.3V I²C 포트 2개가 구현되어 있다. 현재 펌웨어는 GPIO1/2만 사용하며 GPIO43/44용 두 번째 `TwoWire` 구현은 후속 작업이다.
- IR 모듈은 주소 `0x30`, Crypto 모듈은 주소 `0x31`, Wi-Fi 식별 모듈은 주소 `0x32`로 식별한다.
- IR 모듈의 단독 I²C 통신, 시험 송신, 메인 UI 자동 인식은 사용자가 실물에서 성공을 확인했다. 프로토콜 v2는 최대 100개 원시 펄스를 10µs 단위로 캡처해 EEPROM에 저장하고 38kHz 반송파로 300ms 간격 두 번 재송신한다. 일반 LED가 한 번만 깜빡여 보이는 결과는 짧은 버스트의 육안 관찰이므로 실제 리모컨 재생 성공 판정으로 사용하지 않는다. 새 기능의 실물 리모컨 시험은 남아 있다.
- Crypto 프로토콜 v2는 PB3 ADC로 6단 로터리를 읽어 선택 위치·ADC·변경 횟수를 전송한다. 메인 Crypto Lab은 8자 입력, 3개 교육용 키와 Caesar/Vigenère/XOR/XTEA/SPECK/LEA 암복호화 왕복 비교를 구현했고 PC UI·알고리즘 테스트를 통과했다.
- Wi-Fi 식별 모듈은 ATtiny85 주소 `0x32`, 식별자 `LW` 펌웨어와 메인 자동 인식·동적 메뉴·LED 시험·Wi-Fi Scan 진입 UI를 구현했다. 실물 연결에서 포고 전원에 직접 단 100µF가 LCD 깨짐과 정지를 일으켰고, 100µF를 제거한 뒤 정상 동작했다. 주소 `0x32` 인식과 LED 명령의 최종 실물 로그 확인은 남아 있다.
- EasyEDA 메인 회로는 TP4056→MT3608→MST-12D18G4 물리 스위치→SYS_5V 구조와 5버튼·LCD·독립 포트 2개 연결 검사를 24/24 통과했다.
- 초기 배터리 시험의 TP4056 출력 저하를 수정하고 MT3608을 5V로 조정했다. 사용자는 배터리 전원에서 메인 모듈과 포고핀 연결 시험을 모두 완료했다. v4.6은 B+의 100kΩ/100kΩ 분압을 GPIO8에서 읽어 잔량을 표시하며, 충전 상태 표시는 CHRG/STDBY 배선이 없어 아직 없다.
- EasyEDA IR 회로는 수신기와 트랜지스터 구동 IR LED를 유지하고 별도 상태 LED를 생략했다. 펌웨어 v2는 이 경로로 한 프레임 원시 펄스를 녹화·EEPROM 저장·재송신하며 실물 리모컨 검증이 남아 있다.
- EasyEDA 라디오 회로는 RDA5807M RRD-102 V2.0, ATtiny85, SMA 안테나와 스테레오 오디오 잭의 전원·통신·오디오 배선을 확인했다. RDS 추출과 수신 상태 분석 펌웨어/UI는 아직 없다.
- EasyEDA 암호 회로는 ATtiny85 PB3 ADC와 1kΩ/2.2kΩ/4.7kΩ/10kΩ/22kΩ/47kΩ 저항을 사용하는 6단 로터리 선택기다. 프로토콜 v2와 메인 Crypto Lab이 이 회로 계약을 구현한다.

## 하드웨어 기준

### 메인 보드와 화면

| 신호 | 연결 |
|---|---|
| TFT SCK | ESP32-S3 GPIO9 |
| TFT MOSI | GPIO10 |
| TFT RESET | GPIO11 |
| TFT DC/RS | GPIO12 |
| TFT CS | GND |
| TFT VCC | 5V |
| TFT GND | GND |
| TFT LED/BLK | 3.3V |
| UP/DOWN/LEFT/RIGHT/OK | GPIO4/5/6/7/15 → 버튼 → GND |

메인 보드는 ESP32-S3 N16R8 계열이고 화면은 ILI9488 480×320이다. 마지막 전원 보고는 메인 보드 USB 전원이다.

### 포고핀 모듈 포트 2개

| 포고핀 | 보안 포트 | 기타 포트 | ATtiny85 실제 핀 |
|---|---|---|---|
| 1 | 3.3V | 3.3V | 8 VCC |
| 2 | GND | GND | 4 GND |
| 3 | GPIO1 SDA | GPIO43 SDA | 5 PB0/SDA |
| 4 | GPIO2 SCL | GPIO44 SCL | 7 PB2/SCL |

- 두 포트는 독립 버스이며 각각 SDA와 SCL에 `4.7kΩ → 3.3V` 풀업 한 쌍을 사용한다.
- 보안 버스 속도는 25kHz다. 기타 버스의 속도도 펌웨어 구현 시 25kHz로 맞춘다.
- GPIO43/44는 UART0 기본 핀이므로 `Serial`과 USB CDC 설정 충돌을 확인한다.
- ATtiny85 실제 1번 RESET은 `10kΩ → 3.3V` 풀업을 사용한다.
- 실제 8번 VCC와 4번 GND 가까이에 0.1µF 디커플링 캐패시터를 권장한다.
- 저전력 ATtiny85 모듈은 실제 8번 VCC와 4번 GND 바로 옆의 0.1µF를 기본으로 사용한다. 포고 3.3V와 GND 사이에 100µF를 직접 연결하지 않는다.
- 추가 벌크 용량이 필요하면 4.7~10µF부터 시험한다. 저전력 식별 모듈에서 보유한 100µF를 꼭 써야 할 때만 `포고 3.3V → 47Ω → 모듈 VCC` 뒤에 연결해 돌입전류를 제한한다.
- 프로그래밍이 끝난 뒤 UNO의 5V/GND/D10/D11/D12/D13을 모두 제거한다. UNO 5V 신호와 ESP32 3.3V 버스를 동시에 연결하지 않는다.

## 구현된 펌웨어

### 메인 펌웨어 v4.9.0

- 2열 홈 UI, 청록색 선택 강조, 큰 상세 값, 3행 목록, 하단 조작 안내.
- 메뉴 선택 이동은 부분 갱신해 전체 화면 깜빡임을 줄인다.
- Wi-Fi 수동 탐색과 BLE 광고 탐색, 최대 6개 결과 및 상세 화면.
- Notepad/CMD Ping USB HID 교육 데모는 명시적 OK 입력에서만 실행한다.
- 0.5초마다 IR/Crypto/WiFi 주소를 확인하고 유효한 식별 패킷을 검사한다.
- 모듈이 연결되면 홈 메뉴 `Modules`가 `IR Module`, `Crypto Module` 또는 `WiFi Module`로 바뀐다.
- 연결된 모듈이 두 번 연속 응답하지 않으면 분리 시점에 따라 약 0.5~1초 안에 연결 해제로 한 번 반영한다. 한 번의 일시적 NACK에는 연결을 유지하고, 모듈이 없는 동안에는 화면 revision을 변경하지 않는다.
- GPIO8에서 100kΩ/100kΩ 분압 전압을 `analogReadMilliVolts()`로 보정 측정하고, 31개 표본의 상하 이상값을 제거한 평균과 1/8 저역 통과 필터를 적용한다.
- 단일 셀 Li-ion/LiPo 전압 곡선을 사용해 5% 단위로 변환하며 같은 후보가 3회 유지된 뒤 표시를 변경한다. 한두 번의 비정상 ADC 값으로 잔량 표시를 지우지 않는다.
- 상단 아이콘은 4구간으로 채우고 잔량에 따라 청록색·노란색·빨간색으로 표시한다. Board Info 전압은 10mV 단위로 안정화한다.
- Crypto v2 패킷의 실시간 ADC 하위 변화만 발생했을 때는 화면 revision을 올리지 않아 0.5초 주기의 전체 재렌더링과 버튼 반응 저하를 막는다.
- GPIO1은 포고핀 SDA 전용이다. 배터리 분압과 0.1µF 필터는 GPIO8에만 연결한다.
- I²C 요청은 20ms 안에 종료하며 SDA/SCL이 LOW로 고정되거나 명령 전송이 실패하면 9회 SCL 복구 클록, STOP 조건과 Wire 재초기화를 수행한다.
- I²C 복구 후 1.2초 동안 탐색을 멈춰 ATtiny85 전원과 USI 상태가 안정될 시간을 준다.
- 모듈 버스 장애가 LCD 자동 재초기화를 일으키지 않는다. 필요한 LCD 복구는 시리얼 `!` 진단 명령으로만 요청할 수 있다.

### IR 모듈

- 소스: `project/ATtiny85_IR_Module/ATtiny85_IR_Module.ino`.
- ATtiny85 내부 8MHz, TinyWireS I²C 슬레이브 주소 `0x30`, 프로토콜 v2.
- 상태 패킷: `4C 49 02 flags pulseCount` 5바이트.
- `0x10`: 최대 5초간 리모컨 입력을 기다린 뒤 한 프레임, 최대 100개 펄스를 10µs 단위로 녹화하고 EEPROM 슬롯 1에 저장한다.
- `0x11`: 저장 프레임을 PB1/S8050/IR LED의 38kHz 반송파로 재송신한다.
- `0x12`: EEPROM 저장 프레임을 삭제한다. 기존 `0x01` 활동 초기화와 `0x02` 시험 송신도 호환용으로 유지한다.
- EEPROM은 CRC와 마지막 매직 바이트 기록으로 불완전 저장을 거부하며 전원을 껐다 켜도 프레임을 복원한다.
- 메인 화면은 `Record Remote`, `Replay Saved`, `Erase Saved`, 저장 펄스 수와 오류 상태를 표시한다.
- PB3에서 KY-022 입력, PB4에서 선택 상태 LED를 처리한다.

### Crypto 모듈

- 소스: `project/ATtiny85_Crypto_Module/ATtiny85_Crypto_Module.ino`.
- ATtiny85 내부 8MHz, TinyWireS I²C 슬레이브 주소 `0x31`, 프로토콜 v2.
- 상태 패킷: `4C 43 02 flags selection adcHigh adcLow changeCount` 8바이트.
- PB3 ADC를 8회 평균하고 25ms 간격 네 번의 같은 판정으로 로터리 위치를 확정한다.
- 위치 1~6은 Caesar/Vigenère/XOR/XTEA/SPECK/LEA에 대응한다.
- `0x01`은 선택 변경 플래그와 변경 횟수를 초기화한다.
- 메인 Crypto Lab에서 8자 영문·숫자 입력, `WEAK KEY`/`KEY A`/`KEY B`, 암호문 HEX와 복원 검증을 제공한다.
- 기존 프로토콜 v1 모듈을 연결하면 과거 XTEA 자체 검사 화면으로 호환한다.

### Radio 모듈

- 최종 회로 기준은 `project/circuit-diagrams/07-radio-module.md`다.
- 메인 I²C는 ATtiny85 PB0/PB2, 라디오 DATA/CLK는 PB3/PB4에 분리 연결한다.
- RDS 원본 블록과 수신 상태는 ATtiny85가 중계하고 방송국명 조합·화면 표시는 메인 ESP32-S3가 담당한다.
- 라디오 모듈 펌웨어, 메인 프로토콜과 UI는 아직 구현 전이다.

### Wi-Fi 식별 모듈

- 소스: `project/ATtiny85_WiFi_Module/ATtiny85_WiFi_Module.ino`.
- ATtiny85 내부 8MHz, TinyWireS I²C 슬레이브 주소 `0x32`.
- 상태 패킷: `4C 57 version flags profileCount` 5바이트.
- `0x01`: PB4 상태 LED를 250ms 동안 켠다.
- 실제 AP 검색은 메인 ESP32-S3의 내장 Wi-Fi가 수행한다.

## 실제 하드웨어에서 확인된 사실

| 항목 | 상태 | 근거 |
|---|---|---|
| LCD 표시 | TESTED | 초기 흰 화면 이후 사용자가 정상 화면을 확인 |
| 5개 버튼 | TESTED | 메뉴 이동 확인. 초기 리셋처럼 보인 현상은 전체 다시 그리기였고 부분 갱신 적용 |
| ATtiny85 기본 프로그래밍 | TESTED | PB4 일반 LED 점멸 코드 동작 확인 |
| IR LED와 KY-022 기초 회로 | TESTED | 일반 LED/IR LED 교체 시험과 KY-022 내장 LED 반응 확인 |
| IR 모듈 I²C | TESTED | 2026-09-14 재시험에서 초기 `NOT FOUND` 배선 수정 후 `CONNECTED version=1 IR=IDLE events=0 TX=READY`가 장시간 반복되어 포고 3.3V/GND/GPIO1 SDA/GPIO2 SCL 통신을 확인 |
| IR 시험 송신 | TESTED | 같은 재시험에서 `t` 명령을 반복 전송해 `IR test command sent`와 `TX=TESTED` 지속 출력을 확인하고 사용자가 완전 성공으로 판정 |
| IR 학습·EEPROM 저장·재송신 v2 | SOFTWARE PASS | ATtiny85 Flash 2834/8192, RAM 298/512. 메인 UI와 호스트 테스트 통과. 실물 리모컨 녹화·전원 재인가·재송신 시험 필요 |
| IR+LCD 단계 통합 | TESTED | `ESP32_IR_LCD_Test`에서 모듈 미연결 화면 고정, 연결 상태 표시, OK/시리얼 `t` 송신을 사용자 확인 |
| 메인 펌웨어 IR 자동 인식 | TESTED | v4.7.0 LogicCube UI에 같은 포고 설정과 상태 변화 기반 렌더링을 적용했으며 USB·배터리 전원에서 사용자 성공 확인 |
| Crypto v2 소스 빌드 | SOFTWARE PASS | Flash 1348/8192, RAM 110/512. 로터리 ADC·I²C 패킷 컴파일 성공 |
| Crypto 독립 포고핀 동작 | TESTED | UNO ISP 선 제거 문제 해결 후 사용자가 포고핀 연결 시험 완료를 확인 |
| Wi-Fi ATtiny85 펌웨어와 전원 | PARTIAL | Flash 1340/8192, RAM 91/512 컴파일 성공. 실물 모듈 연결 완료. 직접 연결한 100µF 제거 후 LCD·메인 동작 정상 확인 |
| 메인 Wi-Fi 모듈 통합 | SOFTWARE PASS | 주소 0x32 자동 인식, 동적 메뉴, LED 명령, Wi-Fi Scan 진입 UI의 호스트 테스트 통과. 주소 인식과 LED 명령의 최종 실물 로그 확인 필요 |
| 배터리→TP4056→MT3608 전원 경로 | TESTED | 초기 1.7V 출력 저하를 수정하고 MT3608 5V 조정 후 배터리 메인·포고핀 시험 완료 |
| v4.8 배터리 잔량 표시 | SOFTWARE PASS | 보정 ADC·이상값 제거 평균·저역 통과 필터·5% 확정 지연·잔량별 아이콘 구현. 업로드 후 멀티미터 비교 시험 필요 |
| Crypto Lab v4.5 | SOFTWARE PASS | 6개 알고리즘 왕복, 입력·키·결과 화면, 경계·부분/전체 렌더링 동등성 통과. 실물 업로드 전 |

`Device signature = 1E 93 0B`는 정상 ATtiny85 응답이다. `00 FF 00`, `FF 00 FF`, `00 00 FF`는 업로드 성공이 아니며 ISP 배선·접촉·주변 회로 간섭을 확인한다. `-F` 강제 업로드는 사용하지 않는다.

## 소프트웨어 검증

2026-09-13 저장소 반영 후 실행한 결과:

| 검사 | 결과 |
|---|---|
| 브라우저 편집기 Node 테스트 | 28/28 통과 |
| Python 디자인/생성기 테스트 | 5/5 통과 |
| `generate_ui_theme.py --check` | 통과 |
| v4.5 C++ UI 경계·이동·부분/전체 렌더링 동등성 | 통과 |
| Caesar/Vigenère/XOR/XTEA/SPECK/LEA 암복호화 왕복 | 6/6 통과 |
| C++ 테스트의 한글 작업 경로 직접 링크 | MinGW 경로 인코딩으로 실패 |
| 같은 C++ 테스트의 ASCII 임시 경로 실행 | 통과 |

Arduino 빌드 기록과 남은 검증:

- ESP32 메인 v4.4: Arduino CLI와 ESP32 코어 3.3.8을 사용한 과거 전체 클린 빌드 통과. Flash `1,229,807 / 1,310,720` bytes, 정적 RAM `78,936 / 327,680` bytes.
- ESP32 메인 v4.5: 사용자가 COM8 업로드를 완료했고 부트로더·파티션·앱의 `Hash of data verified`와 하드 리셋까지 확인했다.
- ESP32 메인 v4.6.2: 사용자가 업로드하고 Crypto 핫플러그를 시험했다. I²C 복구와 모듈 재인식 뒤에도 버튼 로그는 계속 출력됐으나 LCD 화면만 멈췄다.
- ESP32 메인 v4.6.3: 사용자가 업로드해 LCD 재초기화 로그를 확인했다. 화면 복구는 실행됐지만 I²C 복구가 반복됐다.
- ESP32 메인 v4.6.4: 복구 후 탐색 대기와 화면 복구 제한을 적용했지만 사용자가 핫플러그 화면 정지를 다시 확인했다.
- ESP32 메인 v4.7.0: IR+LCD 단계 시험에서 확인한 상태 변화 기반 렌더링과 포고 설정을 메인 UI에 이식하고 사용자가 성공을 확인했다.
- ESP32 메인 v4.9.0: Arduino CLI 전체 빌드 통과. Flash `1,240,483 / 1,310,720` bytes(94%), RAM `82,616 / 327,680` bytes(25%).
- ATtiny85 IR v2: Flash `2,834 / 8,192` bytes(34%), RAM `298 / 512` bytes(58%). 원시 펄스 100개와 EEPROM 저장 포함.
- ATtiny85 Crypto v2: Flash `1,348 / 8,192` bytes, RAM `110 / 512` bytes로 중간 컴파일 확인. 최종 리비전 업로드와 실물 로터리 시험은 사용자 수행 예정이다.
- ATtiny85 Wi-Fi: Flash `1,340 / 8,192` bytes, RAM `91 / 512` bytes, 컴파일 성공.
- 실제 바이너리와 HEX의 위치·크기·SHA-256은 `project/output/module-integration/verification.json`에 기록한다.
- 생성 바이너리와 로컬 빌드 캐시는 저장소에 넣지 않고 소스와 해시만 기록한다.
- IR 자동 인식, 시험 송신, LCD 통합과 배터리·포고핀 전원 경로는 사용자가 실물에서 확인했다. v4.7.0은 USB 및 배터리 구동에 성공했으며 자동 LCD 재초기화를 제거하고 모듈 상태 변화에만 화면을 갱신한다.

브라우저 미리보기는 v4.1 기본 화면 계약의 1~2단계 구현이다. 최신 C++ 호스트 렌더러는 v4.5 IR/Crypto/WiFi 화면과 Crypto Lab PNG를 만들지만, 브라우저 편집기의 모듈 상태 모델은 아직 최신 모듈 화면으로 확장되지 않았다.

## 주요 파일

| 경로 | 역할 |
|---|---|
| `project/LogicCube_main/` | 최신 ESP32-S3 v4.9.0 메인 펌웨어와 `crypto_engine.h` |
| `project/ATtiny85_IR_Module/` | IR 모듈 펌웨어 |
| `project/ATtiny85_Crypto_Module/` | Crypto 모듈 펌웨어 |
| `project/ATtiny85_WiFi_Module/` | Wi-Fi 식별 모듈 펌웨어 |
| `project/circuit-diagrams/` | 독립 포고 포트 2개, IR·Crypto 모듈, UNO ISP 회로도 전용 폴더 |
| `project/easyeda/MainModule.eprj2` | 2026-09-11 최신 EasyEDA Pro 메인 회로도 원본 |
| `project/ESP32_IR_Module_Test/` | IR 포고핀 단독 검사 펌웨어 |
| `project/ESP32_IR_LCD_Test/` | IR 포고핀과 ILI9488 단계 통합 검사 펌웨어 |
| `project/ATtiny85_Upload_Test/` | ATtiny85 PB4 점멸 프로그래밍 검사 |
| `project/ATtiny85_IR_Receiver_Test/` | KY-022 입력 기초 검사 |
| `project/Arduino_UNO_IR_Transmitter_Test/` | UNO IR 송신 기초 검사 |
| `project/libraries/TinyWireS/` | ATtiny85 I²C 슬레이브 라이브러리 |
| `project/docs/ir-module-programming.md` | IR 모듈 프로그래밍·실행 순서 |
| `project/docs/crypto-module-programming.md` | Crypto 모듈 프로그래밍·배선·시험 |
| `project/design/ir-module-pogo-schematic.svg` | IR 포고핀 회로도 원본 |
| `project/output/ui-redesign/modules-*.png` | 최신 모듈 UI PC 렌더링 |
| `PROJECT_HISTORY_KO.md` | 전체 개발 및 진단 이력 |

## 다음 작업

1. ATtiny85 IR v2와 메인 v4.9.0을 업로드해 일반 리모컨 한 버튼을 녹화하고, 전원을 껐다 켠 뒤 저장 상태와 실제 기기 재송신을 확인한다.
2. GPIO8 표시 전압을 멀티미터와 비교해 분압 오차를 보정하고, TP4056 CHRG/STDBY 배선을 확정한 뒤 충전 상태 UI를 추가한다.
3. GPIO43/44에 `TwoWire(1)` 두 번째 I²C 버스를 구현하고 검색·명령 전송이 검출된 포트를 사용하도록 수정한다.
4. USB CDC/UART0 설정에서 GPIO43/44와 `Serial` 충돌 여부를 실물 확인한다.
5. 두 커넥터의 실제 피치와 EasyEDA 풋프린트를 대조한다.
6. 100µF를 제거한 Wi-Fi 식별 모듈을 포고핀에 연결해 `WiFi Module` 자동 인식과 LED 점멸 로그를 최종 확인한다.
7. Flipper Zero처럼 알려진 IR 프로토콜은 parsed로 저장하고 실패 시 RAW로 전환하는 방식, 반송파·듀티 저장과 RAW 버퍼 확장을 검토한다.
8. 라디오 모듈의 주파수 제어, RDS 블록 중계, 수신 상태 분석과 메인 UI를 구현한다.
9. 브라우저 편집기 3단계 JSON 입출력·임시 저장·실행 취소/다시 실행을 구현한다.
10. 편집기 상태 모델과 픽셀 비교를 최신 모듈 화면까지 확장한다.
