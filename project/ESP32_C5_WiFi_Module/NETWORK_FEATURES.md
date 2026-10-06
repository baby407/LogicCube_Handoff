# C5 전체 기능 — 펌웨어 v14 / 프로토콜 v6

메인 v5.4.0과 C5 v14를 각각 업로드한다. 두 스케치 폴더의 새 `.h` 파일도 함께 필요하다.
Arduino-ESP32 3.3.12의 기본 WiFi, Network, WebServer, HTTPClient, Preferences 라이브러리를 사용한다.
이번 변경은 소스 검토만 수행했다. 컴파일, 업로드, 실물 동작은 미검증이다.

## 미리 구현한 전체 기능

| 분류 | 기능 | 실행 / 설정 방법 |
|---|---|---|
| 모듈 | I2C 0x32 식별, 버전 확인, 왼쪽/오른쪽 선택 | 기존 메인 자동 감지 |
| 무선 초기화 | 부팅 시 RF 꺼짐, 명령 이후에만 초기화 | 기본 동작 |
| 검색 | 2.4GHz / 5GHz / 전체 대역 검색 | 기존 WiFi 화면 |
| 검색 | 두 대역 순차 검색, 최대 60개 결과, 동일 SSID의 다른 AP 유지 | 기존 결과 화면 |
| 검색 | SSID, BSSID, RSSI, 채널, 보안 종류 조회 | 기존 결과 / 상세 화면 |
| 검색 | active 최소·최대 시간, passive 시간, 저장 결과 제한 1~60개 변경 | `:scan` / RPC 24 |
| AP | 2.4GHz / 5GHz AP 생성·중지 | 기존 WiFi 화면 |
| AP | SSID, 비밀번호, 채널, 최대 1~4명, 숨김 설정 | `:ap` / RPC 4; 다음 생성부터 적용 |
| AP | DHCP / 192.168.4.1, 실제 채널·접속자 수 확인 | 기존 AP 상태 |
| 접속 | 저장된 SSID·비밀번호로 공유기 접속 | Network Tools / `:sta`, `:join` |
| 접속 | 2.4 / 5 / 자동 대역 선택, 자동 재접속 | `:sta`; 최초 연결 제한 20초 |
| 접속 | 연결 해제, 연결 상태와 IP 조회 | Network Tools / `:status` |
| 웹서버 | HTTP 서버 시작·중지, 기본 홈페이지 | Network Tools / `:web` |
| 웹서버 | `/status` JSON 상태 조회 | 휴대폰·PC 브라우저 |
| 웹서버 | `/message` POST로 메시지 받기, 메인에서 읽기 | Network Tools / RPC 18 |
| TCP | 설정한 호스트·포트 연결 / 닫기 | Network Tools / `:endpoint`, `:tcp` |
| TCP | 텍스트 또는 바이너리 전송, 수신 버퍼 읽기 | `:tcp send`, `:tcp read`, RPC |
| UDP | 로컬 포트 열기 / 닫기, 대상 호스트·포트로 송신 | Network Tools / `:udp`, RPC |
| UDP | 데이터그램 수신 | Network Tools / `:udp read` |
| HTTP 클라이언트 | GET / POST, 상태 코드·응답 본문 조회 | `:get`, `:post`; Network Tools GET은 설정 endpoint의 `/` |
| 정책 | 스캔/AP/접속/웹/TCP/UDP/HTTP 기능별 허용·차단 | `:features` / RPC 20 |
| 설정 | C5 NVS에 설정 저장 / 명시적 복원 / 초기화 | `:save`, `:load`, `:reset` |
| 중지 | 웹·소켓·접속·AP 중지, RF 끄기 | Network Tools Stop all / `:stop` |
| 통신 | 요청 CRC16, 순서 ACK, 응답 CRC16, 작업 ID·오류 조회 | 프로토콜 자동 처리 |
| 처리 | DNS·접속·HTTP·웹서버 작업을 별도 FreeRTOS 작업에서 처리 | I2C 루프와 분리 |

## 현재 범위와 제한

- AP와 공유기 접속은 별도 모드이다. 공유기 접속은 기존 AP를 중지한다. AP+STA 동시 사용/NAT/인터넷 공유는 구현하지 않았다.
- STA / 웹 / UDP 사용 중 스캔이나 AP 모드를 바꾸려면 먼저 `Stop all networking`을 실행한다.
- 웹서버는 상태 조회와 메시지 수신만 제공한다. 원격 펌웨어 업데이트·원격 설정 변경은 제공하지 않는다.
- HTTP는 평문 `http://`만 지원한다. HTTPS/TLS 인증서 검증, MQTT, OTA/I2C 펌웨어 업데이트는 아직 구현하지 않았다.
- TCP 연결 1개, UDP 소켓 1개, 웹서버 포트 80. 요청·응답 데이터 최대 1024바이트. TCP 대용량 데이터는 여러 번 나눠 송수신한다.
- HTTP 응답은 앞 2바이트가 HTTP 상태 코드 LE, 본문 최대 1022바이트. 초과하면 부분 데이터와 오류 8을 반환한다.
- UDP의 1024바이트 초과 데이터그램은 앞부분만 반환하고 나머지는 버리며 오류 8을 반환한다. 웹 메시지는 최신 1개만 보관한다.
- AP 채널: 한국 설정, 2.4GHz 1~13 / 5GHz 36·40·44·48. 변경한 AP 대역과 다른 대역으로 생성하면 기본 채널 6 또는 36을 쓴다.
- 웹서버 주소는 AP에서 `http://192.168.4.1`, STA에서 LCD의 할당 IP. 같은 네트워크에서 접속한다. 자동 인터넷 연결 기능은 없다.
- LCD에는 실행 메뉴를 제공한다. 긴 SSID·비밀번호·주소 편집은 현재 메인 시리얼 입력을 사용한다. 향후 메인 입력 화면으로 옮겨도 C5 재업로드가 필요 없다.
- `:load`는 명시적 복원이다. 전원 재인가 후 자동 복원·자동 접속하지 않는다. 메인 부팅 정책에서 필요할 때 호출한다.
- 비밀번호를 시리얼에 출력하지 않는다. NVS 암호화는 활성화하지 않았으므로 저장된 설정이 암호화되어 있다고 가정하면 안 된다.
- 명령의 전체 기능 차단은 실행 제어이며 사용자 인증/접근권한 체계가 아니다. 기능 제한 변경 시 기존 네트워크 서비스도 중지한다.
- 현재 AP 패널은 v6에서 사용자 지정 자격 증명을 대신해 `Configured in C5`를 표시한다. 기본 이름은 LogicCube-C5-2G / LogicCube-C5-5G, 기본 암호는 LogicCube123이다.

## 메인 시리얼 명령

메인 S3의 시리얼 모니터 115200 baud, 줄바꿈을 사용한다. `:`로 시작하는 줄은 버튼 단축키로 해석하지 않는다.
선택된 카드의 C5를 제어한다. 두 C5가 있으면 원하는 쪽을 먼저 선택해 연다.
각 설정 명령 이후 `[C5 NET] Done`을 확인하고 다음 명령을 보낸다.

```text
:sta 0|YOUR_SSID|YOUR_PASSWORD
:join
:status
:web start
:web stop
:endpoint 192.168.0.10|9000|3000
:tcp open
:tcp send HELLO
:tcp read
:tcp close
:udp open
:udp send HELLO
:udp read
:udp close
:get http://192.168.0.10:8080/status
:post http://192.168.0.10:8080/message|HELLO
:scan 35|100|160
:ap 2|36|4|0|LogicCube-Lab|LogicCube123
:features 127
:save
:stop
:load
:reset
```

- `sta`: band `0=자동, 1=2.4GHz, 2=5GHz`; SSID 최대 32바이트, 비밀번호 최대 63바이트, 개방형 네트워크는 비밀번호 빈칸.
- `endpoint`: 호스트 최대 127바이트, 대상 포트 1~65535, socket/HTTP timeout 100~5000ms.
- `udp open`: 기본 로컬 포트 1024. 다른 로컬 포트는 RPC 12를 사용한다.
- `ap`: band|channel|clients|hidden|ssid|password. 빈 SSID는 기본 이름, 빈 password는 개방형 AP. 보호 AP 암호는 8~63바이트.
- `features`: 비트 합. Scan=1, AP=2, STA=4, Web=8, TCP=16, UDP=32, HTTP=64. 127=전체, 3=스캔+AP만, 0=전체 차단.
- 수신 데이터는 `data_hex=`로 출력된다. 요청 문자열을 그대로 echo하지 않는다.
- `|`가 포함된 SSID·암호·본문 또는 바이너리는 아래 RPC hex 명령으로 전달한다.

## 확장 RPC 명령 — 향후 메인 업데이트용

`:rpc OP_HEX PAYLOAD_HEX` 형식. payload 없는 명령은 OP_HEX만 입력한다.
모든 정수는 LE, 문자열 길이는 UTF-8 바이트 기준이다. 설정은 별도 명령으로 저장하기 전까지 RAM에만 적용된다.

| OP hex / decimal | 기능 | Payload |
|---|---|---|
| 01 / 1 | ConfigureStation | band u8, ssidLen u8, passLen u8, SSID, password |
| 02 / 2 | ConnectStation | 없음 |
| 03 / 3 | DisconnectStation | 없음; 네트워크 서비스와 RF 중지 |
| 04 / 4 | ConfigureAP | band, channel, clients, hidden, ssidLen, passLen 각 u8 + 문자열 |
| 05 / 5 | ConfigureEndpoint | port u16, timeout u16, hostLen u8, host |
| 06 / 6 | StartWeb | 없음 |
| 07 / 7 | StopWeb | 없음 |
| 08 / 8 | OpenTCP | 없음 |
| 09 / 9 | SendTCP | 최대 1024바이트 데이터 |
| 0A / 10 | ReadTCP | 최대 수신 길이 u16, 1~1024; 현재 available 데이터만 읽음 |
| 0B / 11 | CloseTCP | 없음 |
| 0C / 12 | OpenUDP | local port u16 |
| 0D / 13 | SendUDP | 최대 1024바이트 데이터 |
| 0E / 14 | ReadUDP | 없음; 데이터그램 없으면 0바이트 |
| 0F / 15 | CloseUDP | 없음 |
| 10 / 16 | HTTPGet | urlLen u16 + URL; 빈 payload는 저장 endpoint의 `/` |
| 11 / 17 | HTTPPost | urlLen u16 + URL + body; 합계 최대 1024바이트 |
| 12 / 18 | ReadWebMessage | 없음; 읽은 메시지는 삭제 |
| 13 / 19 | StopNetwork | 없음 |
| 14 / 20 | SetFeatures | 기능 mask u16; 서비스 중지 후 적용 |
| 15 / 21 | SaveConfiguration | 없음 |
| 16 / 22 | LoadConfiguration | 없음; RF를 중지한 상태에서 사용 |
| 17 / 23 | ResetConfiguration | 없음; 네트워크 중지, NVS 삭제, 기본 설정 |
| 18 / 24 | ConfigureScan | activeMin u16, activeMax u16, passive u16 (ms); 선택적으로 resultLimit u8 추가, 1~60 |

오류: 0=정상, 1=입력 오류, 2=CRC, 3=사용 불가/작업 충돌, 4=정책 차단,
5=미접속, 6=네트워크/NVS I/O 실패, 7=시간 초과, 8=크기 초과.

### I2C 전송

1. `0x60`을 보내고 5바이트 ACK `LR 00 00 00` 확인.
2. `[lengthLE16, transactionID, opcode, payload, CRC16LE]`의 각 바이트를 개별 I2C write로 전송한다.
   length는 ID+opcode+payload+CRC의 길이. CRC는 ID+opcode+payload에 대한 CRC16-CCITT이다.
3. 매 바이트마다 5바이트 `LR countLo countHi error`를 읽어 누락·중복 여부를 확인한다. 중간 실패 시 5초 동안 쓰지 않아 프레임을 만료시킨 뒤 새 요청을 시작한다.
4. `0x62`로 25바이트 상태를 조회한다: `LN state error id lengthLE16 maskLE16 staState ip[4] tcp web udp capabilitiesLE16 outputCRCLE16 reserved[4]`.
5. state 3=완료 / 4=오류일 때, 결과를 `0xC0 + chunkIndex`로 각각 25바이트 읽는다. 결과 길이만 복사하고 CRC를 확인한다.

기존 0x20~0x27 검색/AP 명령과 0x40/0x50/0x80 검색 결과 명령을 유지한다.
긴 요청은 바이트마다 ACK를 확인하므로 설정·제어 용도이다. 고속 실시간 스트리밍 인터페이스는 아니다.
