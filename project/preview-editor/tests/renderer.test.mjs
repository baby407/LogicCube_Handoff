import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import test from "node:test";
import { fileURLToPath } from "node:url";

import {
  MemorySurface,
  ScanStage,
  Screen,
  asciiText,
  fitText,
  renderScreen,
} from "../src/renderer.js";
import { validateDesign } from "../src/validation.js";

const testDirectory = path.dirname(fileURLToPath(import.meta.url));
const projectRoot = path.resolve(testDirectory, "../..");
const snapshotRoot = path.resolve(projectRoot, "../build_snapshots/logiccube-ui-host");
const design = JSON.parse(fs.readFileSync(path.join(projectRoot, "design/logiccube-ui.json"), "utf8"));
const font = JSON.parse(fs.readFileSync(path.join(projectRoot, "preview-editor/generated/font.json"), "utf8"));

function entry(name, rssi, channel, security = "WPA2") {
  return { name, address: "02:11:22:33:44:55", rssi, channel, security };
}

function fixture(wifi) {
  const names = ["Lab_Network", "Classroom_AP", "Guest_WiFi", "Long_Network_Name_1234567890123456", "<hidden>", "Test_6"];
  return {
    count: 6,
    total: 8,
    selected: 0,
    stage: ScanStage.READY,
    entries: names.map((name, index) => entry(
      wifi ? name : index === 0 ? "Demo Sensor" : index === 1 ? "Classroom Tag" : index === 2 ? "<no name>" : name,
      -52 - index * 9,
      index + 1,
      index === 2 ? "OPEN" : "WPA2",
    )),
  };
}

function render(state, activeDesign = design) {
  const surface = new MemorySurface();
  renderScreen(surface, {
    screen: Screen.MAIN_MENU,
    menuIndex: 0,
    badUsbPayloadIndex: 0,
    badUsbRunning: false,
    badUsbExecuted: false,
    boardFreeHeapKb: 192,
    wifiScan: { count: 0, total: 0, selected: 0, stage: ScanStage.IDLE, entries: [] },
    bleScan: { count: 0, total: 0, selected: 0, stage: ScanStage.IDLE, entries: [] },
    ...state,
  }, activeDesign, font);
  return surface;
}

function ppmPixels(name) {
  const contents = fs.readFileSync(path.join(snapshotRoot, `${name}.ppm`));
  const header = Buffer.from("P6\n480 320\n255\n");
  assert.deepEqual(contents.subarray(0, header.length), header, `${name}: unexpected PPM header`);
  return contents.subarray(header.length);
}

function assertSnapshot(name, state) {
  assert.deepEqual(Buffer.from(render(state).toRgbBytes()), ppmPixels(name), `${name}: pixel mismatch`);
}

test("text sanitizing matches the firmware contract", () => {
  assert.equal(asciiText("abc\n\t"), "abc??");
  assert.equal(asciiText("가나"), "??");
  assert.equal(fitText("123456789", 8), "12345...");
  assert.equal(fitText("123", 3), "");
});

test("all first-stage screens render within the fixed framebuffer", () => {
  const wifi = fixture(true);
  const ble = fixture(false);
  const states = [
    { screen: Screen.MAIN_MENU },
    { screen: Screen.MENU_INFO },
    { screen: Screen.MODULES },
    { screen: Screen.USB_HID },
    { screen: Screen.WIFI_SCAN, wifiScan: wifi },
    { screen: Screen.BLE_SCAN, bleScan: ble },
    { screen: Screen.WIFI_DETAIL, wifiScan: wifi },
    { screen: Screen.BLE_DETAIL, bleScan: ble },
    { screen: Screen.BOARD_INFO },
  ];
  for (const state of states) assert.doesNotThrow(() => render(state), state.screen);
});

test("a valid edited boundary theme applies to every screen without leaving the framebuffer", () => {
  const edited = structuredClone(design);
  Object.assign(edited.colors, {
    background: "#000000",
    panel: "#102030",
    selected: "#204050",
    accent: "#00FFFF",
  });
  Object.assign(edited.layout, {
    margin: 16,
    headerHeight: 40,
    footerHeight: 30,
    homeTop: 46,
    homeListWidth: 204,
    homeColumnGap: 10,
    homeRowHeight: 36,
    homeRowGap: 4,
    listTop: 72,
    listRowHeight: 58,
    listRowGap: 4,
    usbTop: 86,
    usbRowHeight: 48,
    usbRowGap: 8,
  });
  Object.assign(edited.font, { titleScale: 1, nameScale: 1 });
  assert.equal(validateDesign(edited), edited);

  const wifi = fixture(true);
  const ble = fixture(false);
  const states = [
    { screen: Screen.MAIN_MENU },
    { screen: Screen.MENU_INFO, menuIndex: 4 },
    { screen: Screen.MODULES },
    { screen: Screen.USB_HID, badUsbPayloadIndex: 1 },
    { screen: Screen.WIFI_SCAN, wifiScan: wifi },
    { screen: Screen.WIFI_DETAIL, wifiScan: wifi },
    { screen: Screen.BLE_SCAN, bleScan: ble },
    { screen: Screen.BLE_DETAIL, bleScan: ble },
    { screen: Screen.BOARD_INFO },
  ];
  for (const state of states) assert.doesNotThrow(() => render(state, edited), state.screen);
});

test("browser renderer matches the approved firmware framebuffer snapshots", () => {
  const wifi = fixture(true);
  const ble = fixture(false);
  assertSnapshot("home", { screen: Screen.MAIN_MENU });
  assertSnapshot("activity-info", { screen: Screen.MENU_INFO, menuIndex: 2 });
  assertSnapshot("usb", { screen: Screen.USB_HID });
  assertSnapshot("wifi-idle", { screen: Screen.WIFI_SCAN });
  assertSnapshot("wifi", { screen: Screen.WIFI_SCAN, wifiScan: wifi });
  assertSnapshot("wifi-page2", { screen: Screen.WIFI_SCAN, wifiScan: { ...wifi, selected: 3 } });
  assertSnapshot("wifi-detail", { screen: Screen.WIFI_DETAIL, wifiScan: { ...wifi, selected: 3 } });
  assertSnapshot("ble", { screen: Screen.BLE_SCAN, bleScan: ble });
  assertSnapshot("ble-detail-long", {
    screen: Screen.BLE_DETAIL,
    bleScan: { ...ble, entries: [{ ...ble.entries[0], name: "X".repeat(100) }, ...ble.entries.slice(1)] },
  });
  assertSnapshot("wifi-busy", {
    screen: Screen.WIFI_SCAN,
    wifiScan: { count: 0, total: 0, selected: 0, stage: ScanStage.RUNNING, entries: [] },
  });
  assertSnapshot("wifi-empty", {
    screen: Screen.WIFI_SCAN,
    wifiScan: { count: 0, total: 0, selected: 0, stage: ScanStage.READY, entries: [] },
  });
  assertSnapshot("wifi-error", {
    screen: Screen.WIFI_SCAN,
    wifiScan: { count: 0, total: 0, selected: 0, stage: ScanStage.FAILED, entries: [] },
  });
  assertSnapshot("modules", { screen: Screen.MODULES });
  assertSnapshot("board-info", { screen: Screen.BOARD_INFO });
});
