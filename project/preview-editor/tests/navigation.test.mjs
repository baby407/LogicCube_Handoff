import test from "node:test";
import assert from "node:assert/strict";

import {
  Button,
  Effect,
  MENU_ITEMS,
  SCREEN_LIST,
  SCAN_MAX,
  ScanStage,
  Screen,
  applyScanScenario,
  buttonFromKey,
  completeScan,
  completeUsbMock,
  createInitialState,
  handleButton,
  selectScreen,
  selectedPage,
} from "../src/navigation.js";
import {
  LONG_BLE_NAME,
  LONG_WIFI_NAME,
  SCAN_FIXTURES,
  ScanScenarioId,
} from "../src/fixtures.js";

const press = (state, button) => handleButton(state, button).state;
const show = (state, screen) => selectScreen(state, screen).state;
const scenario = (state, kind, id) => applyScanScenario(state, kind, id).state;

test("exports every firmware screen and both keyboard mappings", () => {
  assert.deepEqual(new Set(SCREEN_LIST), new Set(Object.values(Screen)));
  assert.equal(buttonFromKey("ArrowUp"), Button.UP);
  assert.equal(buttonFromKey("w"), Button.UP);
  assert.equal(buttonFromKey("ArrowDown"), Button.DOWN);
  assert.equal(buttonFromKey("S"), Button.DOWN);
  assert.equal(buttonFromKey("ArrowLeft"), Button.LEFT);
  assert.equal(buttonFromKey("a"), Button.LEFT);
  assert.equal(buttonFromKey("ArrowRight"), Button.RIGHT);
  assert.equal(buttonFromKey("D"), Button.RIGHT);
  assert.equal(buttonFromKey("Enter"), Button.OK);
  assert.equal(buttonFromKey("e"), Button.OK);
  assert.equal(buttonFromKey("Escape"), null);
});

test("home selection wraps at both boundaries and LEFT is inert", () => {
  const initial = createInitialState();
  const left = handleButton(initial, Button.LEFT);
  assert.strictEqual(left.state, initial);
  assert.deepEqual(left.effects, []);

  let state = press(initial, Button.UP);
  assert.equal(state.menuIndex, MENU_ITEMS.length - 1);
  state = press(state, Button.DOWN);
  assert.equal(state.menuIndex, 0);

  state = press(state, Button.RIGHT);
  assert.equal(state.screen, Screen.MENU_INFO);
  state = press(state, Button.LEFT);
  assert.equal(state.screen, Screen.MAIN_MENU);
  state = press(state, Button.OK);
  assert.equal(state.screen, Screen.WIFI_SCAN);
});

test("fixture catalog covers 0/1/3/6/8-found, errors, long names and non-ASCII", () => {
  for (const kind of ["wifi", "ble"]) {
    for (const [id, total, stored, stage] of [
      [ScanScenarioId.EMPTY, 0, 0, ScanStage.READY],
      [ScanScenarioId.ONE, 1, 1, ScanStage.READY],
      [ScanScenarioId.THREE, 3, 3, ScanStage.READY],
      [ScanScenarioId.SIX, 6, 6, ScanStage.READY],
      [ScanScenarioId.EIGHT_FOUND_SIX_STORED, 8, 6, ScanStage.READY],
      [ScanScenarioId.ERROR, 0, 0, ScanStage.FAILED],
    ]) {
      const state = scenario(createInitialState(), kind, id);
      const scan = state[kind === "wifi" ? "wifiScan" : "bleScan"];
      assert.equal(scan.total, total, `${kind}/${id} total`);
      assert.equal(scan.count, stored, `${kind}/${id} stored`);
      assert.equal(scan.entries.length, stored, `${kind}/${id} entries`);
      assert.equal(scan.stage, stage, `${kind}/${id} stage`);
      assert.ok(scan.count <= SCAN_MAX);
    }
    assert.ok(SCAN_FIXTURES[kind][ScanScenarioId.NON_ASCII].entries.some(
      (entry) => /[^\x20-\x7e]/u.test(entry.name),
    ));
  }
  assert.equal(new TextEncoder().encode(LONG_WIFI_NAME).length, 32);
  assert.equal(new TextEncoder().encode(LONG_BLE_NAME).length, 64);
});

test("scan selection wraps, crosses the three-row page boundary, and keeps source immutable", () => {
  const base = show(
    scenario(createInitialState(), "wifi", ScanScenarioId.EIGHT_FOUND_SIX_STORED),
    Screen.WIFI_SCAN,
  );
  const snapshot = structuredClone(base);

  let state = press(base, Button.UP);
  assert.equal(state.wifiScan.selected, 5);
  assert.equal(selectedPage(state, "wifi"), 1);
  state = press(state, Button.DOWN);
  assert.equal(state.wifiScan.selected, 0);
  assert.equal(selectedPage(state, "wifi"), 0);
  state = press(state, Button.DOWN);
  state = press(state, Button.DOWN);
  state = press(state, Button.DOWN);
  assert.equal(state.wifiScan.selected, 3);
  assert.equal(selectedPage(state, "wifi"), 1);
  assert.deepEqual(base, snapshot);
});

test("RIGHT detail and LEFT/OK return preserve list selection and page", () => {
  for (const [kind, list, detail, key] of [
    ["wifi", Screen.WIFI_SCAN, Screen.WIFI_DETAIL, "wifiScan"],
    ["ble", Screen.BLE_SCAN, Screen.BLE_DETAIL, "bleScan"],
  ]) {
    let state = show(
      scenario(createInitialState(), kind, ScanScenarioId.SIX),
      list,
    );
    for (let i = 0; i < 4; i += 1) state = press(state, Button.DOWN);
    assert.equal(state[key].selected, 4);
    assert.equal(selectedPage(state, kind), 1);

    state = press(state, Button.RIGHT);
    assert.equal(state.screen, detail);
    state = press(state, Button.DOWN);
    assert.equal(state[key].selected, 5);
    state = press(state, Button.LEFT);
    assert.equal(state.screen, list);
    assert.equal(state[key].selected, 5);
    assert.equal(selectedPage(state, kind), 1);

    state = press(state, Button.RIGHT);
    state = press(state, Button.OK);
    assert.equal(state.screen, list);
    assert.equal(state[key].selected, 5);
  }
});

test("RIGHT cannot open an empty result and scan completion caps eight found at six stored", () => {
  let state = show(
    scenario(createInitialState(), "wifi", ScanScenarioId.EMPTY),
    Screen.WIFI_SCAN,
  );
  state = press(state, Button.RIGHT);
  assert.equal(state.screen, Screen.WIFI_SCAN);

  state = scenario(state, "wifi", ScanScenarioId.EIGHT_FOUND_SIX_STORED);
  const started = handleButton(state, Button.OK);
  assert.equal(started.state.wifiScan.stage, ScanStage.RUNNING);
  assert.equal(started.state.wifiScan.count, 0);
  assert.deepEqual(started.effects.map((effect) => effect.type), [Effect.SCAN_REQUESTED]);

  const completed = completeScan(started.state, "wifi");
  assert.equal(completed.state.wifiScan.stage, ScanStage.READY);
  assert.equal(completed.state.wifiScan.total, 8);
  assert.equal(completed.state.wifiScan.count, 6);
  assert.deepEqual(completed.effects.map((effect) => effect.type), [Effect.SCAN_COMPLETED]);
});

test("all five inputs are locked while a synchronous scan is running", () => {
  const running = show(
    scenario(createInitialState(), "ble", ScanScenarioId.RUNNING),
    Screen.BLE_SCAN,
  );
  for (const button of Object.values(Button)) {
    const result = handleButton(running, button);
    assert.strictEqual(result.state, running, button);
    assert.deepEqual(result.effects, [], button);
  }
  const completed = completeScan(running, "ble").state;
  assert.equal(completed.bleScan.stage, ScanStage.READY);
  assert.equal(completed.bleScan.count, 3);
});

test("USB mock runs only after explicit OK and exposes a simulated effect/log", () => {
  let state = show(createInitialState(), Screen.USB_HID);
  assert.equal(state.activityLog.length, 0);
  assert.equal(state.badUsbRunning, false);
  assert.equal(state.badUsbExecuted, false);

  for (const button of [Button.RIGHT, Button.UP, Button.DOWN]) {
    const result = handleButton(state, button);
    state = result.state;
    assert.deepEqual(result.effects, []);
    assert.equal(state.badUsbRunning, false);
    assert.equal(state.badUsbExecuted, false);
    assert.equal(state.activityLog.length, 0);
  }

  const started = handleButton(state, Button.OK);
  state = started.state;
  assert.equal(state.badUsbRunning, true);
  assert.equal(state.badUsbExecuted, false);
  assert.equal(started.effects.length, 1);
  assert.equal(started.effects[0].type, Effect.USB_MOCK_EXECUTE);
  assert.equal(started.effects[0].simulated, true);
  assert.equal(state.activityLog.at(-1).type, Effect.USB_MOCK_EXECUTE);

  for (const button of Object.values(Button)) {
    assert.strictEqual(handleButton(state, button).state, state);
  }

  const finished = completeUsbMock(state);
  state = finished.state;
  assert.equal(state.badUsbRunning, false);
  assert.equal(state.badUsbExecuted, true);
  assert.equal(finished.effects[0].type, Effect.USB_MOCK_COMPLETED);
  assert.equal(state.activityLog.at(-1).type, Effect.USB_MOCK_COMPLETED);

  state = press(state, Button.DOWN);
  assert.equal(state.badUsbExecuted, false);
  state = press(state, Button.LEFT);
  assert.equal(state.screen, Screen.MAIN_MENU);
  assert.equal(state.badUsbExecuted, false);
});

test("modules ignore OK and board info refreshes only on OK", () => {
  let state = show(createInitialState(), Screen.MODULES);
  assert.strictEqual(handleButton(state, Button.OK).state, state);
  state = press(state, Button.LEFT);
  assert.equal(state.screen, Screen.MAIN_MENU);

  state = show(state, Screen.BOARD_INFO);
  const refreshed = handleButton(state, Button.OK);
  assert.equal(refreshed.state.boardInfoRevision, 1);
  assert.equal(refreshed.effects[0].type, Effect.BOARD_INFO_REFRESHED);
  assert.equal(press(refreshed.state, Button.RIGHT).boardInfoRevision, 1);
});

test("invalid external selectors fail explicitly", () => {
  assert.throws(() => selectScreen(createInitialState(), "unknown"), RangeError);
  assert.throws(() => handleButton(createInitialState(), "back"), RangeError);
  assert.throws(() => applyScanScenario(createInitialState(), "radio", ScanScenarioId.ONE), RangeError);
  assert.throws(() => applyScanScenario(createInitialState(), "wifi", "missing"), RangeError);
});
