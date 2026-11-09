# 2026-11-09 현재 검증 환경

- Arduino-ESP32 **3.3.12**. 아래3.3.8 기록은 과거 환경이다.
- S3 일반/데모: `esp32:esp32:esp32s3:USBMode=default,CDCOnBoot=default,FlashSize=16M,PSRAM=opi` (TinyUSB, UART0/TTL 로그, N16R8, 기존 기본 파티션).
- C3: `esp32:esp32:esp32c3:CDCOnBoot=default,FlashSize=4M` (DevKitM-1 USB-UART).
- 두 보드 모두115200 일반 업로드. C3 업로드 중 포고핀4개를 모두 분리한다.
- Windows 출력은 ASCII 임시 경로를 사용한다. 바이너리/캐시는 저장소에 포함하지 않고 검증 JSON에 해시를 보존한다.
- `project/`에서 `python tools/test_ble_module.py`, `python tools/test_ble_module.py --sketch-dir LogicCube_main_Demo`로 실제 전송/식별 코드와 렌더러의 호스트 검사를 재실행한다. Python/Pillow 및 호스트g++가 필요하다.
- [최신 갱신 기록](UPDATES_2026_11_09_KO.md)의 컴파일 수치는11월7일 검사 기록이며, 이번 저장소 갱신에서 장치를 새로 업로드한 것은 아니다.

---

# 개발·검증 환경 안내

## 원래 작업 환경

- Windows PowerShell.
- 프로젝트 루트: `C:/Users/yjs10/OneDrive/문서/Arduino`.
- 메인 스케치: `LogicCube_main/LogicCube_main.ino`.
- Arduino IDE에 포함된 Arduino CLI.
- Arduino-ESP32 3.3.8, ESP32-S3용 Xtensa 컴파일러.
- ATtiny25/45/85 보드 코어, 내부 8MHz 설정, `Arduino as ISP` 프로그래머.
- `project/libraries/TinyWireS/`: ATtiny85 IR/Crypto I²C 슬레이브 펌웨어 의존성.
- 호스트 C++ 테스트: g++ 15.2, `C:/mingw64/bin/g++.exe`.
- Python 3.12 계열 + Pillow: 테마 생성, 단위 검사, 미리보기 이미지, ZIP 생성.
- Node.js + Playwright + Chrome: 이전 동영상의 프레임 확인에 사용.

시스템 도구 설치본은 패키지에 포함하지 않았다. 새 환경에서 도구를 설치하고 경로를 확인한다. 빌드 옵션은 `CURRENT_STATE.md`와 최신 `build-verification.json`을 따른다. 다른 버전으로 바꾸면 실제 API·빌드 결과를 다시 검사한다.

## 다른 PC에서 시작하기

1. 압축을 해제한다. Windows ESP32 링커의 출력 경로 문제를 피하려면 빌드 임시 경로는 `C:/LogicCubeBuild`처럼 ASCII 경로를 사용한다.
2. Arduino IDE와 필요한 Arduino-ESP32 코어를 준비한다.
3. `project/LogicCube_main/LogicCube_main.ino`를 연다.
4. IR/Crypto 모듈을 빌드하려면 TinyWireS를 Arduino 라이브러리 폴더에 설치한다.
5. Python·Pillow와 호스트 g++를 준비하면 PC UI 테스트도 실행할 수 있다.

프로젝트 폴더에서:

```powershell
python tools/generate_ui_theme.py --check
python -m unittest discover -s tests -p "test_*.py"
python tools/test_ui.py --compiler C:/mingw64/bin/g++.exe --build-dir C:/LogicCubeBuild/ui-host
```

자신의 g++ 위치로 바꾼다. `tools/test_ui.py`는 `.exe` 이름을 사용하는 현재 Windows 검증 도구다. 다른 OS에서는 실행 파일 이름 등 환경 차이를 먼저 확인한다.

## 캐시 빌드

`tools/build_ui_cached.py`는 같은 코어·라이브러리·FQBN의 기존 객체와 컴파일 명령 데이터베이스를 요구하는 로컬 검증 도구다. `build_snapshots/logiccube-link-check`와 `environment/compile_commands.original.json`이 참고 자료지만, JSON 내부와 응답 파일의 원래 절대 경로가 자동으로 다른 PC에 맞춰지는 것은 아니다. v4.3의 최신 빌드 용량과 바이너리 해시는 `project/output/module-integration/verification.json`을 따른다.

새 PC에서는 Arduino IDE/CLI의 일반 빌드를 우선한다. 이전 캐시를 사용하려면 경로, 도구체인, 라이브러리, 옵션 일치부터 확인한다. 캐시 빌드 성공을 전체 의존성의 새 빌드 성공으로 표현하지 않는다.

## 오래된 보조 스크립트

`project/output/diagnostics/inspect_video.cjs`에는 원래 PC의 Node 모듈, Chrome, 영상 경로가 들어 있다. 영상은 `references/video/`에도 포함했으므로 다시 실행하려면 그 경로와 로컬 도구 경로를 수정한다.

`project/output/diagnostics/verify_link.py`는 이전 메뉴 갱신 버전의 일회성 링크 기록이다. 현재 버전 빌드 스크립트와 혼동하지 않는다.
