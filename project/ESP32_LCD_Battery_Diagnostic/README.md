# LogicCube LCD・배터리 진단 스케치

원래 `LogicCube_main`은 수정하지 않았다. 이 별도 스케치를 업로드하면 기기에서 실행되는 앱은 일시적으로 진단 앱으로 바뀐다. 진단 후 원래 메인을 다시 업로드한다.

UART진단 추가본 컴파일/링크 확인 완료: Arduino-ESP32 3.3.12, Flash315,132바이트, 전역RAM23,176바이트. COM8로 업로드하고 flash hash를 검증했다. 사용자가USB전원에서3색막대와UPTIME정상표시를 확인했다. UART에서14회 heartbeat,단조증가 uptime,1MHz/8MHz재초기화후두속도의heartbeat를 확인했다. 배터리단독에서는 흰 화면이 재현되었다. OK를 누르면 1MHz에서 제목과 RGB 막대가 잠시 표시되지만 다시 흰 화면이 된다. 해당 구간의 펌웨어 실행은 확인되었고, 화면 소실 이후 MCU 실행 여부 및 원인은 아직 확인되지 않았다. 검사 옵션/해시는 `build-verification.json`, 로그는 `../output/lcd-battery-diagnostic/` 참고. CLI의 한글 출력폴더 링크 오류는 영문 빌드폴더로 바꿔 해결했다.

## 목적

OTG 충전기에서는 LCD가 나오지만 배터리에서는 흰 화면인 문제를 분리한다. 기존 8MHz SPI・0xE8 방향・ILI9488 초기화 함수와 폰트를 그대로 사용하고 Wi-Fi/BLE/I²C/USB HID/Preferences를 제외했다. USB CDC 연결이나 시리얼 수신을 기다리는 코드는 없다. 부팅 초기에 LCD RST를 LOW로 유지하므로, 메인과의 결과 차이에는 부하 감소 외에 리셋 타이밍 차이도 포함된다.

## 배선 및 업로드

- LCD SCK GPIO9, MOSI GPIO10, RST GPIO11, DC GPIO12, CS GND.
- LCD VCC5V, LED/BL3.3V, GND공통. 기존 배선을 변경하지 않는다.
- 포고핀 모듈 모두 분리. 배터리 스위치OFF. 데이터 케이블로 ESP32-S3 TTL 포트에 연결해 업로드한다.
- 보드 ESP32S3 Dev Module. Flash16MB・PSRAM OPI는 실제 N16R8 보드 기준. 부트/파티션 관련 설정은 원래 보드와 맞춘다. 이 진단에는 CDC/HID가 필요 없으므로 USB CDC On Boot Disabled를 사용해도 된다.
- 업로드 후 USB단독에서 빨강/초록/파랑3색 막대와 1초마다 증가하는 UPTIME을 확인한다.
- USB를 모두 분리하고 배터리 스위치를ON한다. 두 전원을 동시에 공급하지 않는다.

## 버튼과 판정

- 기본SPI는 메인과 같은8MHz.
- OK: LCD를 하드웨어 리셋하고1MHz로 재초기화.
- LEFT: LCD를 하드웨어 리셋하고8MHz로 재초기화.
- TTL UART0 로그는115200baud. `r`은1MHz, `f`는8MHz 재초기화. UART연결/입력을 기다리지 않는다. `draw commands complete`는 SPI그리기명령 실행완료이며 실제패널 표시확인/신호 readback은 아니다.
- 버튼은 진단 모드에서 한 번씩 누른다. 모듈/무선 기능은 실행하지 않는다.

| 관찰 | 해석 |
|---|---|
| USB/배터리에서 모두 화면과UPTIME 정상 | 배터리의 가벼운LCD구성 동작 확인. 메인 workload 또는 초기화순서와 전원 transient를 추가 비교해야 함. 배터리전원 완전정상 판정 아님 |
| 배터리 기본8MHz 실패, OK1MHz에서 회복 | 재초기화 시점 또는 SPI신호 여유 문제 가능. LEFT8MHz 재시험으로 속도 효과와 재시도 효과를 추가 분리 |
| 배터리에서 두 속도 모두 계속 흰 화면 | 펌웨어 실행/부팅과 전원/패널 경로 문제 미해결. 전압파형/실행 로그가 다음 근거 |
| USB에서도 화면 실패 | 업로드대상・기존배선・보드설정 확인. 배터리 비교결과로 쓰지 않음 |

RESET 숫자는 ESP32 reset reason enum의 값이며 단독으로 원인 확정하지 않는다. UPTIME이 반복해서 초기화되면 재부팅 가능성을 기록한다. 화면이 흰 상태에서는 ESP32가 실행 중인지 이 화면만으로 판단할 수 없다.

`tools/prepare_lcd_battery_diagnostic.py`는 메인의 드라이버를 다시 복사한다. 코드 변경 후에는 새로 빌드해야 한다. 컴파일 검사와 실제 업로드/실물시험은 별개다.
