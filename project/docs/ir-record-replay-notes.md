# IR 녹화·재생 동작과 검증 기준

## LogicCube v2 현재 방식

- KY-022의 복조된 LOW/HIGH 간격을 최대 100개까지 10µs 단위로 기록한다.
- 기록은 CRC와 함께 ATtiny85 EEPROM 슬롯 1에 저장한다.
- 재생은 LOW 구간을 고정 38kHz 반송파로 출력하고 HIGH 구간은 같은 시간만큼 쉰다.
- 저장 프레임은 300ms 간격으로 두 번 재생한다.
- 일반 LED의 육안 점멸은 송신 경로의 간이 확인일 뿐, 타이밍 정확도나 대상 기기 인식의 증거는 아니다.

## 사람이 두 번 깜빡이는 것을 보는 시험

가시광 LED 상태 표시는 IR 파형 출력과 분리한다.

```text
일반 LED ON  200ms
일반 LED OFF 200ms
일반 LED ON  200ms
일반 LED OFF
```

실제 IR 재생 성공 여부는 KY-022 수신 출력, 로직 분석기 또는 대상 가전의 반응으로 확인한다.

## Flipper Zero 참고 방식

Flipper Zero는 두 저장 방식을 함께 사용한다.

1. 알려진 프로토콜은 `parsed` 형식으로 프로토콜, 주소와 명령을 저장하고 재생할 때 다시 인코딩한다.
2. 해석되지 않는 신호는 `raw` 형식으로 반송파 주파수, 듀티비와 마이크로초 단위 타이밍을 저장해 그대로 재생한다.

공식 형식 문서에서 RAW 타이밍은 최대 1024개이며 일반적인 반송파 예시는 38kHz, 듀티비는 약 0.33이다.

- 공식 IR 읽기 문서: https://docs.flipper.net/zero/infrared/read
- 공식 IR 파일 형식: https://github.com/flipperdevices/flipperzero-firmware/blob/dev/documentation/file_formats/InfraredFileFormats.md

## LogicCube 후속 개선 후보

- NEC 등 자주 쓰는 프로토콜은 parsed 형식으로 저장하고 해석 실패 시 RAW로 전환한다.
- RAW 데이터에 반송파 주파수와 듀티비를 포함한다.
- 100개인 RAW 타이밍 버퍼를 RAM·EEPROM 범위 안에서 늘리거나 압축한다.
- 상태 표시용 가시 LED 점멸과 실제 IR 송신을 별도 동작으로 구분한다.
