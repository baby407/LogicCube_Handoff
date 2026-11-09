# LogicCube 외부 BLE 모듈 업로드

대상: 사용자가 확인한 **ESP32-C3-DevKitM-1**, SDA=GPIO4, SCL=GPIO5, 외부 LED 없음. 펌웨어는 Arduino-ESP32 **3.3.12**의 기본 Wire/BLE 라이브러리를 사용한다. 별도 BLE 라이브러리 설치는 필요하지 않다.

## 1. BLE 모듈(C3)에 넣을 파일

`ESP32_C3_BLE_Module.ino`를 열고 같은 폴더의 `ble_module_protocol.h`를 함께 유지한다.

- 보드: **ESP32C3 Dev Module**
- USB CDC On Boot: **Disabled** — DevKitM-1의 USB-UART 경로 사용
- Flash Size: **4MB**
- 업로드 속도: **115200**
- 포트: 이 C3를 USB로 연결했을 때 나타나는 COM 포트
- 업로드: 일반 **업로드(→)**. UNO/Arduino as ISP는 사용하지 않는다.

업로드 중에는 포고핀 4개를 모두 메인에서 분리하고, C3의 USB 케이블만 연결한다.

업로드 후 시리얼 모니터를 115200으로 열면 다음 정보를 출력한다.

```text
LogicCube ESP32-C3 BLE module v1 / SDA=GPIO4 SCL=GPIO5
[BLE-MODULE] ... i2c=READY address=0x33 ...
```

`?`는 상태, `s`는 C3 단독 BLE 검색, `c`는 저장 결과 초기화다. 검색은 약 4초이며 첫 BLE 초기화에는 추가 시간이 걸릴 수 있다. 검색 결과의 이름·주소·RSSI는 시리얼에도 출력된다. 이후에도 I²C 식별 응답을 유지한다.

## 2. 메인(S3)에 넣을 파일

`../LogicCube_main/LogicCube_main.ino`의 **v5.5.0 External BLE** 버전을 메인 ESP32-S3에 업로드한다. 이전 버전은 주소 0x33을 탐색하지 않는다.

- 보드: **ESP32S3 Dev Module**
- USB Mode: **USB-OTG (TinyUSB)** — 기존 HID 지원 유지
- USB CDC On Boot: **Disabled** — 기존 TTL 포트로 로그 확인
- Flash Size: **16MB**, PSRAM: **OPI PSRAM** — 현재 N16R8 기준
- 업로드 속도: **115200**, 포트는 메인 TTL의 COM 포트
- LCD 핀·방향·8MHz, 버튼, 배터리 ADC, 기존 IR/Crypto/WiFi 기능은 유지한다.

이전 배터리/LCD 시험에서 통과한 짧은 **ESP32 GND–LCD GND 연결선**을 유지한다. 첫 BLE 시험은 메인 전원을 끈 상태에서 모듈을 연결하고 전원을 켠다.

## 3. 포고핀 연결과 기능 시험

| 접점 | C3 | 메인 왼쪽 | 메인 오른쪽 |
|---|---|---|---|
| 3.3V | 3V3 | 3.3V | 3.3V |
| GND | GND | GND | GND |
| SDA | 100Ω → GPIO4 | GPIO1 | GPIO42 |
| SCL | 100Ω → GPIO5 | GPIO2 | GPIO41 |

1. 두 보드 업로드 후 C3 USB를 뺀다. 메인 OFF → 포고 연결 → 메인 ON.
2. 왼쪽 또는 오른쪽 카드에 **BLE Module**이 표시되는지 확인한다.
3. 카드를 열고 **Start BLE Scan → OK**. 메인은 검색 중 버튼 처리를 계속하며, 결과 화면 제목은 **C3 BLE Scan**이다.
4. 결과는 최대 20개를 RSSI가 강한 순서로 보관한다. UP/DOWN 선택, RIGHT 상세(이름·주소·RSSI), LEFT 복귀, OK 재검색.
5. **View BLE Results**는 C3 RAM에 남은 마지막 검색 결과를 다시 가져온다. 전원을 끄면 결과가 사라진다.
6. 홈의 기존 BLE Scan도 C3가 연결돼 있으면 외부 모듈을 우선 사용한다. 연결된 C3가 없으면 기존 S3 자체 검색을 사용하며 제목으로 검색 출처를 구분한다.

BLE 광고/검색 응답을 내보내는 주변 장치가 검색 대상이다. 이름이 없는 장치는 `<no name>`으로 표시한다. 이 버전의 기능은 주변 장치 검색과 정보 표시다.

## 프로토콜과 검증 범위

- 주소 **0x33**, 식별 `4C 42`, 버전 1, 32바이트 응답, 25kHz.
- 상태/결과 패킷 및 장치 레코드에 CRC16-CCITT. 검색 세대·레코드·조각 번호를 확인해 오래된 결과의 혼합을 막는다.
- 메인은 비동기 상태 폴링과 결과 전송을 사용한다. 연결 해제·전송 오류·25초 타임아웃은 검색 오류로 처리한다.
- 양쪽 스케치의 `ble_module_protocol.h`는 동일하게 유지해야 한다.
- 컴파일/호스트 테스트와 실물 검증은 별개다. 최신 결과는 `../output/ble-module/build-verification.json` 참고. 실제 C3 업로드·포고 통신·검색·전원 안정성은 실물 시험이 필요하다.

API 근거: [Espressif Wire slave 문서](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/i2c.html), [Espressif BLE Scan 예제(3.3.12)](https://github.com/espressif/arduino-esp32/blob/3.3.12/libraries/BLE/examples/Scan/Scan.ino). 실제 코드는 설치된 3.3.12 헤더와 대조했다.

2026-11-07 검증: C3 컴파일 Flash 649,525바이트(49%), RAM 20,140바이트. S3 컴파일 Flash 1,277,431바이트(97%), RAM 90,808바이트. 실제 펌웨어 렌더러와 메인 전송/식별 코드를 사용하는 호스트 시험 통과. 업로드와 실물 포고핀/BLE 시험은 미수행.
