# LogicCube main demo — first-generation WiFi module

Open `LogicCube_main_Demo.ino` and upload to the main ESP32-S3, not the ATtiny85 or C5.
Use the same ESP32-S3 board, display wiring, USB and PSRAM settings as LogicCube_main.

## Behavior
- A first-generation ATtiny85 WiFi identity module (I2C 0x32, protocol v1) opens the same six-row WiFi tools menu as C5 on either pogo port.
- Scan band, Start Scan, View Results, AP band, Create/Stop AP and Network Tools remain in the same positions.
- First-generation scanning uses the main S3 radio and real 2.4 GHz networks. Both Bands scans the supported 2.4 GHz band only. Selecting 5 GHz alone reports scan failure; no networks are invented.
- First-generation Create AP uses the main S3, 2.4 GHz channel 6. SSID LogicCube-C5-2G; password LogicCube123. Scanning stops this AP, matching the menu description. Removing the module stops the demo AP.
- The right-hand panel labels the first-generation backend DEMO / S3 2.4 GHz ONLY. A 5 GHz AP request shows 5 GHz REQUIRES C5.
- Network Tools opens the same 15-item menu; first-generation actions display Requires C5 and do not send unsupported commands to the ATtiny85.
- A real C5 keeps its existing I2C scan/AP/network behavior. Reported protocol versions are never changed to impersonate C5.

The original LogicCube_main and both module firmwares were left untouched.
Validation: source routing/capability checks only; compilation, upload and hardware testing are left to the user.
