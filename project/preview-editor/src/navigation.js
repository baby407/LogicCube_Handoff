import { ScanScenarioId, getScanScenario } from "./fixtures.js";

export const Screen = Object.freeze({
  MAIN_MENU: "main-menu",
  MODULES: "modules",
  USB_HID: "usb",
  WIFI_SCAN: "wifi",
  BLE_SCAN: "ble",
  BOARD_INFO: "board-info",
  MENU_INFO: "menu-info",
  WIFI_DETAIL: "wifi-detail",
  BLE_DETAIL: "ble-detail",
});

export const ScanStage = Object.freeze({
  IDLE: "idle",
  RUNNING: "running",
  READY: "ready",
  FAILED: "failed",
});

export const Button = Object.freeze({
  UP: "up",
  DOWN: "down",
  LEFT: "left",
  RIGHT: "right",
  OK: "ok",
});

export const Effect = Object.freeze({
  SCAN_REQUESTED: "scan-requested",
  SCAN_COMPLETED: "scan-completed",
  USB_MOCK_EXECUTE: "usb-mock-execute",
  USB_MOCK_COMPLETED: "usb-mock-completed",
  BOARD_INFO_REFRESHED: "board-info-refreshed",
});

export const SCREEN_LIST = Object.freeze(Object.values(Screen));

export const SCREEN_LABELS = Object.freeze({
  [Screen.MAIN_MENU]: "홈",
  [Screen.MODULES]: "모듈",
  [Screen.USB_HID]: "USB HID",
  [Screen.WIFI_SCAN]: "Wi-Fi 목록",
  [Screen.BLE_SCAN]: "BLE 목록",
  [Screen.BOARD_INFO]: "보드 정보",
  [Screen.MENU_INFO]: "기능 설명",
  [Screen.WIFI_DETAIL]: "Wi-Fi 상세",
  [Screen.BLE_DETAIL]: "BLE 상세",
});

export const MENU_ITEMS = Object.freeze([
  Object.freeze({ id: "wifi", title: "WiFi Scan", screen: Screen.WIFI_SCAN }),
  Object.freeze({ id: "ble", title: "BLE Scan", screen: Screen.BLE_SCAN }),
  Object.freeze({ id: "usb", title: "USB HID Demo", screen: Screen.USB_HID }),
  Object.freeze({ id: "modules", title: "Modules", screen: Screen.MODULES }),
  Object.freeze({ id: "board", title: "Board Info", screen: Screen.BOARD_INFO }),
]);

export const USB_PAYLOADS = Object.freeze([
  Object.freeze({ id: "notepad", name: "Notepad Test" }),
  Object.freeze({ id: "cmd-ping", name: "CMD Ping Test" }),
]);

export const SCAN_MAX = 6;
export const ROWS_PER_PAGE = 3;

const BUTTONS = new Set(Object.values(Button));
const SCREENS = new Set(SCREEN_LIST);

const KEY_BUTTONS = Object.freeze({
  arrowup: Button.UP,
  w: Button.UP,
  arrowdown: Button.DOWN,
  s: Button.DOWN,
  arrowleft: Button.LEFT,
  a: Button.LEFT,
  arrowright: Button.RIGHT,
  d: Button.RIGHT,
  enter: Button.OK,
  e: Button.OK,
});

function emptyScanView() {
  return {
    entries: [],
    count: 0,
    total: 0,
    selected: 0,
    revision: 0,
    stage: ScanStage.IDLE,
    scenarioId: ScanScenarioId.IDLE,
  };
}

export function createInitialState() {
  return {
    screen: Screen.MAIN_MENU,
    menuIndex: 0,
    wifiScan: emptyScanView(),
    bleScan: emptyScanView(),
    scanScenarioIds: {
      wifi: ScanScenarioId.THREE,
      ble: ScanScenarioId.THREE,
    },
    badUsbPayloadIndex: 0,
    badUsbRunning: false,
    badUsbExecuted: false,
    boardInfoRevision: 0,
    activityLog: [],
    nextLogId: 1,
  };
}

/** Every state-changing API returns this envelope; input state is never mutated. */
function outcome(state, effects = []) {
  return { state, effects };
}

function assertKind(kind) {
  if (kind !== "wifi" && kind !== "ble") {
    throw new RangeError(`Unknown scan kind: ${String(kind)}`);
  }
}

function assertScreen(screen) {
  if (!SCREENS.has(screen)) throw new RangeError(`Unknown screen: ${String(screen)}`);
}

function assertButton(button) {
  if (!BUTTONS.has(button)) throw new RangeError(`Unknown button: ${String(button)}`);
}

function scanKey(kind) {
  return kind === "wifi" ? "wifiScan" : "bleScan";
}

function detailScreen(kind) {
  return kind === "wifi" ? Screen.WIFI_DETAIL : Screen.BLE_DETAIL;
}

function listScreen(kind) {
  return kind === "wifi" ? Screen.WIFI_SCAN : Screen.BLE_SCAN;
}

function appendLog(state, item) {
  const entry = Object.freeze({ id: state.nextLogId, ...item });
  return {
    ...state,
    activityLog: [...state.activityLog, entry].slice(-100),
    nextLogId: state.nextLogId + 1,
  };
}

function moveIndex(value, count, button) {
  if (count <= 0) return 0;
  if (button === Button.UP) return (value + count - 1) % count;
  if (button === Button.DOWN) return (value + 1) % count;
  return value;
}

function scanViewFromScenario(previous, scenario) {
  const ready = scenario.stage === ScanStage.READY;
  const entries = ready ? scenario.entries.slice(0, SCAN_MAX).map((entry) => ({ ...entry })) : [];
  return {
    entries,
    count: entries.length,
    total: ready ? scenario.total : 0,
    selected: 0,
    revision: previous.revision + 1,
    stage: scenario.stage,
    scenarioId: scenario.id,
  };
}

function replaceScan(state, kind, scan) {
  return { ...state, [scanKey(kind)]: scan };
}

function beginScan(state, kind) {
  const key = scanKey(kind);
  const previous = state[key];
  const scenarioId = state.scanScenarioIds[kind];
  let next = replaceScan(state, kind, {
    ...previous,
    entries: [],
    count: 0,
    total: 0,
    selected: 0,
    revision: previous.revision + 1,
    stage: ScanStage.RUNNING,
    scenarioId: ScanScenarioId.RUNNING,
  });
  next = appendLog(next, {
    type: Effect.SCAN_REQUESTED,
    kind,
    scenarioId,
    message: `${kind.toUpperCase()} 모의 검색 시작`,
  });
  return outcome(next, [
    Object.freeze({ type: Effect.SCAN_REQUESTED, kind, scenarioId, simulated: true }),
  ]);
}

function handleScan(state, kind, button) {
  const key = scanKey(kind);
  const scan = state[key];
  if (scan.stage === ScanStage.RUNNING) return outcome(state);

  if (button === Button.LEFT) return selectScreen(state, Screen.MAIN_MENU);

  const selected = moveIndex(scan.selected, scan.count, button);
  let next = selected === scan.selected
    ? state
    : replaceScan(state, kind, { ...scan, selected });

  if (button === Button.RIGHT && scan.count > 0) {
    return selectScreen(next, detailScreen(kind));
  }
  if (button === Button.OK) return beginScan(next, kind);
  return outcome(next);
}

function handleDetail(state, kind, button) {
  if (button === Button.LEFT || button === Button.OK) {
    return selectScreen(state, listScreen(kind));
  }
  const key = scanKey(kind);
  const scan = state[key];
  const selected = moveIndex(scan.selected, scan.count, button);
  return outcome(selected === scan.selected
    ? state
    : replaceScan(state, kind, { ...scan, selected }));
}

function startUsbMock(state) {
  const payload = USB_PAYLOADS[state.badUsbPayloadIndex];
  let next = { ...state, badUsbRunning: true };
  next = appendLog(next, {
    type: Effect.USB_MOCK_EXECUTE,
    payloadId: payload.id,
    payloadName: payload.name,
    simulated: true,
    message: `${payload.name} 모의 실행`,
  });
  return outcome(next, [
    Object.freeze({
      type: Effect.USB_MOCK_EXECUTE,
      payloadId: payload.id,
      payloadName: payload.name,
      simulated: true,
    }),
  ]);
}

/** Convert a browser KeyboardEvent.key value to the common five-button input. */
export function buttonFromKey(key) {
  if (typeof key !== "string") return null;
  return KEY_BUTTONS[key.toLowerCase()] ?? null;
}

export function selectScreen(state, screen) {
  assertScreen(screen);
  return outcome(state.screen === screen ? state : { ...state, screen });
}

export function handleButton(state, button) {
  assertButton(button);

  switch (state.screen) {
    case Screen.MAIN_MENU: {
      const menuIndex = moveIndex(state.menuIndex, MENU_ITEMS.length, button);
      const next = menuIndex === state.menuIndex ? state : { ...state, menuIndex };
      if (button === Button.RIGHT) return selectScreen(next, Screen.MENU_INFO);
      if (button === Button.OK) return selectScreen(next, MENU_ITEMS[menuIndex].screen);
      return outcome(next); // LEFT intentionally does nothing at the root.
    }
    case Screen.MENU_INFO:
      if (button === Button.LEFT) return selectScreen(state, Screen.MAIN_MENU);
      if (button === Button.OK) return selectScreen(state, MENU_ITEMS[state.menuIndex].screen);
      return outcome(state);
    case Screen.MODULES:
      return button === Button.LEFT ? selectScreen(state, Screen.MAIN_MENU) : outcome(state);
    case Screen.BOARD_INFO:
      if (button === Button.LEFT) return selectScreen(state, Screen.MAIN_MENU);
      if (button === Button.OK) {
        const next = { ...state, boardInfoRevision: state.boardInfoRevision + 1 };
        return outcome(next, [Object.freeze({ type: Effect.BOARD_INFO_REFRESHED })]);
      }
      return outcome(state);
    case Screen.WIFI_SCAN:
      return handleScan(state, "wifi", button);
    case Screen.BLE_SCAN:
      return handleScan(state, "ble", button);
    case Screen.WIFI_DETAIL:
      return handleDetail(state, "wifi", button);
    case Screen.BLE_DETAIL:
      return handleDetail(state, "ble", button);
    case Screen.USB_HID: {
      if (state.badUsbRunning) return outcome(state);
      if (button === Button.LEFT) {
        return selectScreen({ ...state, badUsbExecuted: false }, Screen.MAIN_MENU);
      }
      const payloadIndex = moveIndex(state.badUsbPayloadIndex, USB_PAYLOADS.length, button);
      let next = payloadIndex === state.badUsbPayloadIndex
        ? state
        : { ...state, badUsbPayloadIndex: payloadIndex, badUsbExecuted: false };
      if (button === Button.OK) return startUsbMock(next);
      return outcome(next);
    }
    default:
      throw new RangeError(`Unknown current screen: ${String(state.screen)}`);
  }
}

/**
 * Apply a sidebar preview scenario immediately. Ready results are capped at the
 * firmware's six stored entries while total keeps the number discovered.
 */
export function applyScanScenario(state, kind, scenarioId) {
  assertKind(kind);
  const scenario = getScanScenario(kind, scenarioId);
  const key = scanKey(kind);
  const scan = scanViewFromScenario(state[key], scenario);
  const completionId = scenario.completionId ?? scenario.id;
  return outcome({
    ...replaceScan(state, kind, scan),
    scanScenarioIds: { ...state.scanScenarioIds, [kind]: completionId },
  });
}

/** Finish the current simulated scan using the scenario chosen for that radio. */
export function completeScan(state, kind) {
  assertKind(kind);
  const key = scanKey(kind);
  if (state[key].stage !== ScanStage.RUNNING) return outcome(state);

  let scenario = getScanScenario(kind, state.scanScenarioIds[kind]);
  if (scenario.stage === ScanStage.IDLE || scenario.stage === ScanStage.RUNNING) {
    scenario = getScanScenario(kind, scenario.completionId ?? ScanScenarioId.THREE);
  }
  const scan = scanViewFromScenario(state[key], scenario);
  let next = replaceScan(state, kind, scan);
  next = appendLog(next, {
    type: Effect.SCAN_COMPLETED,
    kind,
    scenarioId: scenario.id,
    total: scan.total,
    stored: scan.count,
    success: scan.stage === ScanStage.READY,
    message: scan.stage === ScanStage.READY
      ? `${kind.toUpperCase()} 모의 검색 완료: ${scan.total}개 발견, ${scan.count}개 저장`
      : `${kind.toUpperCase()} 모의 검색 오류`,
  });
  return outcome(next, [
    Object.freeze({
      type: Effect.SCAN_COMPLETED,
      kind,
      scenarioId: scenario.id,
      total: scan.total,
      stored: scan.count,
      success: scan.stage === ScanStage.READY,
      simulated: true,
    }),
  ]);
}

/** Complete the harmless browser-only USB mock requested by an OK press. */
export function completeUsbMock(state) {
  if (!state.badUsbRunning) return outcome(state);
  const payload = USB_PAYLOADS[state.badUsbPayloadIndex];
  let next = { ...state, badUsbRunning: false, badUsbExecuted: true };
  next = appendLog(next, {
    type: Effect.USB_MOCK_COMPLETED,
    payloadId: payload.id,
    payloadName: payload.name,
    simulated: true,
    message: `${payload.name} 모의 시퀀스 완료`,
  });
  return outcome(next, [
    Object.freeze({
      type: Effect.USB_MOCK_COMPLETED,
      payloadId: payload.id,
      payloadName: payload.name,
      simulated: true,
    }),
  ]);
}

export function selectedPage(state, kind) {
  assertKind(kind);
  return Math.floor(state[scanKey(kind)].selected / ROWS_PER_PAGE);
}
