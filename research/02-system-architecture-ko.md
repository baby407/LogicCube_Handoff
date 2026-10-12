# 시스템 설계와 현재 연결

근거: `project/LogicCube_main/hardware_config.h`, `LogicCube_main.ino`, `ui_screens.h`, `project/LogicCube_PCB/design_draft/`. 현재 소스 해시는 `validation/source-snapshot.json`에 고정한다.

## 역할과 연결

ESP32-S3는 메인 상태 관리, 5개 버튼, LCD 직접 SPI 드라이버, Crypto 계산, 모듈 명령, BLE/내장 Wi-Fi, USB HID 교육 데모를 담당한다. IR/암호/기존 Wi-Fi 식별 모듈은 ATtiny85를 사용한다. C5는 자신의 RF와 네트워크 서비스를 실행하고 메인은 제어/표시한다. 두 포트는 독립 I²C 컨트롤러이며 같은 주소의 모듈을 포트별로 구분한다.

| 영역 | 현재 계약 |
|---|---|
| 메인 | ESP32-S3 개발보드, 사용자 확인 N16R8 구성(Flash 16MB/PSRAM 8MB); 빌드 파티션 크기와 구분 |
| 화면 | ILI9488, 가로 480×320, GPIO9 SCK/10 MOSI/11 RST/12 DC, CS GND, VCC 5V, LED 3.3V |
| 버튼 | UP=4, DOWN=5, LEFT/BACK=6, RIGHT=7, OK=15; 버튼→GND, 내부 풀업 |
| 왼쪽 포트 | 3.3V/GND/GPIO1 SDA/GPIO2 SCL |
| 오른쪽 포트 | 3.3V/GND/GPIO42 SDA/GPIO41 SCL; 이전 GPIO43/44와 구분 |
| I²C | 25kHz, 각 버스 SDA/SCL에 4.7kΩ 풀업, 요청 타임아웃 20ms |
| 배터리 ADC | GPIO8; B+→100kΩ→ADC→100kΩ→시스템 GND, ADC→100nF→GND |

개발보드 전체 치수는 사용자 제품 그림에서 62.8×27.8mm, LCD는 56×89mm이다. ESP 헤더 열 간격과 LCD 14핀 순서/고정 구멍은 실측 확정 전이다. 제품 그림은 계측 증거가 아니다.

## 전원 구조

1셀 배터리 B+/B−는 보호형 TP4056 B+/B−에 연결하고, TP4056 OUT+/OUT−가 MT3608 IN+/IN−를 공급한다. 승압 출력은 5V로 조정하며 출력 양극을 물리 스위치로 끊어 시스템 5V에 공급한다. ESP 개발보드의 3.3V를 저전력 모듈 인터페이스에 사용한다.

**B−와 OUT−를 같은 점으로 취급하지 않는다.** 보호형 TP4056에서 음극 보호 스위치가 개입할 수 있다. 과거 `08-battery-gauge.md`의 공통 B− 지시는 역사적 기록이며 현재 PCB 재현 지시로 사용하지 않는다. B+를 시스템 GND 기준으로 읽는 방식의 보호 차단 시 우회 경로 및 USB/승압 전원 병행 시 역급전은 PCB 전원 설계 검토 항목이다. 최신 배터리 코드가 있다고 충전/보호 동작이 자동 입증되는 것은 아니다.

## 인식·화면 갱신

식별 패킷의 magic/version/type을 확인하고 모듈 슬롯 상태를 바꾼다. 일반 탐색 주기는 500ms, 연속 두 번 실패 시 제거하므로 소스상 일반 분리 반영은 약 0.5~1.0초이다. C5 RF 시작 대기·명령 전송·복구 시 지연은 이 수치에 포함되지 않으므로 실제 최악 지연은 측정해야 한다.

모듈 상태 revision과 화면 redraw를 연결해 상태 변화 시 갱신하며, 선택 이동은 변경된 영역 위주로 그린다. I²C 오류 복구에서 LCD 초기화를 자동 호출하지 않는 구조로 바뀌었다. `!` 수동 복구와 디바운스/복구 타이머는 유지한다. 오른쪽 버스에는 왼쪽 버스와 같은 복구 정책이 모두 적용된다고 가정하지 말고 실제 코드별로 평가한다.

구조 그림: [figures/system-architecture.svg](figures/system-architecture.svg), [figures/system-architecture.mmd](figures/system-architecture.mmd).
