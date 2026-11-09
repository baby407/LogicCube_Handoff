# LogicCube main demo — first-generation WiFi and external BLE modules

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

## External BLE module (v5.5.0)

- ESP32-C3-DevKitM-1: SDA GPIO4 / SCL GPIO5, I2C address 0x33.
- Upload `../ESP32_C3_BLE_Module/ESP32_C3_BLE_Module.ino` to C3. This demo sketch is for the main ESP32-S3.
- Either pogo slot identifies the C3 as **BLE Module**. Open **Start BLE Scan** or **View BLE Results**.
- External scans show **C3 BLE Scan**, with names, addresses and RSSI; up to 20 results are transferred with CRC and generation checks. Results in C3 RAM are lost on power-off.
- The existing BLE Scan menu prefers an attached C3 and otherwise uses the S3 radio. Module-origin scans do not silently fall back to S3 after disconnect.
- Asynchronous polling/transfer preserves main input handling. The two BLE headers match the standard main version.
- Keep the short ESP32 GND–LCD GND connection that passed the battery display diagnostic.

The first-generation WiFi scan/AP implementations, WiFi tools panel and C5 network command guards were preserved. Standard LogicCube_main and C3 firmware sources were not modified by the demo integration.

Validation: actual demo probe/transfer and renderer host tests passed, including legacy WiFi menu routing on both slots. Build and upload status is recorded in `../output/demo-ble/build-verification.json`; physical upload and BLE/pogo testing are separate.

For C3/main board options and cold-power connection steps, see [BLE upload instructions](../ESP32_C3_BLE_Module/README.md). Choose **LogicCube_main_Demo.ino** instead of LogicCube_main.ino when using this variant.

2026-11-07 build verified with Arduino-ESP32 3.3.12: Flash 1,279,527 / 1,310,720 bytes (97%); RAM 90,808 / 327,680 bytes. Compilation/link and host tests passed. No physical upload was performed.
