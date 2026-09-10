# Wi-Fi 식별 서브 모듈 회로도

펌웨어는 `project/ATtiny85_WiFi_Module/ATtiny85_WiFi_Module.ino`, I²C 주소는 `0x32`, 식별자는 `LW`다. 실제 무선 통신은 LogicCube 메인보드의 ESP32-S3가 수행하며, 이 모듈은 Wi-Fi 전용 기능을 식별하고 활성화하기 위한 저전력 ID 모듈이다.

## 전체 연결

```text
포고 1 / 3.3V ─────┬────────────── ATtiny85 8번 VCC
                   ├──[10kΩ]────── ATtiny85 1번 RESET
                   ├──(+) 100µF (-)──────── GND
                   └────── 0.1µF ────────── GND

포고 2 / GND  ─────┬────────────── ATtiny85 4번 GND
                   └────────────── 표시 LED GND

포고 3 / SDA  ──────────────────── ATtiny85 5번 PB0/SDA
포고 4 / SCL  ──────────────────── ATtiny85 7번 PB2/SCL

ATtiny85 3번 PB4 ──[330Ω]── 표시 LED 긴 다리(+)
표시 LED 짧은 다리(-) ──────────── GND

ATtiny85 2번 PB3 ── 연결 없음
ATtiny85 6번 PB1 ── 연결 없음
```

`0.1µF`는 ATtiny85 실제 8번과 4번에 최대한 가깝게 둔다. `100µF` 전해 캐패시터는 포고 전원 입구에 두며 `+`를 3.3V, 줄무늬가 표시된 `-`를 GND에 연결한다.

## 핀별 연결

| ATtiny85 실제 핀 | 기능 | 연결 |
| --- | --- | --- |
| 1 | RESET/PB5 | `10kΩ → 3.3V` |
| 2 | PB3 | 연결 없음 |
| 3 | PB4 | `330Ω → 표시 LED 긴 다리`, 짧은 다리 → GND |
| 4 | GND | 포고 2번 GND |
| 5 | PB0/SDA | 포고 3번 SDA |
| 6 | PB1 | 연결 없음 |
| 7 | PB2/SCL | 포고 4번 SCL |
| 8 | VCC | 포고 1번 3.3V |

메인보드 GPIO1/SDA와 GPIO2/SCL의 4.7kΩ 풀업 두 개는 기존 공통 포고 버스 회로를 그대로 사용한다.

## 프로토콜

```text
I²C 주소: 0x32
응답: 4C 57 01 01 00
      L  W  v1 READY profile-count
명령 0x01: 상태 LED를 250ms 동안 켬
```

현재 ATtiny85 펌웨어는 준비됐지만 ESP32-S3 메인 펌웨어의 `0x32` 자동 인식과 Wi-Fi 모듈 전용 UI는 아직 추가되지 않았다.

