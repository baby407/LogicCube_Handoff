# LogicCube 인수인계 상태

기준일: 2026-09-10. 이 기록 이후의 변경은 최신 사용자 설명과 실제 파일로 다시 확인한다.

## 2026-09-10 GitHub 동기화 업데이트

- GitHub 비공개 저장소 `baby407/LogicCube_Handoff`를 생성하고 로컬 `main`을 `origin/main`에 연결했다.
- 첫 커밋에는 소스, 테스트, 문서, UI 기준 이미지와 하드웨어 참고 자료를 포함했다. 재생성 가능한 빌드 캐시·중간 파일·바이너리와 PC별 컴파일 데이터베이스는 `.gitignore`로 제외한다.
- 두 PC를 동시에 사용하지 않는 전제에서 작업 시작 전 `git pull --ff-only`, 종료 후 `git add -A` → `git commit` → `git push` 순서를 사용한다. 세부 절차는 `GITHUB_SYNC_KO.md`에 있다.

## 2026-09-08 후속 개발 업데이트

- `project/preview-editor/` 1~2단계가 구현되었다. 480×320 Canvas, 전체 화면·검색 상태 예제, 5개 버튼/키보드 이동, 검색 중 입력 잠금, 외부 작동 없는 USB 모의 실행, 제한된 속성 패널, 즉시 갱신, 픽셀 격자와 변경 전후 비교를 포함한다.
- 브라우저 디자인 검증을 포함한 Node 검사 28개와 보관된 C++ 프레임버퍼 14개의 픽셀 비교가 통과했다. 실행·검증 방법은 `project/preview-editor/README.md`에 있다.
- Wi-Fi/BLE 상세의 라벨·안내문은 2×를 유지하고 RSSI·채널/주소·보안·BSSID 실제 값은 3×로 확대했다. 값 영역은 x=144, 폭 312px로 잡아 17자 주소를 유지한다. 변경 후 브라우저/Node 검증과 480×320 경계 검사, ESP32 cached build가 통과했으며 업로드·실물 검사는 수행하지 않았다.
- 다음은 3단계 JSON 입출력·임시 저장·실행 취소/다시 실행·변경 목록이며, 4단계 자동 교차 검증과 펌웨어 적용 안내가 그 뒤에 남아 있다. 편집기는 실제 장치와 연결하지 않고 예제 데이터와 USB 모의 실행을 유지한다.
- `MANIFEST.json`은 2026-09-07 인수인계 패키지의 무결성 기록이다. 이 후속 개발의 새 파일과 의도적으로 수정한 문서는 포함하지 않는다.

## 마지막으로 완료한 사용자 요청

사용자가 선택한 “LogicCube UI 제안” 이미지의 구성을 실제 펌웨어에 반영하고, 전용 브라우저 미리보기 편집기의 1~2단계를 구현·검증했다.

- 현재 펌웨어: `project/LogicCube_main/LogicCube_main.ino`, v4.1 UI.
- 주요 UI: 청록색 선택 강조, 2열 홈, 큰 메뉴·RSSI·주소·하단 조작 안내, 3행 검색 결과, 상세 화면. Wi-Fi/BLE 상세 라벨·안내문은 2×, 실제 값은 3× 글꼴로 표시한다.
- 메뉴 내부 이동은 부분 갱신. 화면 전환은 전체 그리기이므로 SPI 표시 과정이 보일 수 있다.
- 모듈은 PLANNED. 임의의 GPIO13 감지 및 구형 모듈 GPIO 읽기를 중단했다.
- UI 값은 JSON → 검증 생성기 → `ui_theme.h`로 연결했다.
- 브라우저 편집기 1~2단계가 완료되었다. 속성 편집·즉시 갱신·픽셀 격자·변경 전후 비교·브라우저 검증을 사용할 수 있고, JSON 입출력과 저장·변경 이력은 3단계로 남아 있다.

## 사용자에게서 확인된 실제 하드웨어 상황

초기에 LCD 흰 화면 문제가 있었고, 이후 사용자가 화면이 정상 표시된다고 보고했다. 마지막 전원 구성 보고는 USB만 연결한 상태였다.

버튼을 누를 때 화면이 리셋되는 것처럼 보인다는 보고와 동영상이 있었다. 이전 작업에서는 메뉴 전체 다시 그리기에 따른 깜빡임으로 분석해 선택 변경 부분 갱신을 적용했다. 이후 v4.1에서도 부분 갱신을 유지·확장했다. 이것이 모든 전원·리셋 문제를 배제한다는 뜻은 아니므로 이후 증상은 새 로그로 판단한다.

현재 v4.1은 코드·PC 테스트·ESP32 빌드 검증까지 완료했으며, 해당 버전을 보드에 업로드하거나 실물로 검사하지 않았다.

## 소프트웨어 검증 결과

| 항목 | 결과 |
|---|---|
| JSON 기본값 검증 및 헤더 재생성 일치 | 통과 |
| Python 단위 검사 5개 | 통과 |
| 실제 C++ UI의 PC 렌더링·화면 경계 | 통과 |
| Wi-Fi/BLE 상세 라벨·안내문 2×, 실제 값 3× 및 480×320 경계 | 통과 |
| 브라우저/Node 렌더링 및 C++ 스냅샷 픽셀 비교 | 통과 |
| 버튼 이동·목록 순환·페이지 전환·상세 복귀 | 통과 |
| 명시적 OK 실행·선택 변경 후 실행 상태 초기화 | 모의 동작 검사 통과 |
| 부분 렌더링과 전체 렌더링의 픽셀 비교 | 통과 |
| 기존 LCD·입력·HID 함수 24개의 내용 보존 비교 | 통과 |
| ESP32 새 스케치 및 모든 헤더 컴파일 | 통과 |
| 기존 동일 설정 코어·라이브러리 객체와 cached link | 통과 |
| ESP32 앱 바이너리 생성·최종 소스 해시 확인 | 통과 |
| Arduino CLI 전체 전처리 | 라이브러리 탐색 중 중단, 완료 아님 |
| 보드 업로드 및 v4.1 실물 검사 | 미수행 |

최종 기록: `project/output/ui-redesign/build-verification.json`.

- Arduino-ESP32: 3.3.8.
- Flash 사용: 1,198,011 / 1,310,720 bytes.
- 정적 RAM 사용: 77,512 bytes.
- 빌드 방식: 새 스케치 컴파일 + 동일 설정 캐시 코어/라이브러리 링크. clean build 아님.
- 기존 FQBN: `esp32:esp32:esp32s3:UploadSpeed=115200,USBMode=hwcdc,CDCOnBoot=default,MSCOnBoot=default,DFUOnBoot=default,UploadMode=default,CPUFreq=240,FlashMode=qio,FlashSize=4M,PartitionScheme=default,DebugLevel=none,PSRAM=opi,LoopCore=1,EventsCore=1,EraseFlash=none,JTAGAdapter=default,ZigbeeMode=default`.

물리 N16R8과 기존 Flash 4MB/default 파티션 설정을 혼동하지 않는다. 이 UI 작업에서는 USB 모드와 파티션을 변경하지 않았다. 실제 HID 인식은 보드 USB 설정·연결 포트에서 확인이 필요하다.

## 코드 구조

| 파일 | 역할 |
|---|---|
| `LogicCube_main.ino` | LCD 직접 SPI 드라이버, 버튼·시리얼 입력, 무선 검색, 기존 HID 데모, setup/loop |
| `hardware_config.h` | 확정 핀, 화면 크기, 8MHz SPI, 모듈 비활성화, 핀 충돌 정적 검사 |
| `font5x7.h` | 기존 비트맵 ASCII 폰트 |
| `ui_theme.h` | 생성된 색상·배치 상수 |
| `ui_screens.h` | 화면 모델, 화면 그리기, 5개 버튼 이동 규칙 |
| `design/logiccube-ui.json` | 디자인 원본 |
| `tools/generate_ui_theme.py` | 입력 검증, RGB565 변환, 원자적 헤더 교체 |
| `tools/test_ui.py`, `tests/ui_host.cpp` | 실제 UI를 PC 프레임버퍼로 실행하고 PNG 저장 |
| `tools/build_ui_cached.py` | 이전 PC 캐시를 사용하는 빌드 검증 보조 도구 |

Wi-Fi는 passive 스캔, BLE는 광고 검색이다. 둘 다 현재 동기식이다. Wi-Fi/BLE는 최대 6개를 보관하며 정상 0개와 오류를 구분한다. BLE 초기화는 재사용하고 검색 결과를 복사한 뒤 해제한다.

## 빌드 스냅샷 주의사항

`build_snapshots/`는 당시 만들어진 중간 파일까지 보관한 기록이다. 수정은 `project/`에서 한다.

| 폴더 | 의미 |
|---|---|
| `logiccube-ui-final` | 현재 v4.1의 최종 소스 재컴파일·링크에 사용한 폴더. 최신 검증 판단은 project의 JSON 기록 사용 |
| `logiccube-ui-host` | 최종 PC 테스트 실행 파일과 PPM·복사 헤더 |
| `logiccube-link-check` | 이전 메뉴 부분 갱신 버전의 성공한 링크 기록과 재사용 객체 |
| `logiccube-build` | 이전 중간 빌드. 미완료 자료 포함 |
| `logiccube-ui-v41` | 전처리 시도 등 중간 상태. 최종 릴리스가 아님 |
| `project/output/build-menu-redraw` | 이전 빌드 객체. 당시 유니코드 출력 경로 링크 문제 때문에 ASCII 경로에서 링크 완료 |

빌드 폴더에 복사되어 남은 `verification.json` 등의 과거 파일은 폴더 이름만 보고 최신 결과로 사용하지 않는다. 현재 소스와 연결되는 검증 기록은 `project/output/ui-redesign/build-verification.json`의 파일별 해시로 확인한다.

## 다음 작업

사용자의 후속 요청이 편집기 제작이라면 명세서의 3단계부터 시작한다. JSON 가져오기/내보내기, 임시 저장, 실행 취소/다시 실행과 변경 목록을 구현한 뒤 4단계 자동 교차 검증과 펌웨어 적용 안내로 진행한다. 실제 장치 연결은 현재 편집기 범위가 아니며, 문구·자유 배치·한글 폰트는 별도의 확장 단계다.

실물 확인 요청이라면 현재 USB 전원 구성에서 새 UI 업로드, 메뉴 이동, RIGHT/LEFT, 반복 Wi-Fi/BLE 검색 순으로 확인한다. USB HID 실제 실행은 사용자가 지정한 실습 PC에서 별도 진행한다.
