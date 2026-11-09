#pragma once
// Main-to-C5 network bridge. Serial ':' commands are configuration input,
// not keyboard shortcuts; passwords are never echoed to the serial log.
bool c5NetworkBusy = false;
uint8_t c5NetworkPort = 0, c5NetworkID = 0;
unsigned long c5NetworkStartedMs = 0, c5NetworkPollMs = 0;
unsigned long c5NetworkRecoverUntilMs = 0;
uint8_t c5NetworkOutput[LogicCubeWiFi::NetworkPayloadBytes];
uint16_t c5NetworkOutputLength = 0;

bool c5NetworkQuiet(uint8_t port) {
  return port == c5NetworkPort &&
      ((c5NetworkRecoverUntilMs && (int32_t)(millis() - c5NetworkRecoverUntilMs) < 0) ||
       (c5NetworkBusy && millis() - c5NetworkStartedMs < 3000));
}

void requestC5Network(uint8_t op, const uint8_t *payload, uint16_t length) {
  using namespace LogicCubeWiFi;
  const ModuleView &module = moduleSlots[selectedModulePort];
  if (isLegacyWiFiDemo(module)) {
    c5NetworkMessage = "Demo menu only; requires C5 v6";
    needRedraw = true;
    return;
  }
  if (c5NetworkBusy || c5NetworkQuiet(selectedModulePort) || c5ScanActive || c5APChanging || length > NetworkPayloadBytes || !module.connected ||
      module.kind != MODULE_WIFI || module.version < NetworkVersion) {
    c5NetworkMessage = "Busy or requires C5 v6"; needRedraw = true; return;
  }
  c5NetworkPort = selectedModulePort;
  uint8_t ack[PacketBytes];
  if (!readC5PacketOnPort(c5NetworkPort, BeginNetworkFrame, ack, 20) || ack[0] != 'L' || ack[1] != 'R' || ack[4]) {
    c5NetworkRecoverUntilMs = millis() + 5500;
    c5NetworkMessage = "Rejected / transport; wait 5s"; needRedraw = true; return;
  }
  uint8_t frame[NetworkPayloadBytes + 6];
  const uint16_t total = length + 6;
  frame[0] = length + 4; frame[1] = (length + 4) >> 8;
  frame[2] = ++c5NetworkID; frame[3] = op;
  if (length) memcpy(frame + 4, payload, length);
  const uint16_t crc = crc16(frame + 2, length + 2);
  frame[total - 2] = crc; frame[total - 1] = crc >> 8;
  for (uint16_t i = 0; i < total; ++i) {
    // ACK each byte before writing the next one: v1 slave RX is still one byte.
    if (!readC5PacketOnPort(c5NetworkPort, frame[i], ack, 3) || ack[0] != 'L' || ack[1] != 'R' ||
        ((uint16_t)ack[2] | ((uint16_t)ack[3] << 8)) != i + 1 || ack[4]) {
      // Identity/AP polls must not become accidental payload bytes while the
      // C5 is waiting for the rest of a damaged frame.
      c5NetworkRecoverUntilMs = millis() + 5500;
      c5NetworkMessage = "Transport error; wait 5s"; needRedraw = true; return;
    }
  }
  c5NetworkBusy = true; c5NetworkStartedMs = millis(); c5NetworkPollMs = 0;
  c5NetworkOutputLength = 0; c5NetworkMessage = "Working..."; needRedraw = true;
}

void refreshC5NetworkStatus() {
  using namespace LogicCubeWiFi;
  const uint8_t port = c5NetworkBusy ? c5NetworkPort : selectedModulePort;
  const ModuleView &module = moduleSlots[port];
  if (isLegacyWiFiDemo(module)) {
    const String info = "DEMO: S3 radio / 2.4 GHz only";
    if (c5NetworkInfo != info) {
      c5NetworkInfo = info;
      c5NetworkMessage = "Network actions require C5 v6";
      c5WebRunning = false;
      needRedraw = true;
    }
    return;
  }
  if (!module.connected || module.kind != MODULE_WIFI || module.version < NetworkVersion) {
    if (c5NetworkBusy) { c5NetworkBusy = false; c5NetworkMessage = "Module disconnected"; needRedraw = true; }
    if (c5NetworkInfo != "Module unavailable") {
      c5NetworkInfo = "Module unavailable"; c5WebRunning = false; needRedraw = true;
    }
    return;
  }
  if (c5NetworkBusy && millis() - c5NetworkStartedMs > 35000) {
    c5NetworkBusy = false; c5NetworkMessage = "Timeout; operation may continue"; needRedraw = true; return;
  }
  if (c5NetworkQuiet(port) || millis() - c5NetworkPollMs < 500) return;
  c5NetworkPollMs = millis();
  uint8_t status[BulkPacketBytes];
  if (!readC5TransferOnPort(port, ReadNetworkStatus, status, sizeof(status), 20) || status[0] != 'L' || status[1] != 'N') {
    if (c5NetworkBusy && millis() - c5NetworkStartedMs > 30000) {
      c5NetworkBusy = false; c5NetworkMessage = "Timeout; operation may continue"; needRedraw = true;
    }
    return;
  }
  const String ip = String(status[10]) + "." + status[11] + "." + status[12] + "." + status[13];
  const String info = String(status[9] == 2 ? "STA online " : status[9] == 1 ? "Joining " : "STA offline ") + ip;
  if (info != c5NetworkInfo || c5WebRunning != (status[15] != 0)) needRedraw = true;
  c5NetworkInfo = info; c5WebRunning = status[15];
  if (!c5NetworkBusy || status[4] != c5NetworkID || status[2] == NetBusy) return;
  if (status[2] != NetDone && status[2] != NetError) return;
  c5NetworkBusy = false;
  const uint16_t length = (uint16_t)status[5] | ((uint16_t)status[6] << 8);
  bool valid = length <= NetworkPayloadBytes;
  uint8_t packet[BulkPacketBytes];
  for (uint16_t offset = 0; valid && offset < length; offset += BulkPacketBytes) {
    valid = readC5TransferOnPort(port, FirstNetworkChunk + offset / BulkPacketBytes, packet, sizeof(packet), 20);
    if (valid) memcpy(c5NetworkOutput + offset, packet, min((uint16_t)BulkPacketBytes, (uint16_t)(length - offset)));
  }
  valid = valid && crc16(c5NetworkOutput, length) == ((uint16_t)status[19] | ((uint16_t)status[20] << 8));
  c5NetworkOutputLength = valid ? length : 0;
  c5NetworkMessage = !valid ? "Response CRC / read error" : status[3] ? String("Error code ") + status[3] :
      String("Done; bytes=") + length;
  serialLog("C5 NET", c5NetworkMessage);
  if (valid && length) {
    Serial.print("[C5 NET] data_hex=");
    for (uint16_t i = 0; i < length; ++i) Serial.printf("%02X", c5NetworkOutput[i]);
    Serial.println();
  }
  needRedraw = true;
}

void serviceC5Network() {
  if (c5NetworkBusy || currentScreen == SCREEN_C5_NETWORK) refreshC5NetworkStatus();
}

void runC5NetworkMenuAction(int index) {
  using namespace LogicCubeWiFi;
  const uint8_t sample[] = "HELLO LogicCube";
  uint8_t size[2] = {0x00, 0x04}; // Read at most 1024 bytes; UDP local port 1024.
  const uint8_t ops[] = {ConnectStation, DisconnectStation, StartWeb, StopWeb, OpenTCP,
      SendTCP, ReadTCP, CloseTCP, OpenUDP, SendUDP, ReadUDP, CloseUDP, HTTPGet, ReadWebMessage, StopNetwork};
  if (index < 0 || index >= 15) return;
  if (index == 5 || index == 9) requestC5Network(ops[index], sample, sizeof(sample) - 1);
  else if (index == 6 || index == 8) requestC5Network(ops[index], size, sizeof(size));
  else if (index == 12) requestC5Network(HTTPGet, nullptr, 0);
  else requestC5Network(ops[index], nullptr, 0);
}

bool c5Unsigned(const String &text, uint16_t low, uint16_t high, uint16_t &value) {
  if (!text.length()) return false;
  unsigned long parsed = 0;
  for (size_t i = 0; i < text.length(); ++i) {
    if (text[i] < '0' || text[i] > '9') return false;
    parsed = parsed * 10 + text[i] - '0'; if (parsed > high) return false;
  }
  if (parsed < low) return false; value = parsed; return true;
}

void processC5NetworkSerial(const String &line) {
  using namespace LogicCubeWiFi;
  const int separator = line.indexOf(' ');
  const String command = separator < 0 ? line : line.substring(0, separator);
  const String body = separator < 0 ? "" : line.substring(separator + 1);
  uint8_t payload[NetworkPayloadBytes]; uint16_t length = 0;
  if (command == "sta") {
    const int a = body.indexOf('|'), b = body.indexOf('|', a + 1);
    uint16_t band;
    if (a < 1 || b < 0 || !c5Unsigned(body.substring(0, a), 0, 2, band)) goto invalid;
    const String ssid = body.substring(a + 1, b), password = body.substring(b + 1);
    if (!ssid.length() || ssid.length() > 32 || password.length() > 63) goto invalid;
    payload[0] = band; payload[1] = ssid.length(); payload[2] = password.length();
    memcpy(payload + 3, ssid.c_str(), ssid.length()); memcpy(payload + 3 + ssid.length(), password.c_str(), password.length());
    requestC5Network(ConfigureStation, payload, 3 + ssid.length() + password.length()); return;
  }
  if (command == "endpoint") {
    const int a = body.indexOf('|'), b = body.indexOf('|', a + 1);
    uint16_t port, timeout;
    if (a < 1 || a > 127 || b < 0 || !c5Unsigned(body.substring(a + 1, b), 1, 65535, port) ||
        !c5Unsigned(body.substring(b + 1), 100, 5000, timeout)) goto invalid;
    const String host = body.substring(0, a);
    payload[0] = port; payload[1] = port >> 8; payload[2] = timeout; payload[3] = timeout >> 8; payload[4] = host.length();
    memcpy(payload + 5, host.c_str(), host.length());
    requestC5Network(ConfigureEndpoint, payload, 5 + host.length()); return;
  }
  if (command == "join") { requestC5Network(ConnectStation, nullptr, 0); return; }
  if (command == "stop") { requestC5Network(StopNetwork, nullptr, 0); return; }
  if (command == "save") { requestC5Network(SaveConfiguration, nullptr, 0); return; }
  if (command == "load") { requestC5Network(LoadConfiguration, nullptr, 0); return; }
  if (command == "reset") { requestC5Network(ResetConfiguration, nullptr, 0); return; }
  if (command == "status") { c5NetworkPollMs = 0; refreshC5NetworkStatus(); serialLog("C5 NET", c5NetworkInfo); return; }
  if (command == "web") {
    if (body != "start" && body != "stop") goto invalid;
    requestC5Network(body == "start" ? StartWeb : StopWeb, nullptr, 0); return;
  }
  if (command == "tcp" || command == "udp") {
    const bool tcp = command == "tcp";
    if (body == "open") {
      payload[0] = 0; payload[1] = 4;
      requestC5Network(tcp ? OpenTCP : OpenUDP, tcp ? nullptr : payload, tcp ? 0 : 2); return;
    }
    if (body == "close") { requestC5Network(tcp ? CloseTCP : CloseUDP, nullptr, 0); return; }
    if (body == "read") {
      payload[0] = 0; payload[1] = 4;
      requestC5Network(tcp ? ReadTCP : ReadUDP, tcp ? payload : nullptr, tcp ? 2 : 0); return;
    }
    if (body.startsWith("send ")) {
      const String data = body.substring(5);
      if (data.length() > NetworkPayloadBytes) goto invalid;
      requestC5Network(tcp ? SendTCP : SendUDP, (const uint8_t *)data.c_str(), data.length()); return;
    }
    goto invalid;
  }
  if (command == "get" || command == "post") {
    const int split = body.indexOf('|');
    const String url = command == "post" && split >= 0 ? body.substring(0, split) : body;
    const String data = command == "post" && split >= 0 ? body.substring(split + 1) : "";
    if (!url.startsWith("http://") || url.length() > 512 || url.length() + data.length() + 2 > NetworkPayloadBytes) goto invalid;
    payload[0] = url.length(); payload[1] = url.length() >> 8;
    memcpy(payload + 2, url.c_str(), url.length()); memcpy(payload + 2 + url.length(), data.c_str(), data.length());
    requestC5Network(command == "get" ? HTTPGet : HTTPPost, payload, url.length() + data.length() + 2); return;
  }
  if (command == "features") {
    uint16_t mask;
    if (!c5Unsigned(body, 0, AllFeatures, mask)) goto invalid;
    payload[0] = mask; payload[1] = mask >> 8; requestC5Network(SetFeatures, payload, 2); return;
  }
  if (command == "scan") {
    const int a = body.indexOf('|'), b = body.indexOf('|', a + 1);
    uint16_t minimum, maximum, passive;
    if (a < 0 || b < 0 || !c5Unsigned(body.substring(0, a), 10, 1000, minimum) ||
        !c5Unsigned(body.substring(a + 1, b), minimum, 1000, maximum) || !c5Unsigned(body.substring(b + 1), 100, 1000, passive)) goto invalid;
    payload[0] = minimum; payload[1] = minimum >> 8; payload[2] = maximum; payload[3] = maximum >> 8;
    payload[4] = passive; payload[5] = passive >> 8; requestC5Network(ConfigureScan, payload, 6); return;
  }
  if (command == "ap") {
    String fields[6]; int begin = 0;
    for (int i = 0; i < 5; ++i) {
      const int end = body.indexOf('|', begin); if (end < 0) goto invalid;
      fields[i] = body.substring(begin, end); begin = end + 1;
    }
    fields[5] = body.substring(begin);
    uint16_t band, channel, clients, hidden;
    if (!c5Unsigned(fields[0], 1, 2, band) || !c5Unsigned(fields[1], 1, 48, channel) ||
        !c5Unsigned(fields[2], 1, 4, clients) || !c5Unsigned(fields[3], 0, 1, hidden) ||
        fields[4].length() > 32 || fields[5].length() > 63) goto invalid;
    payload[0] = band; payload[1] = channel; payload[2] = clients; payload[3] = hidden;
    payload[4] = fields[4].length(); payload[5] = fields[5].length();
    memcpy(payload + 6, fields[4].c_str(), fields[4].length());
    memcpy(payload + 6 + fields[4].length(), fields[5].c_str(), fields[5].length());
    requestC5Network(ConfigureAP, payload, 6 + fields[4].length() + fields[5].length()); return;
  }
  // All operations remain accessible without changing C5 firmware: opcode hex + payload hex.
  if (command == "rpc") {
    const int space = body.indexOf(' ');
    const String opcode = space < 0 ? body : body.substring(0, space);
    const String hex = space < 0 ? "" : body.substring(space + 1);
    auto digit = [](char c) -> int { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; };
    if (opcode.length() != 2 || digit(opcode[0]) < 0 || digit(opcode[1]) < 0 || hex.length() % 2 || hex.length() > NetworkPayloadBytes * 2) goto invalid;
    for (size_t i = 0; i < hex.length(); i += 2) {
      if (digit(hex[i]) < 0 || digit(hex[i + 1]) < 0) goto invalid;
      payload[length++] = digit(hex[i]) * 16 + digit(hex[i + 1]);
    }
    requestC5Network(digit(opcode[0]) * 16 + digit(opcode[1]), payload, length); return;
  }
invalid:
  serialLog("C5 NET", "Invalid command; see NETWORK_FEATURES.md");
}

bool consumeC5NetworkSerial(char c) {
  static bool collecting = false, overflow = false;
  static String line;
  if (!collecting) {
    if (c != ':') return false;
    collecting = true; overflow = false; line = ""; return true;
  }
  if (c == '\r' || c == '\n') {
    collecting = false;
    if (!overflow) processC5NetworkSerial(line);
    else serialLog("C5 NET", "Command too long");
    line = "";
  } else if (line.length() < 2100) line += c;
  else overflow = true;
  return true;
}
