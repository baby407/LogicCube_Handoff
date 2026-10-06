// LogicCube C5 dual-band WiFi scanner/AP. Arduino-ESP32 3.3.12, USB CDC disabled.
// Native IDF slave driver; SDA GPIO0, SCL GPIO1, 0x32.
#include <Arduino.h>
#include <WiFi.h>
#include "driver/i2c_slave.h"
#include "hal/i2c_ll.h"
#include "esp_err.h"
#include "esp_wifi.h"
#include "wifi_module_protocol.h"

#if !CONFIG_IDF_TARGET_ESP32C5
#error Select ESP32C5 Dev Module.
#endif
#if CONFIG_I2C_ENABLE_SLAVE_DRIVER_VERSION_2
#error Requires the slave v1 API bundled with ESP32 core 3.3.12.
#endif

constexpr uint8_t MODULE_ADDRESS = 0x32;
constexpr int SDA_PIN = 0;
constexpr int SCL_PIN = 1;
constexpr const char *WIFI_COUNTRY_CODE = "KR";
i2c_slave_dev_handle_t slaveHandle = nullptr;
bool i2cReady = false;
volatile bool radioReady = false;
volatile uint32_t readRequests = 0;
volatile uint32_t writeRequests = 0;
volatile bool receiveCompleted = false;
volatile uint8_t receivedCommand = 0;
uint8_t commandRx = 0;
uint8_t reply[LogicCubeWiFi::BulkPacketBytes] = {};
uint8_t replyLength = LogicCubeWiFi::PacketBytes;
uint8_t records[LogicCubeWiFi::MaxResults][LogicCubeWiFi::RecordBytes] = {};
LogicCubeWiFi::State scanState = LogicCubeWiFi::Idle;
uint8_t resultCount = 0;
uint16_t resultTotal = 0;
bool scanStartPending = false;
bool scanContinuation = false;
unsigned long scanStartedMs = 0;
unsigned long fullScanStartedMs = 0;
uint8_t scanBand = LogicCubeWiFi::BothBands;
uint8_t scanPhaseBand = LogicCubeWiFi::Band2G;
uint8_t selectedRecord = 0;
wifi_ap_record_t scanPool[2][LogicCubeWiFi::MaxResults] = {};
uint8_t poolCounts[2] = {};
uint16_t scanBandTotals[2] = {};
uint8_t apBand = LogicCubeWiFi::Band2G;
uint8_t apChannel = 0;
LogicCubeWiFi::APState apState = LogicCubeWiFi::APOff;
uint8_t apPendingCommand = 0;
#include "c5_network.h"

bool IRAM_ATTR onSlaveStretch(i2c_slave_dev_handle_t handle,
                             const i2c_slave_stretch_event_data_t *event, void *context) {
  if (event->stretch_cause == I2C_SLAVE_STRETCH_CAUSE_ADDRESS_MATCH) ++readRequests;
  return false;
}

bool IRAM_ATTR onSlaveReceive(i2c_slave_dev_handle_t handle,
                             const i2c_slave_rx_done_event_data_t *event, void *context) {
  // Copy before loop re-arms the buffer. No radio/API/String work in ISR.
  receivedCommand = commandRx;
  if (commandRx != 0) ++writeRequests;
  receiveCompleted = true;
  return false;
}

void buildStatusReply() {
  reply[0] = 0x4C;
  reply[1] = 0x53;
  reply[2] = ((uint8_t)scanState << 6) | resultCount;
  reply[3] = (uint8_t)resultTotal;
  reply[4] = (uint8_t)(resultTotal >> 8);
}

void buildReply(uint8_t command) {
  memset(reply, 0, sizeof(reply));
  replyLength = LogicCubeWiFi::PacketBytes;
  if (handleNetworkCommand(command)) return;
  if (command == LogicCubeWiFi::StartScan || command == LogicCubeWiFi::StartScan2G ||
      command == LogicCubeWiFi::StartScan5G) {
    if (!networkFeature(LogicCubeWiFi::FeatureScan) || networkOwnsRadio || networkState == LogicCubeWiFi::NetBusy) {
      scanState = LogicCubeWiFi::Failed;
      buildStatusReply();
      return;
    }
    if (scanState != LogicCubeWiFi::Busy) {
      scanBand = command == LogicCubeWiFi::StartScan2G ? LogicCubeWiFi::Band2G :
                 command == LogicCubeWiFi::StartScan5G ? LogicCubeWiFi::Band5G : LogicCubeWiFi::BothBands;
      scanPhaseBand = scanBand == LogicCubeWiFi::Band5G ? LogicCubeWiFi::Band5G : LogicCubeWiFi::Band2G;
      memset(poolCounts, 0, sizeof(poolCounts));
      memset(scanBandTotals, 0, sizeof(scanBandTotals));
      selectedRecord = 0;
      scanContinuation = false;
      fullScanStartedMs = millis();
      scanState = LogicCubeWiFi::Busy;
      resultCount = 0;
      resultTotal = 0;
      scanStartPending = true;
    }
    buildStatusReply();
  } else if (command == LogicCubeWiFi::ReadStatus) {
    buildStatusReply();
  } else if (command == LogicCubeWiFi::StartAP2G || command == LogicCubeWiFi::StartAP5G ||
             command == LogicCubeWiFi::StopAP || command == LogicCubeWiFi::ReadAPStatus) {
    if (command != LogicCubeWiFi::ReadAPStatus && scanState != LogicCubeWiFi::Busy &&
        !networkOwnsRadio && networkState != LogicCubeWiFi::NetBusy &&
        (command == LogicCubeWiFi::StopAP || networkFeature(LogicCubeWiFi::FeatureAP))) {
      apPendingCommand = command;
      apState = LogicCubeWiFi::APStarting;
    }
    const bool rejected = command != LogicCubeWiFi::ReadAPStatus &&
        (networkOwnsRadio || networkState == LogicCubeWiFi::NetBusy || scanState == LogicCubeWiFi::Busy ||
         (command != LogicCubeWiFi::StopAP && !networkFeature(LogicCubeWiFi::FeatureAP)));
    // AP status: 'L','A', state, connected clients, actual channel.
    reply[0] = 0x4C;
    reply[1] = 0x41;
    reply[2] = rejected ? LogicCubeWiFi::APFailed : apState;
    reply[3] = apState == LogicCubeWiFi::APRunning ? WiFi.softAPgetStationNum() : 0;
    reply[4] = apChannel;
  } else if (command >= LogicCubeWiFi::SelectRecord && command < LogicCubeWiFi::LastRecord) {
    selectedRecord = command - LogicCubeWiFi::SelectRecord;
    reply[0] = 0x4C;
    reply[1] = 0x52;
    reply[2] = selectedRecord;
  } else if (command >= LogicCubeWiFi::FirstBulkChunk &&
             command < LogicCubeWiFi::FirstBulkChunk + LogicCubeWiFi::BulkChunks) {
    const uint8_t chunk = command - LogicCubeWiFi::FirstBulkChunk;
    replyLength = LogicCubeWiFi::bulkChunkBytes(chunk);
    if (scanState == LogicCubeWiFi::Complete && selectedRecord < resultCount)
      memcpy(reply, records[selectedRecord] + chunk * LogicCubeWiFi::BulkPacketBytes, replyLength);
  } else if (command >= LogicCubeWiFi::FirstChunk && command < LogicCubeWiFi::LastChunk) {
    const uint8_t chunk = command - LogicCubeWiFi::FirstChunk;
    if (scanState == LogicCubeWiFi::Complete && selectedRecord < resultCount)
      memcpy(reply, records[selectedRecord] + chunk * LogicCubeWiFi::PacketBytes, LogicCubeWiFi::PacketBytes);
  } else {
    reply[0] = 0x4C;
    reply[1] = 0x57;
    reply[2] = LogicCubeWiFi::Version;
    reply[3] = 0x01 | (scanState == LogicCubeWiFi::Busy ? 0x02 : 0) |
               (scanState == LogicCubeWiFi::Failed ? 0x04 : 0) |
               (apState == LogicCubeWiFi::APRunning ? 0x08 : 0);
    reply[4] = resultCount;
    if (command == 0x01) Serial.println("[C5] Connection test received");
  }
}

uint8_t encodeSecurity(wifi_auth_mode_t auth) {
  switch (auth) {
    case WIFI_AUTH_OPEN: return LogicCubeWiFi::Open;
    case WIFI_AUTH_WEP: return LogicCubeWiFi::Wep;
    case WIFI_AUTH_WPA_PSK: return LogicCubeWiFi::Wpa;
    case WIFI_AUTH_WPA2_PSK: return LogicCubeWiFi::Wpa2;
    case WIFI_AUTH_WPA_WPA2_PSK: return LogicCubeWiFi::WpaMixed;
    case WIFI_AUTH_WPA3_PSK:
    case WIFI_AUTH_WPA2_WPA3_PSK: return LogicCubeWiFi::Wpa3;
    case WIFI_AUTH_WPA2_ENTERPRISE: return LogicCubeWiFi::Enterprise;
    default: return LogicCubeWiFi::Other;
  }
}

void saveScanResults(int count) {
  // Scan each band explicitly and retain independent BSSID/channel records.
  for (int index = 0; index < count; ++index) {
    const wifi_ap_record_t *ap = (const wifi_ap_record_t *)WiFi.getScanInfoByIndex(index);
    if (!ap) continue;
    const uint8_t band = ap->primary > 14 ? 1 : 0;
    if ((scanPhaseBand == LogicCubeWiFi::Band2G && band != 0) ||
        (scanPhaseBand == LogicCubeWiFi::Band5G && band != 1)) {
      Serial.printf("[C5 WIFI] Unexpected channel %u in %s scan\n", ap->primary,
                    LogicCubeWiFi::bandText(scanPhaseBand));
      continue;
    }
    ++scanBandTotals[band];
    for (uint8_t slot = 0; slot < LogicCubeWiFi::MaxResults; ++slot) {
      if (slot >= poolCounts[band] || ap->rssi > scanPool[band][slot].rssi) {
        const int end = min((int)poolCounts[band], (int)LogicCubeWiFi::MaxResults - 1);
        for (int move = end; move > slot; --move)
          scanPool[band][move] = scanPool[band][move - 1];
        scanPool[band][slot] = *ap;
        if (poolCounts[band] < LogicCubeWiFi::MaxResults) ++poolCounts[band];
        break;
      }
    }
  }
  WiFi.scanDelete();
  Serial.printf("[C5 WIFI] %s phase complete: found=%d time_ms=%lu\n",
                LogicCubeWiFi::bandText(scanPhaseBand), count, millis() - scanStartedMs);
  if (scanBand == LogicCubeWiFi::BothBands && scanPhaseBand == LogicCubeWiFi::Band2G) {
    scanPhaseBand = LogicCubeWiFi::Band5G;
    scanContinuation = true;
    scanStartPending = true;
    return;
  }
  resultTotal = scanBandTotals[0] + scanBandTotals[1];
  uint8_t taken[2] = {};
  resultCount = 0;
  memset(records, 0, sizeof(records));
  while (resultCount < networkConfig.resultLimit &&
         (taken[0] < poolCounts[0] || taken[1] < poolCounts[1])) {
    // Alternate bands; spare capacity is filled from the other band.
    uint8_t band = resultCount % 2;
    if (taken[band] >= poolCounts[band]) band = 1 - band;
    const wifi_ap_record_t *ap = &scanPool[band][taken[band]++];
    uint8_t *record = records[resultCount++];
    const uint8_t length = (uint8_t)strnlen((const char *)ap->ssid, 32);
    memcpy(record, ap->ssid, length);
    memcpy(record + 32, ap->bssid, 6);
    const int16_t rssi = ap->rssi;
    record[38] = (uint8_t)rssi;
    record[39] = (uint8_t)((uint16_t)rssi >> 8);
    record[40] = ap->primary;
    record[41] = encodeSecurity(ap->authmode);
    record[42] = length;
    const uint16_t crc = LogicCubeWiFi::crc16(record, 43);
    record[43] = (uint8_t)crc;
    record[44] = (uint8_t)(crc >> 8);
  }
  scanState = LogicCubeWiFi::Complete;
  Serial.printf("[C5 WIFI] Scan complete: requested=%s raw_2G=%u raw_5G=%u total=%u stored=%u (2G=%u 5G=%u)\n",
                LogicCubeWiFi::bandText(scanBand), scanBandTotals[0], scanBandTotals[1], resultTotal,
                resultCount, taken[0], taken[1]);
  Serial.printf("[C5 WIFI] Radio scan total_ms=%lu\n", millis() - fullScanStartedMs);
}

bool startScanRadio() {
  Serial.println("[C5 WIFI] Starting radio on scan request");
  const bool started = WiFi.mode(WIFI_STA);
  const wifi_band_mode_t bandMode = scanPhaseBand == LogicCubeWiFi::Band2G ? WIFI_BAND_MODE_2G_ONLY : WIFI_BAND_MODE_5G_ONLY;
  radioReady = started && esp_wifi_set_country_code(WIFI_COUNTRY_CODE, false) == ESP_OK && WiFi.setBandMode(bandMode);
  wifi_band_mode_t actualBandMode = WIFI_BAND_MODE_AUTO;
  radioReady = radioReady && esp_wifi_get_band_mode(&actualBandMode) == ESP_OK && actualBandMode == bandMode;
  Serial.printf("[C5 WIFI] Band requested=%d actual=%d ready=%u\n",
                (int)bandMode, (int)actualBandMode, radioReady ? 1u : 0u);
  if (!radioReady) WiFi.mode(WIFI_OFF);
  return radioReady;
}

void stopScanRadio() {
  if (!radioReady) return;
  if (!WiFi.mode(WIFI_OFF)) {
    Serial.println("[C5 WIFI] Radio stop failed");
    return;
  }
  radioReady = false;
  // Scan records are already copied; I2C can serve them with the radio off.
  Serial.println("[C5 WIFI] Radio off; results available over I2C");
}

void serviceWiFiScan() {
  if (scanStartPending) {
    scanStartPending = false;
    // C5 has one radio. Scanning explicitly stops an existing AP.
    if (radioReady && !scanContinuation) {
      stopScanRadio();
      if (radioReady) { scanState = LogicCubeWiFi::Failed; return; }
    }
    apState = LogicCubeWiFi::APOff;
    apChannel = 0;
    scanContinuation = false;
    if (!startScanRadio()) {
      scanState = LogicCubeWiFi::Failed;
      Serial.println("[C5 WIFI] Radio initialization failed");
      return;
    }
    WiFi.scanDelete();
    scanStartedMs = millis();
    Serial.printf("[C5 WIFI] Fast %s scan start\n", LogicCubeWiFi::bandText(scanPhaseBand));
    // Active scans probe APs on permitted channels. DFS channels remain passive.
    wifi_scan_default_params_t scanTiming = {};
    scanTiming.scan_time.active.min = networkConfig.scanMin;
    scanTiming.scan_time.active.max = networkConfig.scanMax;
    scanTiming.scan_time.passive = networkConfig.scanPassive;
    scanTiming.home_chan_dwell_time = 30;
    const esp_err_t timingResult = esp_wifi_set_scan_parameters(&scanTiming);
    if (timingResult != ESP_OK)
      Serial.printf("[C5 WIFI] Scan timing fallback: %s\n", esp_err_to_name(timingResult));
    WiFi.setScanActiveMinTime(networkConfig.scanMin);
    const int result = WiFi.scanNetworks(true, true, false, networkConfig.scanMax);
    if (result >= 0) saveScanResults(result);
    else if (result != WIFI_SCAN_RUNNING) scanState = LogicCubeWiFi::Failed;
  }
  if (scanState != LogicCubeWiFi::Busy) {
    if (apState != LogicCubeWiFi::APRunning && !networkOwnsRadio) stopScanRadio();
    return;
  }
  if (scanStartPending) return; // A completed first phase queued the second band.
  const int count = WiFi.scanComplete();
  if (count >= 0) saveScanResults(count);
  else if (count == WIFI_SCAN_FAILED || millis() - scanStartedMs > 30000) {
    esp_wifi_scan_stop();
    WiFi.scanDelete();
    scanState = LogicCubeWiFi::Failed;
    Serial.println("[C5 WIFI] Scan failed or timed out");
  }
  if (scanState != LogicCubeWiFi::Busy) stopScanRadio();
}

void serviceWiFiAP() {
  if (!apPendingCommand) return;
  const uint8_t command = apPendingCommand;
  apPendingCommand = 0;
  stopScanRadio();
  if (radioReady) { apState = LogicCubeWiFi::APFailed; return; }
  apChannel = 0;
  if (command == LogicCubeWiFi::StopAP) {
    apState = LogicCubeWiFi::APOff;
    Serial.println("[C5 AP] Stopped; radio off");
    return;
  }
  apBand = command == LogicCubeWiFi::StartAP5G ? LogicCubeWiFi::Band5G : LogicCubeWiFi::Band2G;
  // Non-DFS channel 36 for 5 GHz; channel 6 for 2.4 GHz. Country is Korea.
  const uint8_t channel = networkConfig.apBand == apBand ? networkConfig.apChannel :
      apBand == LogicCubeWiFi::Band5G ? 36 : 6;
  const char *ssid = networkConfig.apName[0] ? networkConfig.apName : LogicCubeWiFi::apSSID(apBand);
  bool ok = WiFi.mode(WIFI_AP);
  radioReady = ok;
  ok = ok && esp_wifi_set_country_code(WIFI_COUNTRY_CODE, false) == ESP_OK &&
       WiFi.setBandMode(apBand == LogicCubeWiFi::Band5G ? WIFI_BAND_MODE_5G_ONLY : WIFI_BAND_MODE_2G_ONLY);
  ok = ok && WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1), IPAddress(255, 255, 255, 0));
  ok = ok && WiFi.softAP(ssid, networkConfig.apPassword, channel, networkConfig.apHidden, networkConfig.apClients);
  uint8_t actualChannel = 0;
  wifi_second_chan_t secondary;
  ok = ok && esp_wifi_get_channel(&actualChannel, &secondary) == ESP_OK && actualChannel == channel;
  if (!ok) {
    apState = LogicCubeWiFi::APFailed;
    stopScanRadio();
    Serial.println("[C5 AP] Start failed");
    return;
  }
  apState = LogicCubeWiFi::APRunning;
  apChannel = actualChannel;
  Serial.printf("[C5 AP] Started: SSID=%s band=%s channel=%u IP=192.168.4.1\n",
                ssid, LogicCubeWiFi::bandText(apBand), apChannel);
}

void setup() {
  Serial.begin(115200);
  Serial.println("[C5] WiFi network firmware v14; protocol v6; radio deferred");
  // Keep RF initialization out of pogo insertion/startup. Start it only when
  // requested after I2C identification, then shut it down after the scan.
  setupNetworkWorker();
  buildReply(0);
  i2c_slave_config_t config = {};
  config.i2c_port = I2C_NUM_0;
  config.sda_io_num = GPIO_NUM_0;
  config.scl_io_num = GPIO_NUM_1;
  config.clk_source = I2C_CLK_SRC_DEFAULT;
  config.send_buf_depth = 64;
  config.slave_addr = MODULE_ADDRESS;
  config.addr_bit_len = I2C_ADDR_BIT_LEN_7;
  config.flags.stretch_en = true;
  esp_err_t result = i2c_new_slave_device(&config, &slaveHandle);
  if (result == ESP_OK) {
    i2c_slave_event_callbacks_t callbacks = {};
    callbacks.on_stretch_occur = onSlaveStretch;
    callbacks.on_recv_done = onSlaveReceive;
    result = i2c_slave_register_event_callbacks(slaveHandle, &callbacks, nullptr);
  }
  if (result == ESP_OK) result = i2c_slave_receive(slaveHandle, &commandRx, sizeof(commandRx));
  if (result == ESP_OK) result = i2c_slave_transmit(slaveHandle, reply, replyLength, 20);
  i2cReady = (result == ESP_OK);
  if (!i2cReady) {
    Serial.printf("[C5] Native init failed: %s (%d)\n", esp_err_to_name(result), (int)result);
    if (slaveHandle) { i2c_del_slave_device(slaveHandle); slaveHandle = nullptr; }
    pinMode(SDA_PIN, INPUT_PULLUP);
    pinMode(SCL_PIN, INPUT_PULLUP);
    return;
  }
  Serial.println("[C5] Ready: I2C 0x32 SDA=0 SCL=1; radio starts on scan/AP request");
}

void loop() {
  if (i2cReady && receiveCompleted) {
    receiveCompleted = false;
    const uint8_t command = receivedCommand;
    commandRx = 0;
    buildReply(command);
    i2c_ll_txfifo_rst(I2C_LL_GET_HW(I2C_NUM_0));
    const esp_err_t rxResult = i2c_slave_receive(slaveHandle, &commandRx, sizeof(commandRx));
    const esp_err_t txResult = i2c_slave_transmit(slaveHandle, reply, replyLength, 20);
    if (rxResult != ESP_OK || txResult != ESP_OK)
      Serial.printf("[C5] Response failed: rx=%d tx=%d\n", (int)rxResult, (int)txResult);
  }
  serviceWiFiScan();
  serviceWiFiAP();
  static unsigned long lastDiagnosticMs = 0;
  if (millis() - lastDiagnosticMs >= 3000) {
    lastDiagnosticMs = millis();
    Serial.printf("[C5] uptime=%lu ready=%u reads=%lu writes=%lu scan=%u SDA=%d SCL=%d\n",
                  (unsigned long)millis(), i2cReady ? 1u : 0u,
                  (unsigned long)readRequests, (unsigned long)writeRequests,
                  (unsigned)scanState, digitalRead(SDA_PIN), digitalRead(SCL_PIN));
  }
  delay(1);
}
