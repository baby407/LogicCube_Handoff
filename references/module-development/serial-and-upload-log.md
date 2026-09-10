# 모듈 개발 로그 발췌

사용자가 대화에서 제공한 로그를 상태 판단에 필요한 범위로 보존한다.

## ATtiny85 정상 업로드 사례

```text
Device signature = 1E 93 0B (ATtiny85)
Erased chip
Reading 1760 bytes for flash
Writing 1760 bytes to flash
Writing | ################################################## | 100%
1760 bytes of flash written
Avrdude done. Thank you.
```

이는 `ATtiny85_IR_Module.ino` 업로드 성공 사례다.

## ATtiny85 통신 실패 사례

```text
Device signature = 00 00 FF
Device signature = FF 00 FF
Device signature = 00 FF 00
Error: expected signature for ATtiny85 is 1E 93 0B
Failed programming: uploading error: exit status 1
```

컴파일은 완료됐지만 장치 서명이 틀렸으므로 업로드 성공이 아니다. ISP 배선·접촉 또는 주변 회로 간섭 상태로 기록한다.

## Crypto 모듈 컴파일 출력

```text
Sketch uses 2184 bytes (26%) of program storage space. Maximum is 8192 bytes.
Global variables use 112 bytes (21%) of dynamic memory, leaving 400 bytes for local variables. Maximum is 512 bytes.
```

이 두 줄은 컴파일 성공만 나타낸다. 같은 실행에서 올바른 장치 서명과 flash written이 있어야 업로드 성공이다.

## IR 포고핀 단독 시험 성공

```text
CONNECTED  version=1  IR=IDLE  events=0  TX=READY
IR test command sent
CONNECTED  version=1  IR=IDLE  events=0  TX=TESTED
```

사용자는 `t` 전송 시 IR LED가 신호를 보내고 KY-022의 내장 LED가 함께 깜빡이는 것을 확인했다.

## Crypto 현재 실물 증상

```text
UNO D10 → ATtiny85 1번
UNO D11 → ATtiny85 5번
UNO D12 → ATtiny85 6번
UNO D13 → ATtiny85 7번
```

위 ISP 신호선이 연결되어 있을 때만 메인 UI에 Crypto Module이 나타난다고 보고됐다. 최종 모듈은 UNO 없이 동작해야 하므로 독립 동작 미완료 상태다.
