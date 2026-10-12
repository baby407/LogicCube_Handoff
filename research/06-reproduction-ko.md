# 재현 절차

## 버전 고정

Git 커밋과 `CURRENT_MANIFEST.json`, `research/validation/source-snapshot.json`의 해시를 함께 기록한다. 이 자료집의 최신 메인/C5 헤더는 저장소 `project/`에 있다. ATtiny85 라이브러리는 포함된 TinyWireS 원본과 MIT 라이선스를 사용한다. 설치 SDK 전체와 빌드 캐시는 저장하지 않았다.

## PC 검사

저장소 루트 기준이다. Python/Pillow, Node, 선택적으로 호스트 C++ 컴파일러와 KiCad10이 필요하다.

```text
cd project
python -m unittest discover -s tests -p "test_*.py"
python tools/generate_ui_theme.py --check
python tools/export_preview_assets.py --check
cd preview-editor
node --test --test-isolation=none tests/*.test.mjs
```

기존 `npm test`도 같은 Node 검사를 실행한다. 결과 fixture의 보드 실행을 모의하지 않으므로 최신 펌웨어 검증과 구분한다. C++ `tools/test_ui.py`는 최신 UI와 harness 일치 여부를 확인한 뒤 실행해야 한다. 빌드 캐시 기반 `build_ui_cached.py`는 과거 코어3.3.8 및 원래 경로 의존이 있어 최신 clean build 절차가 아니다.

자료집 검증은 저장소 루트에서 `python research/tools/verify_archive.py`. KiCad는 다음처럼 검사한다.

```text
kicad-cli sch erc --output research/validation/kicad-erc.txt project/LogicCube_PCB/design_draft/LogicCube_Main_Carrier_DRAFT.kicad_sch
kicad-cli pcb drc --output research/validation/kicad-drc.txt project/LogicCube_PCB/design_draft/LogicCube_Main_Carrier_DRAFT.kicad_pcb
```

## 펌웨어 빌드/업로드

- S3: `project/LogicCube_main/LogicCube_main.ino`와 모든 같은 폴더 헤더. 현재 기능 문서는 Arduino-ESP32 **3.3.12** 기준. N16R8 설정과 실제 파티션을 기록한다. USB-TTL 로그는 `USB CDC On Boot=Disabled`, baud115200. 오른쪽 버스는 GPIO42/41이므로 UART0 43/44를 포고핀에 사용하지 않는다.
- C5: `project/ESP32_C5_WiFi_Module/ESP32_C5_WiFi_Module.ino`와 같은 폴더 헤더. `ESP32C5 Dev Module`, 코어3.3.12, USB CDC disabled, slave v1 API. 실제 핀 SDA0/SCL1, 0x32. 최신 문서의 v14/프로토콜v6 조합 사용.
- ATtiny85: 내부8MHz, TinyWireS. UNO에 ArduinoISP를 먼저 넣고 대상 ATtiny85를 `Arduino as ISP`/`Upload Using Programmer`로 기록한다. ISP는 UNO D10→실제1 RESET, D11→5 MOSI, D12→6 MISO, D13→7 SCK. 운영 포고와 ISP 전원/신호를 동시에 공급하지 않는다.
- `Serial not declared` 및 AVR Wire.begin 인수 오류는 ESP 스케치를 AVR 대상으로 빌드했는지 확인한다. COM busy/not exist는 컴파일과 별개이다. 올바른 signature는 `1E 93 0B`.

최신 v5.4.0/C5v14의 최종 FQBN 전체 옵션, flash/RAM 사용량, 업로드 검증과 실물 기능 결과는 추후 실험 때 기록한다. 이번 자료집은 보드 재업로드를 수행하지 않았다.

## 단계별 실물 확인

전원 단독→S3/LCD/버튼→각 모듈 단독 진단→메인 카드→양쪽 포트→배터리→핫플러그 순서로 시험한다. IR은 LED 상태/명령 응답과 수신 대상 실제 동작을 구분한다. C5는 명령 전송 메시지뿐 아니라 AP 발견·접속자 증가/HTTP 응답/송수신 상대 로그까지 모은다. 결과는 `tables/experiment-template.csv`의 조건·버전·반복·로그와 연결한다.
