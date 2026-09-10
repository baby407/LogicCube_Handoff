# LogicCube v4.1 UI 적용 내역

이 문서는 v4.1 UI 기반 작업을 기록한다. 현재 메인 펌웨어는 v4.3이며 같은 UI를 유지하면서 IR/Crypto 동적 모듈 화면을 추가했다. 최신 모듈 통합 상태는 루트 `CURRENT_STATE.md`와 `PROJECT_HISTORY_KO.md`를 따른다.

사용자가 선택한 시안의 어두운 배경, 청록색 선택 강조, 2열 홈, 3행 검색 결과, 큰 버튼 안내를 현재 480×320 화면에 맞춰 반영했다. 생성 이미지 자체를 LCD에 넣는 방식이 아니라 실제 글자·도형 렌더러로 구성했다.

## 변경 내용

| 화면 | 동작 |
|---|---|
| 홈 | WiFi Scan → BLE Scan → USB HID Demo → Modules → Board Info. 왼쪽 선택과 오른쪽 설명을 함께 표시 |
| Wi-Fi | 이름·RSSI·채널·보안을 분리. 최대 6개 저장, 3개씩 표시. RIGHT 상세에서 BSSID 확인 |
| BLE | 이름·주소·RSSI 분리. RIGHT 상세, 이름 없는 장치도 표시 |
| USB HID | 2개 기존 데모 유지. 화면을 열거나 항목을 이동해도 실행하지 않고 OK에서 실행 |
| Modules | 미확정 버스를 PLANNED로 표시. 임의 GPIO13 및 구형 모듈 입력 사용 중단 |
| Board Info | 보드·버전·화면·버튼·모듈 상태·전원 방식·가용 메모리 표시 |

LEFT는 이전 화면, 홈에서는 변화 없음. 목록 상세에서 LEFT/OK로 돌아오면 선택과 페이지를 유지한다. 홈의 RIGHT는 설명, 검색 목록의 RIGHT는 상세다.

Wi-Fi/BLE 상세 화면의 이름과 Signal·Channel/Address·Security·BSSID 라벨, 하단 안내문은 2× 비트맵 글꼴로 표시한다. RSSI·채널/주소·보안·BSSID 실제 값은 3×로 키웠으며, 값의 시작점을 x=144로 옮기고 폭을 312px로 확보해 17자 주소도 유지한다. 전체 구성은 480×320 프레임버퍼 경계 안에 들어가는 것을 확인했다.

같은 메뉴에서 선택을 옮길 때는 변경된 행과 설명 영역만 갱신한다. 실제 화면 전환에는 전체 화면을 그리므로 전환 시 SPI 그리기 과정은 여전히 보일 수 있다. 이것과 보드 재부팅은 구분해야 한다.

## 유지한 하드웨어 설정

- ILI9488 직접 SPI 드라이버, 8MHz, 자체 5×7 폰트.
- LCD SCK9 / MOSI10 / RESET11 / DC12 / CS=GND.
- 버튼 UP4 / DOWN5 / LEFT6 / RIGHT7 / OK15, INPUT_PULLUP, 디바운스 40ms.
- 물리 전원 스위치 방식. 소프트웨어 전원 GPIO 없음.
- 기존 USB HID 데모와 시리얼 W/S/A/D/E 입력.

Wi-Fi는 명시적인 passive scan으로 호출한다. BLE는 최초 초기화를 재사용하고 결과 필드를 복사한 후 라이브러리 결과를 해제한다. 검색 전·검색 중·정상 0개·오류를 구분한다. Wi-Fi/BLE와 기존 HID 데모는 동기식 실행이므로 실행 중에는 대기 안내를 표시하고 종료 후 버튼 처리를 재개한다.

## 파일과 적용 방법

`LogicCube_main/LogicCube_main.ino`를 Arduino IDE에서 열고 **같은 폴더의 헤더 파일을 함께 유지한 상태로** 빌드·업로드한다. 새 헤더는 `hardware_config.h`, `font5x7.h`, `ui_theme.h`, `ui_screens.h`다. .ino만 다른 폴더로 복사하면 빌드되지 않는다.

원본 백업은 `output/ui-redesign/LogicCube_main.before-redesign.ino.bak`이다. 문제가 있으면 새 버전을 별도 보관한 뒤 백업 내용을 원래 .ino로 복구할 수 있다. 새 헤더는 원본에서 참조하지 않으므로 원본 복구 시 영향을 주지 않는다.

디자인 수정은 `design/logiccube-ui.json`을 고치고 `python tools/generate_ui_theme.py`를 실행한다. 생성된 `ui_theme.h`의 직접 수정은 다음 생성 때 덮어써진다.

## 검증 범위

PC 테스트는 실제 `ui_screens.h`와 같은 폰트, 원본의 텍스트 출력/말줄임 함수를 사용한다. GPIO·무선·USB는 모의 함수로 대체한다. 버튼 이동, 페이지 순환, 상세 복귀, 상태 전환, 명시적 OK 실행, 화면 경계, 부분/전체 렌더링의 픽셀 일치를 검사한다. 상세 라벨·안내문을 2×, 실제 값을 3×로 조정한 뒤에도 브라우저 렌더의 480×320 경계 검사와 Node 픽셀 회귀 검사가 통과했고, 동일한 C++ 변경은 ESP32 캐시 빌드로 컴파일 검증했다.

미리보기: `output/ui-redesign/ui-contact-sheet.png`. Wi-Fi/BLE 값은 테스트용 예제이며 실제 주변 장치를 스캔한 결과가 아니다.

빌드 기록: `output/ui-redesign/build-verification.json`. 상세 가독성 변경을 포함한 최신 소스는 Arduino-ESP32 3.3.8의 설치된 컴파일러로 다시 컴파일하고, 같은 설정으로 이미 빌드된 코어·라이브러리 객체와 링크하는 cached build를 통과했다. 전체 라이브러리를 새로 빌드한 clean build는 아니다. Arduino의 자동 함수 선언에서 사용자 정의 타입 순서가 문제가 되지 않도록 명시적 선언을 추가했다. Arduino CLI 전체 전처리는 라이브러리 탐색이 오래 걸려 중단했으며, IDE 전체 빌드 완료로 기록하지 않는다.

빌드에 사용한 기존 설정은 Flash 4MB / 기본 앱 파티션 / OPI PSRAM이며, 물리 보드의 N16R8 표기와 빌드 설정은 별개다. 이번 UI 변경에서 파티션·USB 모드를 임의 변경하지 않았다. 산출물 `.ino.bin`은 앱 이미지이며 단독 파일을 임의 주소로 플래시하는 대신 Arduino IDE 업로드를 사용한다.

새 버전은 **IMPLEMENTED / 소프트웨어 검증 완료**, 장치 업로드·실측 검증은 미완료다. 실제 USB 키보드 인식 여부는 현재 보드의 USB 모드/포트 설정에서 별도 확인이 필요하다.

## 장치에서 확인할 순서

1. 현재 정상 동작한 USB 전원 구성으로 업로드하고 홈 표시 확인.
2. UP/DOWN으로 5개 메뉴 이동. 같은 메뉴에서 상단과 하단이 반복해서 지워지지 않는지 확인.
3. RIGHT 설명 → LEFT 홈, OK 기능 진입 → LEFT 복귀 확인.
4. Wi-Fi/BLE 검색 후 3행 목록, 페이지 전환, RIGHT 상세·복귀 확인. 반복 검색 시 오류·재부팅 여부 확인.
5. USB HID 화면을 열거나 항목을 옮길 때 데모가 실행되지 않는지 확인. 실행 검증은 사용자의 실습 PC에서 OK로 별도 수행.

브라우저 편집기의 범위·저장 계약·개발 순서는 `docs/browser-preview-editor-spec.md`에 정리했다.
