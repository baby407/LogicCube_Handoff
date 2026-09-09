# LogicCube 두 PC 동기화

이 저장소는 두 PC에서 동시에 수정하지 않는 것을 전제로 한다. GitHub는 파일을 자동으로 즉시 복제하는 드라이브가 아니라, 커밋 단위로 안전하게 변경 이력을 공유한다.

## 매번 작업을 시작할 때

저장소 폴더에서 다음 명령을 실행한다.

```powershell
git pull --ff-only
```

`--ff-only`는 다른 PC의 변경을 실수로 복잡한 병합 커밋으로 만들지 않고, 먼저 정리해야 할 상황에서 안전하게 중단한다.

## 작업을 마칠 때

```powershell
git status
git add -A
git commit -m "작업 내용을 짧게 설명"
git push
```

다른 PC를 켜기 전에 반드시 현재 PC에서 `git push`까지 완료한다.

## 두 번째 PC 최초 설정

1. Git을 설치하고 이 저장소에 접근 가능한 같은 GitHub 계정으로 로그인한다.
2. 원하는 상위 폴더에서 비공개 저장소를 복제한다.

```powershell
git clone https://github.com/baby407/LogicCube_Handoff.git
cd LogicCube_Handoff
```

3. 이후에는 위의 `pull → 작업 → commit → push` 순서를 반복한다.

## 충돌이나 오류가 보일 때

강제로 덮어쓰지 말고 먼저 다음 결과를 확인한다.

```powershell
git status
git log --oneline --decorate -10
```

특히 `git reset --hard`는 커밋하지 않은 작업을 지울 수 있으므로 사용하지 않는다.

## 저장소에 포함하지 않는 항목

컴파일 중간 파일, ESP32 바이너리, 로컬 빌드 캐시, Python/Node 캐시와 PC별 절대 경로가 포함된 컴파일 데이터베이스는 `.gitignore`로 제외한다. 소스 코드, 테스트, 문서, UI 기준 이미지와 하드웨어 참고 자료는 공유한다.
