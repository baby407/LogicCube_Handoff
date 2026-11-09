# 2026-11-09 최신 갱신 — LCD GND 진단 및 외부 BLE

일반 메인은 **v5.5.0 External BLE**, 데모는 **v5.5.0 Legacy WiFi + BLE Demo**다. ESP32-C3-DevKitM-1 BLE 모듈(SDA4/SCL5, 주소0x33) 인식·광고 검색·이름/주소/RSSI·최대20개 결과 전송을 두 버전에 추가했다. 최신 GPIO는 왼쪽 SDA1/SCL2, 오른쪽 SDA42/SCL41, 배터리ADC8이다.

배터리 LCD 자동 진단은 짧은 **ESP32 GND ↔ LCD GND 선 추가 후 사용자 통과 보고**가 있다. 특정 납땜점이나 모든 전원 부하의 정상까지 확정한 것은 아니다. BLE C3/메인/데모는 컴파일·호스트 시험 통과이며, BLE 추가본의 실물 업로드·포고핀/BLE 통신 성공 보고는 아직 없다. BLE 이전 메인 v5.4 복원본의 USB 업로드·UART 메뉴 갱신 시험은 통과했지만 배터리 메인 UI 최종 보고는 없다.

자세한 변경·검증표·다음 시험은 [UPDATES_2026_11_09_KO.md](UPDATES_2026_11_09_KO.md), 업로드는 [C3 BLE 안내](project/ESP32_C3_BLE_Module/README.md)를 따른다. 아래 기존 본문은 당시 기록이며 최신 상태와 충돌하면 이 갱신과 실제 소스를 우선한다.

---

# 2026-10-12 논문 자료집 갱신

현재 소스는 **메인 v5.4.0 C5 Network Services**, C5 문서상 펌웨어v14/프로토콜v6이다. 최신 GPIO는 왼쪽 SDA1/SCL2, 오른쪽 SDA42/SCL41, 배터리ADC8이다. GPIO43/44를 쓰던 이전 넷리스트와 구분한다. GPS의 UART/NMEA/교실 기능은 역사적 실험이며 최신 메인에는 없다. IR은 현재 한 프레임을 한 번 재생하며 공기청정기 재생 성공은 아직 확인하지 못했다. 최신 C5 전체 기능의 컴파일/업로드/실물 동작은 미검증이다.

논문 자료는 [research/README.md](research/README.md)에서 시작한다. 설계·프로토콜·역사·성공/실패 로그·검증·실험계획·KiCad 초안을 포함한다. 아래 기존 문서 본문은 이전 v4.x 인수인계 기록이며, 최신 판단에는 실제 소스와 research의 증거 수준을 우선한다. 과거 결과를 최신 버전의 실물 검증으로 사용하지 않는다.

---

# LogicCube

ESP32-S3 N16R8과 ILI9488 480×320 LCD를 사용하는 LogicCube 메인 펌웨어, ATtiny85 포고핀 모듈, 브라우저 UI 미리보기, 테스트 및 하드웨어 참고 자료를 함께 관리하는 비공개 프로젝트다.

![LogicCube UI 화면 모음](project/output/ui-redesign/ui-contact-sheet.png)

## 현재 상태

- 메인 펌웨어 v4.9.0 IR Learn Replay: 보정 배터리 표시와 빠른 모듈 분리를 유지하고 IR 리모컨 한 프레임 녹화·EEPROM 저장·재송신 UI를 추가
- Wi-Fi/BLE 상세 값 가독성 개선: RSSI·채널/주소·보안·BSSID는 3× 글꼴, 라벨·안내는 2× 글꼴
- 보안 포트 GPIO1/2와 기타 포트 GPIO43/44의 독립 3.3V I²C 회로 구성. v4.9.0 펌웨어는 GPIO1/2, 25kHz에서 IR(0x30)·Crypto(0x31)·WiFi(0x32)를 자동 인식하며 GPIO43/44 두 번째 버스는 후속 작업
- Crypto 프로토콜 v2는 6단 로터리의 Caesar/Vigenère/XOR/XTEA/SPECK/LEA 선택을 전송하고, 메인 Crypto Lab에서 8자 입력·3개 교육용 키·암복호화 왕복 비교를 수행
- 브라우저 미리보기 편집기 1~2단계 완료: 480×320 Canvas, 예제 상태, 디자인 속성 편집, 즉시 갱신, 픽셀 격자, 전후 비교
- 자동 검증 완료: Node 테스트 28개, Python 테스트 5개, v4.5 C++ 화면 경계·이동·부분 갱신 및 6개 알고리즘 왕복 검사
- 실물 확인: v4.7.0의 LCD와 버튼, IR 모듈 I²C 인식·시험 송신, IR+LCD 통합 및 USB·배터리 전원 동작. v4.9.0의 새 학습·저장·재송신 기능은 빌드를 통과했고 실물 리모컨 시험이 남아 있다
- 과거 자동 LCD 재초기화는 모듈 오류 때 화면 정지와 반복 갱신을 만들 수 있어 제거했다. v4.9.0도 I²C 복구와 LCD 상태를 분리한다.
- Crypto 모듈의 UNO ISP 선 제거 후 인식 문제는 사용자 실물 수정으로 해결됨
- 메인 EasyEDA 회로를 TP4056→MT3608→물리 스위치 전원과 독립 4핀 모듈 포트 2개 구성으로 갱신하고 연결 검사 24/24 통과
- RDA5807M·ATtiny85·SMA 안테나·스테레오 오디오 잭으로 구성한 FM/RDS 라디오 회로와 수신기 관점의 신호 간섭 교육 범위 확정
- IR 회로의 별도 상태 LED를 생략하고, 메인 화면에서 조작하는 리모컨 한 프레임 녹화·EEPROM 저장·재송신 기능 구현

상세한 최신 기록은 [CURRENT_STATE.md](CURRENT_STATE.md), 처음 이어서 작업할 때는 [START_HERE.md](START_HERE.md)를 확인한다.

## 주요 위치

| 경로 | 내용 |
|---|---|
| `project/LogicCube_main/` | 최신 Arduino 펌웨어와 UI 헤더 |
| `project/ATtiny85_IR_Module/` | IR 포고핀 모듈 펌웨어 |
| `project/ATtiny85_Crypto_Module/` | 암호 포고핀 모듈 펌웨어 |
| `project/ATtiny85_WiFi_Module/` | 주소 0x32 Wi-Fi 식별 모듈 펌웨어 |
| `project/circuit-diagrams/` | 독립 포고 포트 2개와 모듈별 텍스트 회로도 모음 |
| `project/circuit-diagrams/07-radio-module.md` | FM/RDS 라디오 모듈 최종 연결과 교육 범위 |
| `project/easyeda/MainModule.eprj2` | 최신 EasyEDA Pro 메인 회로도 원본 |
| `project/ESP32_IR_Module_Test/` | IR 모듈 단독 I²C 검사 스케치 |
| `project/ESP32_IR_LCD_Test/` | 검증된 포고 설정에 ILI9488 상태 화면과 OK 송신을 더한 통합 시험 스케치 |
| `project/libraries/TinyWireS/` | ATtiny85 I²C 슬레이브 의존 라이브러리 |
| `project/preview-editor/` | 브라우저 UI 미리보기 편집기와 Node 테스트 |
| `project/design/` | UI 테마·레이아웃 JSON 원본 |
| `project/tools/`, `project/tests/` | 생성·렌더링·빌드 검증 도구와 Python/C++ 테스트 |
| `project/output/ui-redesign/` | UI PNG와 최신 빌드 검증 기록 |
| `references/` | 배선 사진, UI 시안, 로그와 원본 참고 자료 |
| `PROJECT_HISTORY_KO.md` | 초기 하드웨어 구성부터 v4.9.0 IR Learn Replay까지 작업 이력 |
| `project/docs/ir-record-replay-notes.md` | IR 재생 육안 시험 기준과 Flipper Zero parsed/RAW 방식 비교 |
| `build_snapshots/logiccube-ui-host/` | 픽셀 회귀 검사용 기준 프레임 |

## 브라우저 미리보기 실행

저장소 루트의 `project/` 폴더에서 실행한다.

```powershell
cd project
python -m http.server 4173 --bind 127.0.0.1 --directory .
```

브라우저에서 `http://127.0.0.1:4173/preview-editor/`를 연다.

## 검증

```powershell
cd project/preview-editor
npm test
cd ..
python -m unittest discover -s tests -p "test_*.py"
python tools/export_preview_assets.py --check
python tools/generate_ui_theme.py --check
```

## 두 PC 동기화

작업 시작 전에 최신 상태를 받고:

```powershell
git pull --ff-only
```

작업 종료 후 변경을 올린다.

```powershell
git add -A
git commit -m "작업 내용을 짧게 설명"
git push
```

두 PC를 동시에 사용하지 않고, 다른 PC를 사용하기 전에 현재 PC에서 반드시 `git push`까지 완료한다. 자세한 내용은 [GITHUB_SYNC_KO.md](GITHUB_SYNC_KO.md)에 있다.
