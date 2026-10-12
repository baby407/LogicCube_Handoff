# 모듈 구현 및 통신

## ATtiny85 IR 모듈

주소 0x30, 버전 2. PB3(실제 2번)에 KY-022 수신, PB1(6번)에 1kΩ을 거쳐 S8050 Base. Emitter는 GND, Collector는 IR LED 음극, LED 양극은 3.3V→100Ω으로 연결한다. Base→10kΩ→GND, VCC 실제 8번/RESET 실제 1번 풀업/GND 실제 4번. 상태 LED PB4는 선택사항이며 최종 조립에서 생략했다. 트랜지스터 B/C/E 배열은 실제 구매 부품 데이터시트로 확인한다.

5바이트 상태는 `4C 49 02 flags count`. `0x10` 기록, `0x11` 재생, `0x12` 삭제, 기존 `0x02` 시험 송신. 원시 mark/space를 10µs 단위 uint16로 최대 100개 보관(배열 200바이트), 5초 입력 대기, HIGH 15ms 프레임 간격, 최대 250ms 캡처. EEPROM 사용은 최대 204바이트이며 count/체크 바이트/format 및 마지막 magic 기록으로 불완전 저장을 걸러낸다. 여기의 `recordingCrc()`는 자체 8비트 체크 함수이며 표준 CRC16과 혼동하지 않는다.

현재 코드의 재생은 **저장 프레임 한 번**이다. 과거 문서의 “300ms 간격 두 번”은 현재 동작이 아니다. `send38kHzBurst()`는 13µs HIGH/LOW와 소프트웨어 루프를 이용하므로 실제 반송파/듀티는 실행 오버헤드·클록 오차를 포함해 계측해야 한다. 수신기는 변조된 파형의 envelope를 전달하므로 원래 반송파 주파수를 학습하지 않는다. 고정 nominal 38kHz, 긴/다중 프레임 제한, 캡처 중 인터럽트와 I²C 폴링 영향을 IR 재생 실패의 가능한 요인으로 평가한다. 공기청정기 동작 실패의 원인을 소프트웨어만으로 확정하지 않는다.

## ATtiny85 암호 선택 모듈

주소 0x31, 버전 2. PB3 ADC를 8회 평균하고 25ms 간격 네 번 동일 판정으로 6단 로터리를 선택한다. 패킷은 `4C 43 02 flags selection adcHi adcLo changeCount` 8바이트. 위치는 Caesar/Vigenère/XOR/XTEA/SPECK/LEA이다. 1k/2.2k/4.7k/10k/22k/47kΩ 및 PB3 10kΩ 풀다운의 선택기 회로는 기존 회로 문서에 있다. 최신 6단 로터리 실물 회귀 시험 자료는 없다.

암복호화는 메인 `crypto_engine.h`에서 수행한다. 암호 모듈을 안전한 키 저장소·보안 인증 칩으로 표현하지 않는다. 고정 교육용 키/짧은 입력의 왕복 확인은 암호 강도나 표준 테스트 벡터 검증과 다르다. 과거 XTEA/SPECK 왕복 성공 로그는 해당 교육 데모의 증거이다.

## 기존 ATtiny85 Wi-Fi 식별 모듈

주소 0x32, `LW`, 버전 1. 준비 상태와 선택 LED 명령만 제공한다. 이 모듈 자체에는 Wi-Fi 무선 기능이 없으며 실제 검색은 S3가 수행한다. C5 버전과 같은 표에서 성능을 혼합하지 않는다.

## ESP32-C5 Wi-Fi 모듈

현재 문서상 펌웨어 v14/프로토콜 v6, I²C 주소 0x32, C5 SDA=GPIO0/SCL=GPIO1. S3와 C5의 `wifi_module_protocol.h`는 같은 내용이어야 한다. native ESP-IDF slave v1 API를 사용하며 코어 3.3.12 기준이다. 메인 v5.4.0은 왼쪽/오른쪽 카드 선택에 따라 C5를 제어한다.

- 2.4/5GHz/전체 검색, 순차 두 대역, 최대 60개 결과, SSID/BSSID/RSSI/channel/security.
- 45바이트 레코드, CRC16-CCITT; 기본 bulk는 25+20바이트 두 청크, 오류 시 5바이트 레거시 청크로 복귀.
- AP 생성/중지, 공유기 접속, HTTP 서버, 메시지 수신, TCP/UDP, HTTP GET/POST, 기능 mask, NVS 저장/명시적 복원.
- RPC 길이/작업ID/opcode/payload/CRC16, 바이트별 수신 ACK, 최대 1024바이트. I²C 준비 루프와 네트워크 작업을 FreeRTOS 작업으로 분리.

정확한 명령/예외/타임아웃은 [NETWORK_FEATURES.md](../project/ESP32_C5_WiFi_Module/NETWORK_FEATURES.md), [SCAN_AP_USAGE.md](../project/ESP32_C5_WiFi_Module/SCAN_AP_USAGE.md). 최신 전체 기능은 소스 구현 상태이며 이번에 컴파일·업로드·실물 검증을 수행하지 않았다. HTTP만 지원, TLS/NAT/OTA 없음. feature mask는 사용자 인증이 아니며 NVS 암호화를 구현하지 않았다.

## GPS 및 라디오

과거 GPS는 GPIO2 RX, 9600baud UART로 유효 NMEA 수신을 확인했지만 `quality=0 satellites=0 status=NO_FIX`가 기록되어 좌표 획득·지오펜싱 성공은 없다. 현재 v5.4.0 소스는 GPIO1/2를 I²C로 계속 사용하며 GPS UART 처리/화면은 없다. GPS는 역사적 실험과 향후 과제로 기록한다. FM/RDS 라디오도 과거 회로 설계가 있으며 현재 수신 UI/펌웨어 검증은 없다.
