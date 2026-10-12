# 2026-10-12 논문 자료집 갱신

이 폴더는 기존 EasyEDA 역사적 회로를 보존한다. 오른쪽 포트 GPIO43/44는 현재 펌웨어 GPIO42/41과 다르다. 최신 KiCad **미배선 초안**은 [../LogicCube_PCB/design_draft/](../LogicCube_PCB/design_draft/)에 있다. 두 원본을 모두 제조 완료 설계로 취급하지 않는다.

---

# EasyEDA Pro 원본

`MainModule.eprj2`는 2026-09-11 저장된 LogicCube 메인 회로도 원본이다. 다른 PC에서는 EasyEDA Pro에서 이 파일을 열어 작업하고, 작업을 마친 뒤 같은 파일을 저장소에 다시 복사해 커밋한다.

현재 하드웨어 기준:

- TP4056 → MT3608 → MST-12D18G4 물리 스위치 → SYS_5V
- ILI9488: GPIO9/10/11/12, CS=GND
- 버튼: GPIO4/5/6/7/15
- 보안 포트: 3.3V/GND/GPIO1 SDA/GPIO2 SCL
- 기타 포트: 3.3V/GND/GPIO43 SDA/GPIO44 SCL
- 각 독립 I²C 버스에 4.7kΩ 풀업 한 쌍

GPIO43/44 두 번째 버스는 회로에만 반영됐으며 메인 펌웨어의 `TwoWire(1)` 구현은 후속 작업이다.
