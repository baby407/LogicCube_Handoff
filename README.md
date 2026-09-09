# LogicCube

ESP32-S3 N16R8과 ILI9488 480×320 LCD를 사용하는 LogicCube 펌웨어, 브라우저 UI 미리보기, 테스트 및 하드웨어 참고 자료를 함께 관리하는 비공개 프로젝트다.

![LogicCube UI 화면 모음](project/output/ui-redesign/ui-contact-sheet.png)

## 현재 상태

- 펌웨어 UI v4.1 구현: 2열 홈, 5개 버튼 이동, Wi-Fi/BLE 검색·상세, USB HID 데모, 보드 정보
- Wi-Fi/BLE 상세 값 가독성 개선: RSSI·채널/주소·보안·BSSID는 3× 글꼴, 라벨·안내는 2× 글꼴
- 브라우저 미리보기 편집기 1~2단계 완료: 480×320 Canvas, 예제 상태, 디자인 속성 편집, 즉시 갱신, 픽셀 격자, 전후 비교
- 자동 검증 완료: Node 테스트 28개, Python 테스트 5개, 화면 경계 및 픽셀 회귀 검사
- ESP32 cached build 통과: Flash 1,198,011 bytes, 정적 RAM 77,512 bytes
- 아직 수행하지 않음: 현재 v4.1의 보드 업로드·실물 검사, 편집기 3~4단계, 실제 모듈 버스 구현

상세한 최신 기록은 [CURRENT_STATE.md](CURRENT_STATE.md), 처음 이어서 작업할 때는 [START_HERE.md](START_HERE.md)를 확인한다.

## 주요 위치

| 경로 | 내용 |
|---|---|
| `project/LogicCube_main/` | 최신 Arduino 펌웨어와 UI 헤더 |
| `project/preview-editor/` | 브라우저 UI 미리보기 편집기와 Node 테스트 |
| `project/design/` | UI 테마·레이아웃 JSON 원본 |
| `project/tools/`, `project/tests/` | 생성·렌더링·빌드 검증 도구와 Python/C++ 테스트 |
| `project/output/ui-redesign/` | UI PNG와 최신 빌드 검증 기록 |
| `references/` | 배선 사진, UI 시안, 로그와 원본 참고 자료 |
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
