# 2026-10-12 논문 자료집 갱신

최신 연결은 [10-current-main-and-c5.md](10-current-main-and-c5.md)를 사용한다. 오른쪽 포트 SDA=GPIO42/SCL=GPIO41이다. 기존 GPIO43/44 넷리스트/EasyEDA는 과거 설계이다. GPS는 최신 메인에서 지원하지 않는 역사적 시험이다. 아래 “실제 제작 회로”에는 설계만 된 Radio 등도 있으므로 실물 검증으로 일반화하지 않는다.

---

# LogicCube 회로도 모음

2026-11-05 추가: [11-ble-module.md](11-ble-module.md) — ESP32-C3-DevKitM-1, 외부 LED 없는 BLE 모듈 기본 배선도. SDA=GPIO4/SCL=GPIO5, 주소0x33 펌웨어와 일반/데모 메인 처리를2026-11-07 추가했다. 컴파일/호스트 검증과 실물 검증은 별개이며, 전원OFF 연결부터 시험한다.

LogicCube의 실제 제작 회로만 모아 둔 폴더다. 모든 핀 번호는 IC 위의 홈 또는 점을 위로 놓고 본 **ATtiny85 실제 핀 번호**를 기준으로 한다.

## 문서 목록

| 문서 | 내용 |
| --- | --- |
| [00-common-pogo-bus.md](00-common-pogo-bus.md) | 두 독립 4핀 포고 포트와 공통 모듈 접점 규격 |
| [01-ir-module.md](01-ir-module.md) | ATtiny85, KY-022, S8050과 IR LED로 구성한 수신·송신 모듈 |
| [02-crypto-module.md](02-crypto-module.md) | ATtiny85와 6단 로터리 저항 사다리로 구성한 암호 알고리즘 선택 모듈 |
| [03-attiny85-programming.md](03-attiny85-programming.md) | Arduino UNO를 ISP로 사용하는 공통 프로그래밍 회로 |
| [04-main-module-physical-switch.md](04-main-module-physical-switch.md) | LTC2954/AO3401/BACK 전원 회로를 제거한 메인 모듈 물리 스위치 배선 |
| [05-main-module-wiring-guide-ko.md](05-main-module-wiring-guide-ko.md) | 넷리스트를 읽지 않아도 따라 할 수 있는 한국어 그림·단계별 메인 배선 안내 |
| [Netlist_Schematic1_Main_Physical_Switch_2026-09-10.tel](Netlist_Schematic1_Main_Physical_Switch_2026-09-10.tel) | 2026-09-10 단일 포트 물리 스위치 메인 넷리스트 이전본 |
| [06-wifi-identity-module.md](06-wifi-identity-module.md) | ESP32-S3의 Wi-Fi 기능을 활성화하는 ATtiny85 식별 모듈 회로 |
| [07-radio-module.md](07-radio-module.md) | RDA5807M, ATtiny85, 안테나와 오디오 잭으로 구성한 FM/RDS 수신 모듈 |
| [08-battery-gauge.md](08-battery-gauge.md) | 배터리 B+를 GPIO8에서 안전하게 측정하는 100kΩ/100kΩ 분압 회로 |
| [09-gps-uart-module.md](09-gps-uart-module.md) | GY-GPS6MV2를 GPIO1/2 UART 모듈 포트에 연결하는 회로 |
| [Netlist_Schematic1_Main_Two_Port_Physical_Switch_2026-09-11.tel](Netlist_Schematic1_Main_Two_Port_Physical_Switch_2026-09-11.tel) | 물리 전원 스위치와 독립 4핀 포트 2개가 반영된 최신 메인 넷리스트 |
| [MainModule.eprj2](../easyeda/MainModule.eprj2) | 2026-09-11 EasyEDA Pro 메인 회로도 원본 |

## 공통 규칙

- 완성된 모듈의 동작 전압은 `3.3V`다.
- 포고 접점 순서는 `1: 3.3V`, `2: GND`, `3: SDA`, `4: SCL`로 고정한다.
- 보안 포트 GPIO1/2와 기타 포트 GPIO43/44는 독립 I²C 버스이며 각 버스에 `4.7kΩ` 풀업 한 쌍을 둔다.
- ATtiny85 RESET에는 모듈마다 `10kΩ` 풀업을 둔다.
- ATtiny85 VCC와 GND 바로 옆에 `0.1µF(100nF)` 세라믹 캐패시터를 둔다.
- ATtiny85 모듈은 IC 바로 옆에 0.1µF를 사용한다. 포고 3.3V에 100µF를 직접 병렬 연결하면 핫플러그 돌입전류 문제가 생길 수 있으므로 모듈별 문서를 따른다.
- UNO ISP의 5V와 LogicCube 포고 버스의 3.3V를 동시에 공급하지 않는다.
- S8050 등 트랜지스터의 실제 핀 배열은 구매한 부품의 데이터시트를 우선한다.

## ATtiny85 실제 핀 방향

```text
           홈/점
        +---U---+
RESET  1|       |8  VCC
PB3    2|       |7  PB2 / SCL / SCK
PB4    3|       |6  PB1 / MISO
GND    4|       |5  PB0 / SDA / MOSI
        +-------+
```

이 배치는 칩을 위에서 내려다본 모습이다. 핀 번호는 반시계 방향으로 증가한다.

