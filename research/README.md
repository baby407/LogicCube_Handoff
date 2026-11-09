# 2026-11-09 이후 자료 안내

이하 본문은 **2026-10-12 v5.4 논문 자료집**의 당시 상태다. 이후 LCD GND 진단과 C3 BLE/일반·데모v5.5, 컴파일·호스트 시험은 [최신 갱신 기록](../UPDATES_2026_11_09_KO.md)을 따른다. 10월 원본 해시는 유지하고 당시 메인 파일은 [위치표](validation/source-locations-2026-10-12.json)로 보존했다. 11월의 컴파일/USB 로그나 진단 통과를10월 실험 결과에 소급하지 않는다.

---

# LogicCube 논문 작성 자료집

기준일: 2026-10-12. 대상: ESP32-S3 메인, ATtiny85 IR/암호/기존 Wi-Fi 식별 모듈, ESP32-C5 Wi-Fi 모듈, 배터리 전원, UI, GPS 시행착오, PCB 초안.

이 폴더는 논문을 대신하는 완성 원고가 아니라 **설계 설명, 구현 증거, 과거 관찰, 검증 결과, 후속 실험 계획**을 추적 가능한 형태로 모은 자료집이다. 현재 메인 소스는 `v5.4.0 C5 Network Services`, C5 문서상 펌웨어 v14/통신 프로토콜 v6이다. 과거 v4.x/v5.1.x 성공을 이 최신 조합의 실물 검증으로 확대하지 않는다.

## 작성 순서

1. [논문 구성과 주장 범위](01-paper-outline-ko.md): 문제 정의, 기여 후보, 목차, 서술 예시.
2. [시스템 설계](02-system-architecture-ko.md): 역할 분담, 연결, 전원, UI 상태 관리.
3. [모듈 구현과 프로토콜](03-module-implementation-ko.md): IR·Crypto·기존 Wi-Fi·C5·GPS.
4. [개발 이력과 실패 분석](04-development-history-ko.md): 성공과 실패를 함께 기록.
5. [검증 근거와 한계](05-evidence-and-results-ko.md): 실제 수치와 검증 범위.
6. [재현 절차](06-reproduction-ko.md): 소스, 설정, 테스트, 장치 검증.
7. [후속 실험 설계](07-evaluation-plan-ko.md): 인식률·지연·전원·IR·교육 효과 실험.
8. [PCB 현황](08-pcb-status-ko.md): 제작 전 검토 사항과 CAD 파일.
9. [교육 실습 및 보안 범위](09-education-and-scope-ko.md).
10. [참고문헌 후보](10-references-ko.md): 확인한 1차 자료와 인용 범위.

## 자료와 표

| 위치 | 용도 |
|---|---|
| [tables/claim-ledger.csv](tables/claim-ledger.csv) | 주장별 출처, 증거 수준, 사용 가능한 표현 |
| [tables/feature-matrix.csv](tables/feature-matrix.csv) | 현재 기능과 역사적/미검증 기능 구분 |
| [tables/hardware-pin-map.csv](tables/hardware-pin-map.csv) | 현재 코드의 GPIO와 인터페이스 |
| [tables/experiment-template.csv](tables/experiment-template.csv) | 아직 측정하지 않은 실험의 빈 기록 양식 |
| [evidence/conversation-observations-ko.md](evidence/conversation-observations-ko.md) | 이 대화의 사용자 실물 보고와 제공 로그 발췌 |
| `evidence/logs/`, `evidence/attachment-index.json` | 사용자 첨부 로그, 출처와 변환 기록 |
| `evidence/images/` | 제품 도면·규격 이미지; 제품 이미지와 실물 사진을 구분 |
| `evidence/unavailable-originals.json` | 현재 PC에서 찾지 못한 임시 이미지 원본 목록 |
| `validation/` | 이번에 실제 실행한 검사와 그 범위 |
| `figures/` | 구조 그림 원본, 기존 전원 그림, 예제 UI 렌더링 |
| `history/` | 이전 진단 코드와 작업 폴더 문서; 현재 명세로 사용 금지 |
| [../project/LogicCube_PCB/design_draft/README.md](../project/LogicCube_PCB/design_draft/README.md) | KiCad 프로젝트, 검토용 PDF/PNG, 검사 보고서 |

과거 사진·UI 렌더링·검증 JSON·EasyEDA 원본·TinyWireS 라이선스는 기존 `project/`, `references/`에 보존되어 있다. 같은 자료를 다시 복제하기보다 위 문서에서 연결한다. `CURRENT_MANIFEST.json`은 저장소 전체 파일의 SHA-256 목록이다.

UNO의 기존 기록용 패턴 스케치를 보존하고 작업 폴더에 있던 다른 버스트 진단은 `project/Arduino_UNO_IR_Burst_Diagnostic/`에 별도로 추가했다. source-snapshot과 수집 인덱스에는 원본 바이트 해시 및 OS간 줄바꿈 차이를 허용하는 normalized 해시를 함께 기록한다.

## 해석 규칙

- `SOURCE`: 코드/회로 파일에서 구현 확인. 실행 성공의 증거가 아니다.
- `HOST_TEST`: PC 자동 검사. GPIO·RF·가전 동작·전원 안정성은 검증하지 않는다.
- `DEVICE_LOG`: 사용자가 제공한 기기 로그. 해당 로그의 버전과 상황에 한정한다.
- `USER_REPORT`: 사용자가 성공/실패를 보고. 반복 횟수·계측값이 없으면 정량 성능으로 쓰지 않는다.
- `DRAFT` / `PLANNED`: 초안/계획. 완료한 실험·제작품으로 표현하지 않는다.

논문에 쓸 수 있는 방향은 **모듈형 정보보안 교육 시제품의 설계 및 구현**이다. 교육 효과 개선, 정확한 배터리 잔량, 보장된 핫플러그 성공률, 범용 리모컨 호환성, 최신 C5 서비스 성능은 현재 자료만으로 입증되지 않는다. 실패와 제약도 삭제하지 않고 결과/논의에 포함한다.
