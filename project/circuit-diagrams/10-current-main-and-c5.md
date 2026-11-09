# 2026-11-09 추가 확인

기존 핀 계약을 유지한다. 배터리 LCD 자동 진단에서 **기존 GND선 유지 + ESP32 GND–LCD GND 짧은 직접 연결선 추가** 후 사용자 통과 보고가 있었다. 이는 보호형TP4056 B−/OUT− 직접 연결을 뜻하지 않는다. 모든 부하·핫플러그나 PCB 배치 검증은 아니다.

C3 BLE는 [11-ble-module.md](11-ble-module.md)와 주소0x33 펌웨어를 따른다. 자세한 증거와 남은 시험은 [최신 갱신 기록](../../UPDATES_2026_11_09_KO.md)을 따른다.

---

# 2026-10-12 현재 메인/모듈 연결 계약

실제 최신 코드(`LogicCube_main/hardware_config.h`)와 KiCad 초안을 기준으로 한다. 회로 명세와 모든 실물 조합의 검증은 별개이다.

```text
1셀 배터리 B+ / B− → 보호형 TP4056 B+ / B−
TP4056 OUT+ / OUT− → MT3608 IN+ / IN−
MT3608 OUT+ (5V 조정) → 물리 스위치 → SYS5V → ESP32 5V / LCD VCC
MT3608 OUT− / TP4056 OUT− → 시스템 GND
ESP32 3V3 → 저전력 모듈 포고 전원 / LCD LED

LCD: SCK9, MOSI10, RESET11, DC12, CS GND, VCC5V, LED3V3
버튼: UP4 / DOWN5 / LEFT6 / RIGHT7 / OK15 → 각각 버튼 → GND
배터리 측정: B+ → 100kΩ → GPIO8 → 100kΩ → 시스템GND
GPIO8 → 0.1µF → 시스템GND

포고            왼쪽                 오른쪽
1               3.3V                 3.3V
2               GND                  GND
3               GPIO1 SDA            GPIO42 SDA
4               GPIO2 SCL            GPIO41 SCL
각 포트 SDA/SCL → 각각4.7kΩ → 3.3V; I²C25kHz
UART0 GPIO43/44는 USB-TTL용으로 남긴다.

ATtiny85: 포고1→실제8 VCC, 포고2→4 GND,
          포고3→5 PB0 SDA, 포고4→7 PB2 SCL,
          RESET실제1→10kΩ→3.3V, VCC-GND→0.1µF

C5: 포고SDA→GPIO0, 포고SCL→GPIO1, 공통GND
    3.3V전원 공급 경로/전류 용량/핫플러그는 실제 C5 개발보드별로 확인
```

C5 소프트스타트 제안 도면은 `research/figures/c5-hotplug-power-existing.png`이다. TPS22918 VIN/ON을 포고3.3V에, VOUT을 C5 3V3에 연결하고 CT 및 EN RC를 추가한 **실물 미검증 설계안**이며 메인 KiCad 초안에 통합하지 않았다. C5를 ATtiny85와 같은 저전력 부하라고 가정하지 않는다.

보호형 TP4056 B−와 OUT−를 직접 공통화하지 않는다. 배터리측정/보호차단/USB동시전원 경로는 PCB에서 추가 검토한다. 이 문서는 보호회로/충전중표시/고전류 C5 전원을 검증했다고 보증하지 않는다. 현재 최종 PCB는 제조 전 미배선 초안이다.

IR 상세는 [01-ir-module.md](01-ir-module.md), 암호선택기는 [02-crypto-module.md](02-crypto-module.md). GPS UART 회로는 과거 실험이고 최신 메인에는 GPS기능이 없다.
