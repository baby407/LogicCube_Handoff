/**
 * Regenerate the two browser golden frames affected by an intentional detail
 * layout change. The firmware source must compile successfully first. When a
 * host C++ compiler is available, tools/test_ui.py remains the independent
 * source for all framebuffer snapshots.
 */
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

import {
  MemorySurface,
  ScanStage,
  Screen,
  renderScreen,
} from "../preview-editor/src/renderer.js";

const projectRoot = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..");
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

function render(state) {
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
  }, design, font);
  return surface;
}

function writePpm(name, state) {
  const header = Buffer.from("P6\n480 320\n255\n");
  const pixels = Buffer.from(render(state).toRgbBytes());
  fs.writeFileSync(path.join(snapshotRoot, `${name}.ppm`), Buffer.concat([header, pixels]));
  process.stdout.write(`Updated ${name}.ppm\n`);
}

const wifi = fixture(true);
const ble = fixture(false);
writePpm("wifi-detail", {
  screen: Screen.WIFI_DETAIL,
  wifiScan: { ...wifi, selected: 3 },
});
writePpm("ble-detail-long", {
  screen: Screen.BLE_DETAIL,
  bleScan: {
    ...ble,
    entries: [{ ...ble.entries[0], name: "X".repeat(100) }, ...ble.entries.slice(1)],
  },
});
