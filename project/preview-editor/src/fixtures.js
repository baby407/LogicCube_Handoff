// Deterministic preview data only. Nothing in this module touches radios or a device.

export const ScanScenarioId = Object.freeze({
  IDLE: "idle",
  RUNNING: "running",
  EMPTY: "empty",
  ONE: "one",
  THREE: "three",
  SIX: "six",
  EIGHT_FOUND_SIX_STORED: "eight-found-six-stored",
  ERROR: "error",
  LONG_NAME: "long-name",
  NON_ASCII: "non-ascii",
});

const Stage = Object.freeze({
  IDLE: "idle",
  RUNNING: "running",
  READY: "ready",
  FAILED: "failed",
});

const wifiEntry = (name, rssi, channel, security, address) => ({
  name,
  address,
  security,
  rssi,
  channel,
});

const bleEntry = (name, rssi, address) => ({
  name,
  address,
  security: "",
  rssi,
  channel: 0,
});

const WIFI_ENTRIES = [
  wifiEntry("Lab_Network", -42, 1, "WPA2", "02:11:22:33:44:01"),
  wifiEntry("Classroom_AP", -55, 6, "WPA2", "02:11:22:33:44:02"),
  wifiEntry("Guest_WiFi", -67, 11, "OPEN", "02:11:22:33:44:03"),
  wifiEntry("Security_Lab", -73, 3, "WPA3", "02:11:22:33:44:04"),
  wifiEntry("<hidden>", -81, 9, "WPA2", "02:11:22:33:44:05"),
  wifiEntry("LogicCube_Test", -88, 13, "WPA/WPA2", "02:11:22:33:44:06"),
  wifiEntry("Overflow_AP_7", -90, 4, "WPA2", "02:11:22:33:44:07"),
  wifiEntry("Overflow_AP_8", -92, 8, "OPEN", "02:11:22:33:44:08"),
];

const BLE_ENTRIES = [
  bleEntry("Demo Sensor", -45, "AA:BB:CC:DD:EE:01"),
  bleEntry("Classroom Tag", -58, "AA:BB:CC:DD:EE:02"),
  bleEntry("<no name>", -66, "AA:BB:CC:DD:EE:03"),
  bleEntry("Door Beacon", -72, "AA:BB:CC:DD:EE:04"),
  bleEntry("Lab Thermometer", -80, "AA:BB:CC:DD:EE:05"),
  bleEntry("LogicCube BLE", -86, "AA:BB:CC:DD:EE:06"),
  bleEntry("Overflow BLE 7", -89, "AA:BB:CC:DD:EE:07"),
  bleEntry("Overflow BLE 8", -93, "AA:BB:CC:DD:EE:08"),
];

// Wi-Fi SSIDs are limited to 32 bytes and BLE names are exercised at 64 ASCII bytes.
export const LONG_WIFI_NAME = "WIFI_012345678901234567890123456";
export const LONG_BLE_NAME = "BLE_012345678901234567890123456789012345678901234567890123456789";

function scenario(id, label, stage, total, entries, completionId = id) {
  return { id, label, stage, total, entries, completionId };
}

const commonScenarios = (entries, noun) => ({
  [ScanScenarioId.IDLE]: scenario(
    ScanScenarioId.IDLE,
    "검색 전",
    Stage.IDLE,
    0,
    [],
    ScanScenarioId.THREE,
  ),
  [ScanScenarioId.RUNNING]: scenario(
    ScanScenarioId.RUNNING,
    "검색 중",
    Stage.RUNNING,
    0,
    [],
    ScanScenarioId.THREE,
  ),
  [ScanScenarioId.EMPTY]: scenario(
    ScanScenarioId.EMPTY,
    `0${noun} 발견`,
    Stage.READY,
    0,
    [],
  ),
  [ScanScenarioId.ONE]: scenario(
    ScanScenarioId.ONE,
    `1${noun} 발견`,
    Stage.READY,
    1,
    entries.slice(0, 1),
  ),
  [ScanScenarioId.THREE]: scenario(
    ScanScenarioId.THREE,
    `3${noun} 발견`,
    Stage.READY,
    3,
    entries.slice(0, 3),
  ),
  [ScanScenarioId.SIX]: scenario(
    ScanScenarioId.SIX,
    `6${noun} 발견`,
    Stage.READY,
    6,
    entries.slice(0, 6),
  ),
  [ScanScenarioId.EIGHT_FOUND_SIX_STORED]: scenario(
    ScanScenarioId.EIGHT_FOUND_SIX_STORED,
    `8${noun} 발견 / 6개 저장`,
    Stage.READY,
    8,
    entries,
  ),
  [ScanScenarioId.ERROR]: scenario(
    ScanScenarioId.ERROR,
    "검색 오류",
    Stage.FAILED,
    0,
    [],
  ),
});

const wifiScenarios = {
  ...commonScenarios(WIFI_ENTRIES, "개 AP"),
  [ScanScenarioId.LONG_NAME]: scenario(
    ScanScenarioId.LONG_NAME,
    "32바이트 SSID",
    Stage.READY,
    1,
    [wifiEntry(LONG_WIFI_NAME, -61, 11, "WPA2", "02:AA:BB:CC:DD:01")],
  ),
  [ScanScenarioId.NON_ASCII]: scenario(
    ScanScenarioId.NON_ASCII,
    "비ASCII / 제어 문자",
    Stage.READY,
    3,
    [
      wifiEntry("강의실_AP", -51, 1, "WPA2", "02:AA:BB:CC:EE:01"),
      wifiEntry("Cafe_\u0007_WiFi", -68, 6, "OPEN", "02:AA:BB:CC:EE:02"),
      wifiEntry("<hidden>", -79, 11, "WPA3", "02:AA:BB:CC:EE:03"),
    ],
  ),
};

const bleScenarios = {
  ...commonScenarios(BLE_ENTRIES, "개 장치"),
  [ScanScenarioId.LONG_NAME]: scenario(
    ScanScenarioId.LONG_NAME,
    "64바이트 BLE 이름",
    Stage.READY,
    1,
    [bleEntry(LONG_BLE_NAME, -63, "AA:00:11:22:33:01")],
  ),
  [ScanScenarioId.NON_ASCII]: scenario(
    ScanScenarioId.NON_ASCII,
    "비ASCII / 제어 문자",
    Stage.READY,
    3,
    [
      bleEntry("온도 센서", -49, "AA:00:11:22:44:01"),
      bleEntry("Beacon_☃", -70, "AA:00:11:22:44:02"),
      bleEntry("Name\nBreak", -82, "AA:00:11:22:44:03"),
    ],
  ),
};

function deepFreeze(value) {
  if (value && typeof value === "object" && !Object.isFrozen(value)) {
    Object.freeze(value);
    for (const nested of Object.values(value)) deepFreeze(nested);
  }
  return value;
}

export const SCAN_FIXTURES = deepFreeze({
  wifi: wifiScenarios,
  ble: bleScenarios,
});

export const SCAN_SCENARIO_LIST = Object.freeze(Object.values(ScanScenarioId));

function assertKind(kind) {
  if (kind !== "wifi" && kind !== "ble") {
    throw new RangeError(`Unknown scan kind: ${String(kind)}`);
  }
}

/** Return a mutable copy so preview state never mutates the shared fixture catalog. */
export function getScanScenario(kind, scenarioId) {
  assertKind(kind);
  const fixture = SCAN_FIXTURES[kind][scenarioId];
  if (!fixture) throw new RangeError(`Unknown ${kind} scan scenario: ${String(scenarioId)}`);
  return {
    ...fixture,
    entries: fixture.entries.map((entry) => ({ ...entry })),
  };
}

