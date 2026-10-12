# 참고문헌 후보와 인용 범위

아래 공식 자료의 존재와 관련 내용은 2026-10-12 웹 확인. 장치 기능 설명을 뒷받침하는 **1차 기술문헌**이며, 관련연구/교육효과 문헌 조사를 대신하지 않는다. 투고처 양식에 맞춰 접근일/버전/저자를 정리한다. 로컬 프로토타입의 성공은 이 문헌만으로 입증되지 않는다.

1. Espressif Systems. [ESP32-S3 제품 설명](https://www.espressif.com/en/products/socs/esp32-s3). S3의 2.4GHz Wi-Fi 및 BLE 연결 기능 확인. 실제 개발보드의 핀/전원과 N16R8 메모리는 제품/부품별 확인이 필요.
2. Espressif Systems. [ESP32-C5 Series Datasheet](https://documentation.espressif.com/esp32-c5_datasheet_en.html). 2.4/5GHz dual-band Wi-Fi 기능 확인. 현재 프로젝트의 모든 하드웨어 보안기능 활용을 의미하지 않음.
3. Microchip Technology. [ATtiny85 제품 설명](https://www.microchip.com/en-us/product/ATTINY85). Flash8KB/SRAM512B/EEPROM512B/USI 등의 자원 제약 확인.
4. Flipper Devices. [Infrared Flipper File Formats](https://developer.flipper.net/flipperzero/doxygen/infrared_file_format.html). parsed 신호는 프로토콜/주소/명령을 기록하고 raw 형식은 시간열과 frequency/duty_cycle을 저장한다. LogicCube는 envelope 시간열과 고정 nominal38kHz를 사용하므로 주파수/프로토콜 학습이 같은 기능이라고 주장하지 않음.
5. Flipper Devices. [infrared.h source](https://developer.flipper.net/flipperzero/doxygen/infrared_8h_source.html). common carrier38kHz 및 common duty0.33 설정을 확인. LogicCube의 실제 carrier/duty와 비교하려면 계측 필요.
6. Espressif Systems. [ESP32-S3 Hardware Design Guidelines — Product Overview](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32s3/product-overview.html). 시스템 구성 및 설계 문헌 진입점.
7. Espressif Systems. [esptool troubleshooting](https://docs.espressif.com/projects/esptool/en/latest/troubleshooting.html). USB/serial 업로드 실패 진단 자료. 사용자 제공 오류 로그에서 참고 링크가 나온 과거 문헌이며 이번 측정 결과 아님.

Arduino-ESP32 API의 재현 기준은 설치된3.3.12 소스와 프로젝트 include이다. 최신 온라인 문서의 API가 당시 설치본과 같다고 가정하지 않는다. TinyWireS는 저장소의 라이선스와 README를 출처로 유지한다.

Flipper와의 비교는 **저장형식/기술 범위 설명**에 한정한다. 가격·학습효과·신뢰성·범용호환성의 우열 결과는 확보하지 않았다. 향후 관련연구에는 모듈형 교육 플랫폼과 실물 보안 교육 실험의 동료심사 논문을 별도로 검색·검토한다.
