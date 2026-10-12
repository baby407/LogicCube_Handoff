# 대화에서 확인한 실물 관찰 및 로그 발췌

출처: 이 LogicCube 개발 대화에서 사용자가 직접 제공한 로그/실물 피드백. 아래는 편집된 발췌와 요약이며 자동 수집한 완전한 원시 시리얼 캡처가 아니다. 활동 날짜가 명시되지 않은 항목은 날짜를 새로 만들어 붙이지 않았다. 버전 문자열과 확인 가능한 값만 유지했다.

## 단독 IR 인식/시험 송신

```text
CONNECTED  version=1  IR=IDLE  events=0  TX=READY
IR test command sent
CONNECTED  version=1  IR=IDLE  events=0  TX=TESTED
```

사용자: “완벽하게 성공을 했어”; “t를 보내면 IR LED가 신호를 보내고 KY의 내장 LED가 깜빡여.” 첨부 `d1b20a8e...`, `e6567ed7...` 원문은 logs 폴더에 별도 저장. “IR test command sent”는 전송 명령의 처리 확인이며 실물 수신기 반응은 사용자 보고이다.

## 메인 통합/전원

사용자 순차 보고: “이제 해결이 되었어. 이제 이 코드를 가지고 우리가 작업하던 로직큐브 UI에 적용을 시키자” → “이제 성공했어” → “이거 배터리로도 잘 동작해. 대성공이야.” 이후 다른 납땜 구성/모듈에서 문제가 재발했다. 초기 성공을 최종 모든 모듈의 완전한 핫플러그 보장으로 해석하지 않는다.

초기 실패 측정 TP B 약4V, TP OUT/MT IN/MT OUT 약1.7V. 이후 사용자 값:

```text
TP OUT+ ↔ OUT− : 4V
MT IN+  ↔ IN−  : 4V
MT OUT+ ↔ OUT− : 5V
MT OUT+ ↔ OUT− : 5V
ESP32 5V ↔ GND : 0.4V
```

사용자: 전원 스위치 접촉 불량을 해결한 뒤 정상. 별도 보고에서는 ESP32 불량으로 판단해 교체. 이 진술을 계측으로 확인한 고장률/원인 확정 통계로 쓰지 않는다.

## 불안정성 로그

```text
LogicCube v4.6.1 Stable Modules
[MODULE] Crypto module connected at 0x31
[CRYPTO] XTEA round trip verified
[CRYPTO] SPECK round trip verified
ESP-ROM:esp32s3-20210327
rst:0x1 (POWERON)
[MODULE] Crypto module connected at 0x31
[MODULE] Module disconnected
```

```text
LogicCube v4.6.2 Hotplug Recovery
[MODULE] I2C bus recovered: repeated packet timeout
[DISPLAY] ILI9488 reinitialized after module bus fault
```

사용자는 로그/버튼 반응이 이어져도 화면은 정지했다고 보고했다. reset1 또는 깨진 시리얼만으로 brownout/전원원인을 단정할 수 없다. LCD 재초기화 시도는 완전한 해결 증거가 아니다.

Wi-Fi 식별 모듈: `100µF`만 제거하니 잘 된다고 보고. 돌입전류 저감이라는 해석은 파형 미측정 상태의 가설이다.

## 배터리 표시

```text
[DIAG] battery_valid=0 measured_mv=4595 filtered_mv=0 display_mv=0 percent=0
[DIAG] battery_valid=0 measured_mv=4692 filtered_mv=0 display_mv=0 percent=0
[DIAG] battery_valid=1 measured_mv=4043 filtered_mv=4043 display_mv=4040 percent=80
```

정상화 전/후 표시 경로의 관찰이다. 실측 용량/전류적산과 비교한 잔량 오차는 없다. 충전 중 로그에서도 charge 상태 입력 배선 확인이 없어 충전 아이콘의 성공 근거가 없다.

## IR 재생 실패

사용자: 공기청정기 리모컨 record는 됐지만 replay를 누르면 IR LED가 켜지고 가전은 동작하지 않았다. LED 점등과 가전명령 성공을 분리한다. 일반 LED로 저장 신호를 관찰할 때 한 번 깜빡임은 짧은 프레임의 육안 통합 결과일 수 있으며 IR신호 동일성의 측정은 아니다.

## GPS

```text
LogicCube v5.1.1 GPS Fix Diagnostics
[GPS] UART activity detected on GPIO2
[MODULE] GPS module connected on UART GPIO1/2
[GPS] Valid NMEA stream detected
[GPS FIX] quality=0 satellites=0 hdop=25.5 status=NO_FIX
[GPS] Classroom save rejected: no valid fix
```

5V 연결 실험에서도 위와 같이 NO_FIX라고 보고했다. 위도·경도 획득/교실 좌표 저장/경계 이탈 알람은 성공 기록이 없다. 최신v5.4 소스에서 GPS는 동작 기능으로 남아 있지 않다.

## 오른쪽 포트·최종 IR 납땜

GPIO43/44(TXO/RXO) 포고에서 UART/USB 모드와 인식 문제, 깨진 로그가 발생했다. 이후 GPIO42 SDA/GPIO41 SCL로 이전 요청이 코드에 반영됐다. 최종 IR 조립 NOT FOUND는 사용자 스스로 SDA/SCL을 바꿔 꽂은 것이 원인이었다고 확인했다. HIGH/HIGH 상태 출력만으로 배선이 정상임을 증명하지 않는다.

## 자료 수집 한계

`root-thread-user-text.json`은 PC에 남은 이 스레드의 초기 로컬 저장기록에서 **user text만** 추출한 일부 자료이다. 저장기록에 이미 손상된 한글이 있어 원문을 추측 복원하지 않았다. 이후 대화 전부가 이 JSON에 들어 있는 것은 아니다. 현재 대화에서 확인한 후기 관찰을 본 문서에 별도로 정리했다. 임시 이미지2개는 현재 파일시스템에서 찾지 못해 unavailable-originals에 기록했다. 이미 저장소에 보존된 초기 사진/동영상은 `references/`를 사용한다.
