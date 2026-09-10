# LogicCube 브라우저 미리보기

상태: **2단계 완료 (2026-09-08)**. 이 정적 웹 앱은 펌웨어나 보드 연결 없이
LogicCube v4.1의 480×320 화면과 5개 버튼 이동 규칙을 재현하고, 검증된 범위의
디자인 값을 브라우저에서 편집한다.

메인 펌웨어는 이후 v4.3으로 발전해 IR/Crypto 모듈 자동 인식 화면을 포함한다.
현재 브라우저 편집기의 모듈 화면은 v4.1의 PLANNED 상태이며, v4.3 모듈 상태 모델과
화면은 아직 이식되지 않았다. 최신 C++ 렌더링 이미지는 `../output/ui-redesign/modules-*.png`에 있다.

## 포함된 기능

- 홈, 기능 설명, Wi-Fi/BLE 목록·상세, USB HID, Modules, Board Info 화면
- Wi-Fi/BLE 상세의 라벨·안내문은 2×, RSSI·채널/주소·보안·BSSID 값은 3× 글꼴로 표시
- UP/DOWN/LEFT/RIGHT/OK 클릭 및 화살표·Enter·W/S/A/D/E 키보드 입력
- 검색 전·중·0/1/3/6개·8개 발견/6개 저장·오류·긴 이름·비ASCII 예제
- 검색 중 입력 잠금과 결과 전환
- 명시적인 OK 뒤에만 발생하는 브라우저 내부 USB 모의 실행
- 펌웨어의 5×7 ASCII 폰트, RGB565 양자화, 정수 좌표 Canvas 렌더링
- 색상 9개, 제한된 레이아웃과 글자 배율을 바꾸는 속성 패널 및 즉시 갱신
- Python 생성기와 같은 차단 규칙의 브라우저 검증 및 RGB565 기준 대비 경고
- 픽셀 격자와 원본·편집본·분할 슬라이더 방식의 변경 전후 비교

무선 탐색, GPIO 접근, 실제 USB 키 입력 및 펌웨어 업로드는 수행하지 않는다.
편집 값은 아직 브라우저에서 파일로 가져오거나 내보내거나 임시 저장하지 않는다.

## 실행

`project/` 폴더에서 로컬 서버를 시작한다.

```powershell
python -m http.server 4173 --bind 127.0.0.1 --directory .
```

브라우저에서 `http://127.0.0.1:4173/preview-editor/`를 연다. `file://`로 직접
열면 브라우저의 모듈/JSON 보안 정책 때문에 동작하지 않을 수 있다.

## 검증

추가 패키지 설치는 필요하지 않는다. 현재 검증 환경은 Node.js 24.15.0이며,
`--test-isolation=none`을 지원하는 Node.js에서 다음을 실행한다.

```powershell
cd preview-editor
npm test
cd ..
python tools/export_preview_assets.py --check
python tools/generate_ui_theme.py --check
```

현재 28개의 Node 테스트는 상태 전이·입력 잠금·USB 실행 조건, 브라우저 디자인
검증, 편집 가능한 경계값과 화면 경계를 확인하고, 보관된 C++ 호스트 프레임버퍼의
14개 화면과 RGB 바이트 전체를 비교한다. 관리형 Windows 환경에서 기본 Node 테스트
격리가 자식 프로세스를 만들지 못하므로 `npm test`는 `--test-isolation=none`을 사용한다.

상세 값 영역을 x=144, 폭 312px로 구성해 3× 글꼴에서도 17자 주소를 유지한다.
이 최종 구성은 브라우저/Node 검증과 480×320 경계 검사를 통과했고, 같은 변경을
포함한 ESP32 cached build도 통과했다. cached build는 clean build가 아니며 펌웨어
업로드와 실물 화면 검사는 수행하지 않았다. 펌웨어 빌드 기록은
`../output/ui-redesign/build-verification.json`에 있다.

## 소스 관계

- `../design/logiccube-ui.json`: 현재 테마와 레이아웃의 원본
- `generated/font.json`: `../LogicCube_main/font5x7.h`에서 생성한 브라우저 폰트
- `src/navigation.js`: 펌웨어와 같은 화면 상태 및 5개 버튼 규칙
- `src/renderer.js`: Canvas와 테스트 프레임버퍼가 공유하는 픽셀 렌더러
- `src/fixtures.js`: 실제 장치와 분리된 결정적 예제 데이터
- `src/validation.js`: 생성기 계약과 같은 브라우저 차단 검증 및 대비 경고

속성 패널, 즉시 갱신, 픽셀 격자, 변경 전후 비교와 브라우저 검증까지 2단계를
완료했다. 다음 3단계는 JSON 입출력, 임시 저장, 실행 취소/다시 실행과 변경 목록이다.
C++/브라우저 자동 교차 검증과 펌웨어 적용 안내는 4단계로 남아 있다.
