# LogicCube

ESP32-S3 N16R8과 ILI9488 480×320 LCD를 사용하는 LogicCube 메인 펌웨어, ATtiny85 포고핀 모듈, 브라우저 UI 미리보기, 테스트 및 하드웨어 참고 자료를 함께 관리하는 비공개 프로젝트다.

![LogicCube UI 화면 모음](project/output/ui-redesign/ui-contact-sheet.png)

## 현재 상태

- 메인 펌웨어 v4.6.4 Hotplug Settle 구현: Crypto Selector, GPIO8 배터리 표시, I²C/LCD 복구와 ATtiny85 안정화 대기
- Wi-Fi/BLE 상세 값 가독성 개선: RSSI·채널/주소·보안·BSSID는 3× 글꼴, 라벨·안내는 2× 글꼴
- 보안 포트 GPIO1/2와 기타 포트 GPIO43/44의 독립 3.3V I²C 회로 구성. v4.6.4 펌웨어는 GPIO1/2에서 IR(0x30)·Crypto(0x31)·WiFi(0x32)를 자동 인식하며 GPIO43/44 두 번째 버스는 후속 작업
- Crypto 프로토콜 v2는 6단 로터리의 Caesar/Vigenère/XOR/XTEA/SPECK/LEA 선택을 전송하고, 메인 Crypto Lab에서 8자 입력·3개 교육용 키·암복호화 왕복 비교를 수행
- 브라우저 미리보기 편집기 1~2단계 완료: 480×320 Canvas, 예제 상태, 디자인 속성 편집, 즉시 갱신, 픽셀 격자, 전후 비교
- 자동 검증 완료: Node 테스트 28개, Python 테스트 5개, v4.5 C++ 화면 경계·이동·부분 갱신 및 6개 알고리즘 왕복 검사
- ESP32 v4.5는 2026-09-13 COM8 업로드와 플래시 해시 검증 완료. v4.6 최종 리비전의 컴파일·링크는 사용자 수행 예정
- 실물 확인: LCD와 버튼, IR 모듈 I²C 인식·시험 송신, 메인 펌웨어의 IR 자동 인식
- v4.6.3 실물 핫플러그에서 LCD 재초기화는 실행되지만 I²C 복구가 반복되는 로그를 확인했다. v4.6.4 저장소 소스와 실제 Arduino 폴더를 동기화하며 최종 컴파일·링크·보드 업로드·핫플러그 시험은 사용자 수행 예정
- Crypto 모듈의 UNO ISP 선 제거 후 인식 문제는 사용자 실물 수정으로 해결됨
- 메인 EasyEDA 회로를 TP4056→MT3608→물리 스위치 전원과 독립 4핀 모듈 포트 2개 구성으로 갱신하고 연결 검사 24/24 통과
- RDA5807M·ATtiny85·SMA 안테나·스테레오 오디오 잭으로 구성한 FM/RDS 라디오 회로와 수신기 관점의 신호 간섭 교육 범위 확정
- IR 회로의 별도 상태 LED를 생략하고, 메인 화면에서 조작하는 리모컨 녹화·재송신 기능은 펌웨어 후속 작업으로 기록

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
| `project/libraries/TinyWireS/` | ATtiny85 I²C 슬레이브 의존 라이브러리 |
| `project/preview-editor/` | 브라우저 UI 미리보기 편집기와 Node 테스트 |
| `project/design/` | UI 테마·레이아웃 JSON 원본 |
| `project/tools/`, `project/tests/` | 생성·렌더링·빌드 검증 도구와 Python/C++ 테스트 |
| `project/output/ui-redesign/` | UI PNG와 최신 빌드 검증 기록 |
| `references/` | 배선 사진, UI 시안, 로그와 원본 참고 자료 |
| `PROJECT_HISTORY_KO.md` | 초기 하드웨어 구성부터 v4.6.4 Hotplug Settle까지 작업 이력 |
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
