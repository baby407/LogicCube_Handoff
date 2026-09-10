# LogicCube ATtiny85 IR 서브 모듈 브레드보드 제작

## 1단계: IR 수신 확인

ATtiny85는 홈 또는 점이 위쪽을 향하도록 브레드보드 중앙 홈에 꽂는다.

| ATtiny85 실제 핀 | 기능 | 연결 |
| --- | --- | --- |
| 1 | RESET/PB5 | 10kΩ을 거쳐 3.3V |
| 2 | PB3 | KY-022의 `S` |
| 3 | PB4 | 220Ω~1kΩ → 표시 LED 긴 다리 |
| 4 | GND | GND 및 표시 LED 짧은 다리 |
| 5 | PB0/SDA | 2단계에서 포고핀 SDA |
| 6 | PB1 | 2단계에서 IR 송신 제어 |
| 7 | PB2/SCL | 2단계에서 포고핀 SCL |
| 8 | VCC | 3.3V |

KY-022는 기판에 인쇄된 글자를 기준으로 연결한다.

| KY-022 표기 | 연결 |
| --- | --- |
| `S` | ATtiny85 실제 2번 핀(PB3) |
| `+` | 3.3V |
| `-` | GND |

ATtiny85 실제 8번과 4번 핀 사이에 0.1µF 세라믹 캐패시터를 최대한 가깝게 연결한다.

`ATtiny85_IR_Receiver_Test.ino`를 `Arduino as ISP`로 업로드한다. 업로드 후 TV 리모컨을 KY-022로 향하고 버튼을 누르면 외부 표시 LED가 깜빡인다.

## 2단계: 포고핀 I2C 연결

수신 테스트가 성공한 뒤 아래 네 선을 포고핀 규격으로 사용한다.

| 포고핀 | ESP32-S3 | ATtiny85 |
| --- | --- | --- |
| 1 | 3.3V | 실제 8번 VCC |
| 2 | GND | 실제 4번 GND |
| 3 | GPIO1 SDA | 실제 5번 PB0/SDA |
| 4 | GPIO2 SCL | 실제 7번 PB2/SCL |

SDA와 SCL에는 각각 4.7kΩ 풀업 저항을 3.3V에 연결한다. 풀업은 메인 보드 쪽에 한 세트만 둔다.

## 3단계: 940nm IR 송신 회로

IR LED는 ATtiny85 핀에서 직접 구동하지 않고 S8050 NPN 트랜지스터로 구동한다.

```text
ATtiny85 실제 6번 PB1 → 1kΩ → S8050 Base
S8050 Emitter → GND
S8050 Collector → IR LED 짧은 다리(-)
3.3V → 100Ω → IR LED 긴 다리(+)
S8050 Base → 10kΩ → GND
```

구매한 TO-92 S8050은 부품의 평평한 면을 정면으로 보았을 때 데이터시트의 Emitter/Base/Collector 순서를 다시 확인한 뒤 꽂는다. 제조사에 따라 같은 외형의 핀 배열이 다를 수 있다.

처음에는 IR LED 한 개만 사용한다. 송신 펌웨어를 올린 뒤 휴대전화 전면 카메라로 보면 송신 순간 IR LED가 흰색 또는 보라색으로 깜빡이는 것을 확인할 수 있다.

## 전원 주의사항

UNO로 프로그래밍할 때는 ATtiny85를 ESP32 및 포고핀 회로에서 분리한다. UNO의 5V와 LogicCube의 3.3V를 동시에 연결하지 않는다. 업로드가 끝나면 UNO의 5V, GND, D10, D11, D12, D13 연결을 모두 제거하고 LogicCube의 3.3V로 동작시킨다.
