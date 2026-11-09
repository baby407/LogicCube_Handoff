# 2026-11-09 최신 갱신 — LCD GND 진단 및 외부 BLE

일반 메인은 **v5.5.0 External BLE**, 데모는 **v5.5.0 Legacy WiFi + BLE Demo**다. ESP32-C3-DevKitM-1 BLE 모듈(SDA4/SCL5, 주소0x33) 인식·광고 검색·이름/주소/RSSI·최대20개 결과 전송을 두 버전에 추가했다. 최신 GPIO는 왼쪽 SDA1/SCL2, 오른쪽 SDA42/SCL41, 배터리ADC8이다.

배터리 LCD 자동 진단은 짧은 **ESP32 GND ↔ LCD GND 선 추가 후 사용자 통과 보고**가 있다. 특정 납땜점이나 모든 전원 부하의 정상까지 확정한 것은 아니다. BLE C3/메인/데모는 컴파일·호스트 시험 통과이며, BLE 추가본의 실물 업로드·포고핀/BLE 통신 성공 보고는 아직 없다. BLE 이전 메인 v5.4 복원본의 USB 업로드·UART 메뉴 갱신 시험은 통과했지만 배터리 메인 UI 최종 보고는 없다.

자세한 변경·검증표·다음 시험은 [UPDATES_2026_11_09_KO.md](UPDATES_2026_11_09_KO.md), 업로드는 [C3 BLE 안내](project/ESP32_C3_BLE_Module/README.md)를 따른다. 아래 기존 본문은 당시 기록이며 최신 상태와 충돌하면 이 갱신과 실제 소스를 우선한다.

---

# 2026-10-12 논문 자료집 갱신

현재 소스는 **메인 v5.4.0 C5 Network Services**, C5 문서상 펌웨어v14/프로토콜v6이다. 최신 GPIO는 왼쪽 SDA1/SCL2, 오른쪽 SDA42/SCL41, 배터리ADC8이다. GPIO43/44를 쓰던 이전 넷리스트와 구분한다. GPS의 UART/NMEA/교실 기능은 역사적 실험이며 최신 메인에는 없다. IR은 현재 한 프레임을 한 번 재생하며 공기청정기 재생 성공은 아직 확인하지 못했다. 최신 C5 전체 기능의 컴파일/업로드/실물 동작은 미검증이다.

논문 자료는 [research/README.md](research/README.md)에서 시작한다. 설계·프로토콜·역사·성공/실패 로그·검증·실험계획·KiCad 초안을 포함한다. 아래 기존 문서 본문은 이전 v4.x 인수인계 기록이며, 최신 판단에는 실제 소스와 research의 증거 수준을 우선한다. 과거 결과를 최신 버전의 실물 검증으로 사용하지 않는다.

---

# LogicCube 작업물 전체 인수인계 패키지

## 가장 먼저 할 일

1. 새 AI의 시스템/역할 지침에 `AI_SYSTEM_PROMPT_KO.md` 내용을 넣는다.
2. AI에게 이 ZIP 또는 압축 해제 폴더를 제공한다.
3. `AI_FIRST_MESSAGE_KO.md`의 첫 메시지를 보낸다.
4. 현재 상태는 `CURRENT_STATE.md`, 전체 작업 이력은 `PROJECT_HISTORY_KO.md`, 편집기 계획은 `project/docs/browser-preview-editor-spec.md`에서 확인한다.

프롬프트 외에 실제 작업 도구 연결이 필요하다. 코드를 직접 수정하려면 파일 접근·편집, 검증에는 터미널·컴파일러, 사진 진단에는 이미지 입력 기능이 필요하다. 프롬프트만으로 도구나 모델 성능이 자동으로 제공되지는 않는다.

## 폴더 안내

| 위치 | 내용 |
|---|---|
| 루트의 AI 문서 | 새 AI용 프롬프트, 첫 메시지, 현재 상태, 환경 안내 |
| `project/LogicCube_main/` | 지금 수정·빌드할 최신 펌웨어와 헤더 |
| `project/ATtiny85_IR_Module/` | I²C 주소 0x30 IR 송수신 모듈 펌웨어 |
| `project/ATtiny85_Crypto_Module/` | I²C 주소 0x31, 6단 로터리 선택을 보내는 프로토콜 v2 펌웨어 |
| `project/ATtiny85_WiFi_Module/` | I²C 주소 0x32 Wi-Fi 기능 식별 모듈 펌웨어 |
| `project/circuit-diagrams/` | 독립 포고 포트 2개와 IR·암호·Wi-Fi·FM/RDS 라디오 모듈 텍스트 회로도 |
| `project/ESP32_IR_Module_Test/` | 포고핀과 IR 모듈 단독 통신 검사 코드 |
| `project/ESP32_IR_LCD_Test/` | 같은 포고 설정과 ILI9488 화면을 함께 검증하는 단계별 통합 코드 |
| `project/libraries/TinyWireS/` | ATtiny85 슬레이브 펌웨어 빌드 의존성 |
| `project/design/` | 디자인 JSON |
| `project/docs/` | UI 적용 내역, 브라우저 편집기 제작 명세, 인수인계 문서 원본 |
| `project/tools/`, `project/tests/` | 설정 변환·렌더링·빌드 보조 도구와 테스트 |
| `project/output/ui-redesign/` | v4.5 UI 화면 PNG와 과거 v4.1 빌드 검증 기록 |
| `project/output/module-integration/` | 과거 v4.4 빌드 기록과 최신 v4.5 소프트웨어 검증 기록 |
| `project/output/diagnostics/` | 동영상 진단 이미지·스크립트, 초기 메뉴 수정 전 백업 |
| `project/output/build-menu-redraw/` | 이전 빌드 중간 파일 |
| `project/sketch_may7a/` | 기존 작업공간의 과거 GPIO10 감지 실험 코드. 현재 메인 펌웨어 아님 |
| `build_snapshots/` | 이번 대화 작업 폴더의 빌드·호스트 테스트 전체 스냅샷 |
| `references/` | 사용자 원본 지침·업로드 로그·배선 사진·UI 시안·동영상·모듈 제작 사진 |
| `environment/` | 원래 빌드 명령 데이터베이스 등 환경 참고 자료 |
| `MANIFEST.json` | 포함 파일 목록, 원본 경로, 분류, 크기, SHA-256 |

최신 UI 이미지는 `project/output/ui-redesign/`의 `modules-ir.png`, `modules-crypto.png`, `crypto-input.png`, `crypto-key.png`, `crypto-result.png`를 포함한다. 암호 결과는 테스트 데이터이며 PNG는 실제 UI 코드로 렌더링한 PC 결과다.

## 현재 펌웨어 사용

Arduino IDE에서 `project/LogicCube_main/LogicCube_main.ino`를 연다. 같은 폴더의 `.h` 파일도 함께 유지한다. ATtiny85 모듈은 해당 모듈 폴더의 `.ino`를 UNO의 `Arduino as ISP`로 프로그래밍한다. 메인 보드에는 Arduino IDE의 일반 업로드를 사용한다.

IR 모듈은 GPIO1 SDA/GPIO2 SCL, 25kHz, 주소 0x30 구성에서 단독 시험과 LCD 통합 시험을 통과했다. 프로토콜 v2는 리모컨 한 프레임의 최대 100개 펄스를 10µs 단위로 녹화해 ATtiny85 EEPROM에 저장하고 재송신한다. 메인 v4.9.0은 `Record Remote`, `Replay Saved`, `Erase Saved`를 제공하고 모듈 분리를 약 0.5~1초 안에 반영한다. 배터리 표시는 보정 ADC·이상값 제거·저역 통과 필터·5% 확정 지연을 사용한다. GPIO1은 포고 SDA이므로 배터리 회로를 연결하지 않는다. ATtiny85 Wi-Fi 식별 모듈은 포고 전원에 직접 연결한 100µF를 제거해야 실물 핫플러그가 안정됐으며, 기본 전원 구성은 ATtiny85 바로 옆 0.1µF다.

`LogicCube_main.ino.bin`은 앱 이미지다. 부트로더·파티션을 합친 범용 설치 파일이라고 가정하지 말고 Arduino IDE의 업로드 경로를 사용한다.

## 포함 범위

이 패키지는 생성 시점에 로컬에서 확인 가능한 LogicCube 프로젝트 작업물, 해당 대화의 빌드 폴더, 사용자가 제공한 관련 자료를 보관한다. 중간 파일도 기록 보존을 위해 포함한다. 사용자 제공 자료와 과거 실험 코드의 작성자를 AI로 표시하지 않는다.

AI 서비스 자체, 모델 가중치, 계정·인증정보, Arduino IDE/Python/Node/ESP32 SDK 전체 설치본, 대화 서비스 내부 기록은 포함하지 않는다. Python의 재생성 가능한 `__pycache__`는 제외한다. 생성되는 ZIP 자체를 다시 ZIP 안에 넣지 않는다. 원본 절대 경로는 빌드 기록과 매니페스트에 남아 있으며 다른 PC에서는 경로를 수정해야 할 수 있다.

`references/`는 사용자가 올린 원본 참고 자료다. 지침·로그·사진 내용이 모두 현재 펌웨어의 검증된 상태라는 뜻은 아니다. `CURRENT_STATE.md`와 최신 코드로 구분한다.

## 무결성

`MANIFEST.json`은 2026-09-07 ZIP 패키지의 과거 무결성 기록이다. 현재 저장소 파일의 최신 목록과 해시는 `CURRENT_MANIFEST.json`을 사용한다.
