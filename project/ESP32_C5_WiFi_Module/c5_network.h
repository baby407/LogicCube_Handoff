#pragma once
#include <NetworkClient.h>
#include <NetworkUdp.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

// RF and potentially blocking DNS/HTTP/socket work run outside the I2C loop.
// Only one job can be outstanding; output is frozen until the next accepted job.
struct C5NetworkConfig {
  uint32_t magic = 0x364E434C;
  uint16_t features = LogicCubeWiFi::AllFeatures;
  uint16_t port = 80, timeout = 3000;
  uint16_t scanMin = 35, scanMax = 100, scanPassive = 160;
  uint8_t stationBand = LogicCubeWiFi::BothBands;
  uint8_t resultLimit = LogicCubeWiFi::MaxResults;
  uint8_t apBand = LogicCubeWiFi::Band2G, apChannel = 6, apClients = 4, apHidden = 0;
  char ssid[33] = {}, password[65] = {};
  char apName[33] = {}, apPassword[65] = "LogicCube123";
  char host[128] = "192.168.4.1";
};
C5NetworkConfig networkConfig;
struct C5NetworkJob { uint8_t id, op; uint16_t length; uint8_t data[LogicCubeWiFi::NetworkPayloadBytes]; };
C5NetworkJob networkJob;
QueueHandle_t networkQueue = nullptr;
portMUX_TYPE networkMux = portMUX_INITIALIZER_UNLOCKED;
volatile bool networkOwnsRadio = false;
uint8_t networkState = LogicCubeWiFi::NetIdle, networkError = 0, networkID = 0;
uint8_t networkStationState = 0, networkIP[4] = {};
bool networkTCPConnected = false, networkUDPStarted = false, networkWebStarted = false;
uint8_t networkOutput[LogicCubeWiFi::NetworkPayloadBytes] = {};
uint16_t networkOutputLength = 0;
uint16_t networkOutputCRC = 0xFFFF;
uint8_t networkFrame[LogicCubeWiFi::NetworkPayloadBytes + 6] = {};
uint16_t networkFrameCount = 0, networkFrameExpected = 0;
bool networkReceiving = false;
unsigned long networkFrameLastMs = 0;
NetworkClient networkTCP;
NetworkUDP networkUDP;
WebServer networkWeb(80);
Preferences networkPrefs;
String webMessage;

uint16_t networkLE16(const uint8_t *p) { return (uint16_t)p[0] | ((uint16_t)p[1] << 8); }
bool networkFeature(uint16_t mask) { return (networkConfig.features & mask) == mask; }

void finishNetworkJob(uint8_t error, const uint8_t *data = nullptr, uint16_t length = 0) {
  portENTER_CRITICAL(&networkMux);
  networkOutputLength = min(length, (uint16_t)LogicCubeWiFi::NetworkPayloadBytes);
  if (data && networkOutputLength) memcpy(networkOutput, data, networkOutputLength);
  networkOutputCRC = LogicCubeWiFi::crc16(networkOutput, networkOutputLength);
  networkError = error;
  networkState = error ? LogicCubeWiFi::NetError : LogicCubeWiFi::NetDone;
  portEXIT_CRITICAL(&networkMux);
}

void updateNetworkSnapshot() {
  const bool connected = WiFi.status() == WL_CONNECTED;
  const IPAddress ip = connected ? WiFi.localIP() :
      apState == LogicCubeWiFi::APRunning ? WiFi.softAPIP() : IPAddress(0, 0, 0, 0);
  const bool tcp = networkTCP.connected();
  portENTER_CRITICAL(&networkMux);
  if (connected) networkStationState = 2;
  else if (networkStationState == 2) networkStationState = 3;
  for (uint8_t i = 0; i < 4; ++i) networkIP[i] = ip[i];
  networkTCPConnected = tcp;
  portEXIT_CRITICAL(&networkMux);
}

void stopNetworkServices() {
  networkWeb.stop(); networkWebStarted = false;
  networkTCP.stop(); networkTCPConnected = false;
  networkUDP.stop(); networkUDPStarted = false;
  webMessage = "";
}

bool stopAllNetwork() {
  stopNetworkServices();
  WiFi.disconnect(false, false);
  const bool stopped = WiFi.mode(WIFI_OFF);
  radioReady = !stopped;
  apState = stopped ? LogicCubeWiFi::APOff : LogicCubeWiFi::APFailed;
  apChannel = 0;
  networkStationState = 0;
  networkOwnsRadio = !stopped;
  updateNetworkSnapshot();
  return stopped;
}

// Bounded HTTP response sink; HTTPClient decodes chunked bodies for us.
class C5HTTPBody : public Stream {
 public:
  uint8_t data[LogicCubeWiFi::NetworkPayloadBytes] = {};
  size_t length = 2;
  bool overflow = false;
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
  void flush() override {}
  size_t write(uint8_t c) override { return write(&c, 1); }
  size_t write(const uint8_t *p, size_t count) override {
    const size_t copied = min(count, sizeof(data) - length);
    memcpy(data + length, p, copied); length += copied;
    if (copied != count) overflow = true;
    return copied;
  }
};

void executeNetworkJob() {
  using namespace LogicCubeWiFi;
  const uint8_t *p = networkJob.data;
  const uint16_t n = networkJob.length;
  const uint8_t op = networkJob.op;
  uint16_t required = 0;
  if (op == ConnectStation) required = FeatureSTA;
  if (op == StartWeb) required = FeatureWeb;
  if (op >= OpenTCP && op <= ReadTCP) required = FeatureTCP;
  if (op >= OpenUDP && op <= ReadUDP) required = FeatureUDP;
  if (op == HTTPGet || op == HTTPPost) required = FeatureHTTP;
  if (required && !networkFeature(required)) { finishNetworkJob(NetDisabled); return; }
  const bool connected = WiFi.status() == WL_CONNECTED;
  if (((op >= OpenTCP && op <= ReadTCP) || op == HTTPGet || op == HTTPPost) && !connected) {
    finishNetworkJob(NetNotConnected); return;
  }
  if (op == ConfigureStation) {
    if (n < 3 || p[0] > Band5G || p[1] == 0 || p[1] > 32 || p[2] > 63 || n != 3 + p[1] + p[2]) {
      finishNetworkJob(NetInvalid); return;
    }
    networkConfig.stationBand = p[0];
    memset(networkConfig.ssid, 0, sizeof(networkConfig.ssid));
    memset(networkConfig.password, 0, sizeof(networkConfig.password));
    memcpy(networkConfig.ssid, p + 3, p[1]); memcpy(networkConfig.password, p + 3 + p[1], p[2]);
  } else if (op == ConnectStation) {
    if (n || !networkConfig.ssid[0]) { finishNetworkJob(NetInvalid); return; }
    if (!stopAllNetwork()) { finishNetworkJob(NetIO); return; }
    networkOwnsRadio = true; networkStationState = 1;
    bool ok = WiFi.mode(WIFI_STA);
    radioReady = ok;
    const wifi_band_mode_t band = networkConfig.stationBand == Band2G ? WIFI_BAND_MODE_2G_ONLY :
        networkConfig.stationBand == Band5G ? WIFI_BAND_MODE_5G_ONLY : WIFI_BAND_MODE_AUTO;
    ok = ok && esp_wifi_set_country_code("KR", false) == ESP_OK && WiFi.setBandMode(band);
    WiFi.setAutoReconnect(true);
    if (ok) WiFi.begin(networkConfig.ssid, networkConfig.password);
    const unsigned long started = millis();
    while (ok && WiFi.status() != WL_CONNECTED && millis() - started < 20000) vTaskDelay(pdMS_TO_TICKS(50));
    if (!ok || WiFi.status() != WL_CONNECTED) {
      stopAllNetwork(); networkStationState = 3; finishNetworkJob(NetTimeout); return;
    }
    updateNetworkSnapshot();
  } else if (op == DisconnectStation || op == StopNetwork) {
    if (n) { finishNetworkJob(NetInvalid); return; }
    if (!stopAllNetwork()) { finishNetworkJob(NetIO); return; }
  } else if (op == ConfigureAP) {
    if (n < 6 || p[0] < Band2G || p[0] > Band5G || p[2] < 1 || p[2] > 4 || p[3] > 1 ||
        p[4] > 32 || p[5] > 63 || (p[5] && p[5] < 8) || n != 6 + p[4] + p[5] ||
        (p[0] == Band2G ? p[1] < 1 || p[1] > 13 : p[1] != 36 && p[1] != 40 && p[1] != 44 && p[1] != 48)) {
      finishNetworkJob(NetInvalid); return;
    }
    networkConfig.apBand = p[0]; networkConfig.apChannel = p[1];
    networkConfig.apClients = p[2]; networkConfig.apHidden = p[3];
    memset(networkConfig.apName, 0, sizeof(networkConfig.apName));
    memset(networkConfig.apPassword, 0, sizeof(networkConfig.apPassword));
    memcpy(networkConfig.apName, p + 6, p[4]); memcpy(networkConfig.apPassword, p + 6 + p[4], p[5]);
  } else if (op == ConfigureEndpoint) {
    if (n < 5 || !p[4] || p[4] > 127 || n != 5 + p[4] || !networkLE16(p) ||
        networkLE16(p + 2) < 100 || networkLE16(p + 2) > 5000) { finishNetworkJob(NetInvalid); return; }
    networkConfig.port = networkLE16(p); networkConfig.timeout = networkLE16(p + 2);
    memset(networkConfig.host, 0, sizeof(networkConfig.host)); memcpy(networkConfig.host, p + 5, p[4]);
  } else if (op == StartWeb) {
    if (n || (!connected && apState != APRunning)) { finishNetworkJob(NetNotConnected); return; }
    networkWeb.begin(); networkWebStarted = true; networkOwnsRadio = true;
  } else if (op == StopWeb) {
    networkWeb.stop(); networkWebStarted = false;
    networkOwnsRadio = connected || networkUDPStarted;
  } else if (op == OpenTCP) {
    networkTCP.stop();
    networkTCP.setConnectionTimeout(networkConfig.timeout);
    if (!networkTCP.connect(networkConfig.host, networkConfig.port, networkConfig.timeout)) {
      finishNetworkJob(NetIO); return;
    }
    networkTCP.setNoDelay(true);
  } else if (op == SendTCP) {
    if (!networkTCP.connected() || networkTCP.write(p, n) != n) { finishNetworkJob(NetIO); return; }
  } else if (op == ReadTCP) {
    if (n != 2 || !networkLE16(p) || networkLE16(p) > NetworkPayloadBytes) { finishNetworkJob(NetInvalid); return; }
    uint8_t buffer[NetworkPayloadBytes];
    const int count = min(networkTCP.available(), (int)networkLE16(p));
    const int received = count > 0 ? networkTCP.read(buffer, count) : 0;
    finishNetworkJob(received < 0 ? NetIO : NetOK, buffer, received > 0 ? received : 0); return;
  } else if (op == CloseTCP) {
    networkTCP.stop();
  } else if (op == OpenUDP) {
    if (n != 2 || !networkLE16(p) || (!connected && apState != APRunning)) { finishNetworkJob(NetInvalid); return; }
    networkUDP.stop(); networkUDPStarted = networkUDP.begin(networkLE16(p));
    if (!networkUDPStarted) { finishNetworkJob(NetIO); return; }
    networkOwnsRadio = true;
  } else if (op == SendUDP) {
    if (!networkUDPStarted || !networkUDP.beginPacket(networkConfig.host, networkConfig.port)) { finishNetworkJob(NetIO); return; }
    if (networkUDP.write(p, n) != n || !networkUDP.endPacket()) { finishNetworkJob(NetIO); return; }
  } else if (op == ReadUDP) {
    if (!networkUDPStarted) { finishNetworkJob(NetNotConnected); return; }
    uint8_t buffer[NetworkPayloadBytes];
    const int count = networkUDP.parsePacket();
    const int received = count > 0 ? networkUDP.read(buffer, min(count, (int)NetworkPayloadBytes)) : 0;
    if (count > NetworkPayloadBytes) networkUDP.clear();
    finishNetworkJob(count > NetworkPayloadBytes ? NetTooLarge : received < 0 ? NetIO : NetOK,
        buffer, received > 0 ? received : 0); return;
  } else if (op == CloseUDP) {
    networkUDP.stop(); networkUDPStarted = false;
    networkOwnsRadio = connected || networkWebStarted;
  } else if (op == HTTPGet || op == HTTPPost) {
    int urlLength = 0;
    String url;
    if (n == 0 && op == HTTPGet) url = String("http://") + networkConfig.host + ":" + networkConfig.port + "/";
    else {
      if (n < 2 || !networkLE16(p) || networkLE16(p) > 512 || n < 2 + networkLE16(p)) { finishNetworkJob(NetInvalid); return; }
      urlLength = networkLE16(p); url.reserve(urlLength);
      for (int i = 0; i < urlLength; ++i) url += (char)p[2 + i];
      if (op == HTTPGet && n != 2 + urlLength) { finishNetworkJob(NetInvalid); return; }
    }
    // Certificate validation must be implemented before accepting HTTPS.
    if (!url.startsWith("http://")) { finishNetworkJob(NetInvalid); return; }
    NetworkClient client; HTTPClient http;
    http.setConnectTimeout(networkConfig.timeout); http.setTimeout(networkConfig.timeout);
    if (!http.begin(client, url)) { finishNetworkJob(NetIO); return; }
    http.addHeader("Content-Type", "application/octet-stream");
    const int code = op == HTTPGet ? http.GET() : http.POST((uint8_t *)p + 2 + urlLength, n - 2 - urlLength);
    if (code <= 0) { http.end(); finishNetworkJob(NetIO); return; }
    C5HTTPBody body; body.data[0] = code; body.data[1] = code >> 8;
    const int copied = http.writeToStream(&body); http.end();
    finishNetworkJob(body.overflow ? NetTooLarge : copied < 0 ? NetIO : NetOK, body.data, body.length); return;
  } else if (op == ReadWebMessage) {
    finishNetworkJob(NetOK, (const uint8_t *)webMessage.c_str(), webMessage.length()); webMessage = ""; return;
  } else if (op == SetFeatures) {
    if (n != 2 || (networkLE16(p) & ~AllFeatures)) { finishNetworkJob(NetInvalid); return; }
    if (!stopAllNetwork()) { finishNetworkJob(NetIO); return; }
    networkConfig.features = networkLE16(p);
  } else if (op == SaveConfiguration) {
    if (n) { finishNetworkJob(NetInvalid); return; }
    C5NetworkConfig saved = networkConfig;
    const uint16_t crc = crc16((const uint8_t *)&saved, sizeof(saved));
    if (networkPrefs.putBytes("config", &saved, sizeof(saved)) != sizeof(saved) || networkPrefs.putUShort("crc", crc) != 2) {
      finishNetworkJob(NetIO); return;
    }
  } else if (op == LoadConfiguration) {
    if (n) { finishNetworkJob(NetInvalid); return; }
    if (networkOwnsRadio || apState == APRunning) { finishNetworkJob(NetUnavailable); return; }
    C5NetworkConfig saved;
    if (networkPrefs.getBytes("config", &saved, sizeof(saved)) != sizeof(saved) || saved.magic != 0x364E434C ||
        crc16((const uint8_t *)&saved, sizeof(saved)) != networkPrefs.getUShort("crc", 0)) { finishNetworkJob(NetInvalid); return; }
    networkConfig = saved;
  } else if (op == ResetConfiguration) {
    if (n) { finishNetworkJob(NetInvalid); return; }
    if (!stopAllNetwork()) { finishNetworkJob(NetIO); return; }
    networkConfig = C5NetworkConfig(); networkPrefs.clear();
  } else if (op == ConfigureScan) {
    if ((n != 6 && n != 7) || (n == 7 && (!p[6] || p[6] > MaxResults)) || networkLE16(p) < 10 || networkLE16(p + 2) < networkLE16(p) || networkLE16(p + 2) > 1000 ||
        networkLE16(p + 4) < 100 || networkLE16(p + 4) > 1000) { finishNetworkJob(NetInvalid); return; }
    networkConfig.scanMin = networkLE16(p); networkConfig.scanMax = networkLE16(p + 2); networkConfig.scanPassive = networkLE16(p + 4);
    if (n == 7) networkConfig.resultLimit = p[6];
  } else { finishNetworkJob(NetInvalid); return; }
  updateNetworkSnapshot(); finishNetworkJob(NetOK);
}

void networkWorker(void *) {
  networkPrefs.begin("c5-network", false);
  // Configuration is restored only by an explicit command; never auto-start RF.
  networkWeb.on("/", HTTP_GET, []() {
    networkWeb.send(200, "text/html", "<!doctype html><meta name=viewport content='width=device-width'><h1>LogicCube C5</h1><p>Local status server</p><a href='/status'>Status</a><form action='/message' method='post'><input name='message' maxlength='1024'><button>Send to main</button></form>");
  });
  networkWeb.on("/status", HTTP_GET, []() {
    String body = String("{\"uptime_ms\":") + millis() + ",\"connected\":" + (WiFi.status() == WL_CONNECTED ? "true" : "false") +
        ",\"ip\":\"" + WiFi.localIP().toString() + "\",\"features\":" + networkConfig.features + "}";
    networkWeb.send(200, "application/json", body);
  });
  networkWeb.on("/message", HTTP_POST, []() {
    const String message = networkWeb.hasArg("message") ? networkWeb.arg("message") : networkWeb.arg("plain");
    if (message.length() > LogicCubeWiFi::NetworkPayloadBytes) { networkWeb.send(413, "text/plain", "Message too large"); return; }
    webMessage = message; networkWeb.send(200, "text/plain", "Stored for main module");
  });
  while (true) {
    uint8_t token;
    if (xQueueReceive(networkQueue, &token, 0) == pdTRUE) executeNetworkJob();
    if (networkWebStarted) networkWeb.handleClient();
    if (networkOwnsRadio) updateNetworkSnapshot();
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

bool handleNetworkCommand(uint8_t command) {
  using namespace LogicCubeWiFi;
  if (networkReceiving && millis() - networkFrameLastMs > 5000) {
    networkReceiving = false; finishNetworkJob(NetTimeout);
    if (command != BeginNetworkFrame) {
      // A delayed payload byte must never be reinterpreted as a scan/AP command.
      reply[0] = 'L'; reply[1] = 'R'; reply[4] = NetTimeout; return true;
    }
  }
  if (networkReceiving) {
    networkFrameLastMs = millis();
    networkFrame[networkFrameCount++] = command;
    if (networkFrameCount == 2) {
      networkFrameExpected = networkLE16(networkFrame) + 2;
      if (networkFrameExpected < 6 || networkFrameExpected > sizeof(networkFrame)) {
        networkReceiving = false; finishNetworkJob(NetInvalid);
      }
    }
    if (networkReceiving && networkFrameExpected && networkFrameCount == networkFrameExpected) {
      networkReceiving = false;
      const uint16_t length = networkFrameExpected - 2;
      if (crc16(networkFrame + 2, length - 2) != networkLE16(networkFrame + networkFrameExpected - 2)) finishNetworkJob(NetCRC);
      else {
        networkJob.id = networkFrame[2]; networkJob.op = networkFrame[3]; networkJob.length = length - 4;
        memcpy(networkJob.data, networkFrame + 4, networkJob.length);
        portENTER_CRITICAL(&networkMux);
        networkID = networkJob.id; networkState = NetBusy; networkError = NetOK; networkOutputLength = 0;
        portEXIT_CRITICAL(&networkMux);
        uint8_t token = 1;
        if (!networkQueue || xQueueSend(networkQueue, &token, 0) != pdTRUE) finishNetworkJob(NetUnavailable);
      }
    }
    reply[0] = 'L'; reply[1] = 'R'; reply[2] = networkFrameCount; reply[3] = networkFrameCount >> 8; reply[4] = 0;
    return true;
  }
  if (command == BeginNetworkFrame) {
    if (networkState == NetBusy || scanState == Busy || apPendingCommand) {
      reply[0] = 'L'; reply[1] = 'R'; reply[4] = NetUnavailable; return true;
    }
    networkFrameCount = networkFrameExpected = 0; networkFrameLastMs = millis(); networkReceiving = true;
    portENTER_CRITICAL(&networkMux);
    networkState = NetReceiving; networkError = 0;
    portEXIT_CRITICAL(&networkMux);
    reply[0] = 'L'; reply[1] = 'R'; return true;
  }
  if (command == AbortNetworkFrame) {
    if (networkState != NetBusy) finishNetworkJob(NetInvalid);
    reply[0] = 'L'; reply[1] = 'R'; reply[4] = networkState == NetBusy ? NetUnavailable : NetInvalid;
    return true;
  }
  if (command == ReadNetworkStatus) {
    replyLength = BulkPacketBytes;
    portENTER_CRITICAL(&networkMux);
    reply[0] = 'L'; reply[1] = 'N'; reply[2] = networkState; reply[3] = networkError; reply[4] = networkID;
    reply[5] = networkOutputLength; reply[6] = networkOutputLength >> 8;
    reply[7] = networkConfig.features; reply[8] = networkConfig.features >> 8;
    reply[9] = networkStationState; memcpy(reply + 10, networkIP, 4);
    reply[14] = networkTCPConnected; reply[15] = networkWebStarted; reply[16] = networkUDPStarted;
    reply[17] = AllFeatures; reply[18] = AllFeatures >> 8;
    reply[19] = networkOutputCRC; reply[20] = networkOutputCRC >> 8;
    portEXIT_CRITICAL(&networkMux);
    return true;
  }
  if (command >= FirstNetworkChunk) {
    replyLength = BulkPacketBytes;
    const uint16_t offset = (command - FirstNetworkChunk) * BulkPacketBytes;
    portENTER_CRITICAL(&networkMux);
    if (offset < networkOutputLength) memcpy(reply, networkOutput + offset, min((uint16_t)BulkPacketBytes, (uint16_t)(networkOutputLength - offset)));
    portEXIT_CRITICAL(&networkMux);
    return true;
  }
  return false;
}

void setupNetworkWorker() {
  networkQueue = xQueueCreate(1, sizeof(uint8_t));
  if (!networkQueue || xTaskCreate(networkWorker, "c5-network", 12288, nullptr, 1, nullptr) != pdPASS) {
    networkQueue = nullptr; finishNetworkJob(LogicCubeWiFi::NetUnavailable);
  }
}
