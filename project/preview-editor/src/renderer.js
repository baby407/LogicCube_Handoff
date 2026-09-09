import { ScanStage, Screen } from "./navigation.js";

export { ScanStage, Screen };

const WIDTH = 480;
const HEIGHT = 320;

const MENU_TITLES = ["WiFi Scan", "BLE Scan", "USB HID Demo", "Modules", "Board Info"];
const MENU_CATEGORIES = ["DISCOVERY", "DISCOVERY", "USB EDUCATION", "EXPANSION", "SYSTEM"];
const MENU_DESCRIPTIONS = [
  ["Find nearby networks.", "Compare signal strength.", "Read channel and security."],
  ["Find advertising devices.", "Compare signal strength.", "Read names and addresses."],
  ["See keyboard input in action.", "Choose a harmless demo.", "Use your practice PC only."],
  ["Module bus is planned.", "Pin map is not confirmed.", "No detection is performed."],
  ["Review board and firmware.", "Check display and buttons.", "View available memory."],
];
const MENU_BADGES = ["2.4 GHz", "Bluetooth LE", "MANUAL", "PLANNED", "ESP32-S3"];
const USB_NAMES = ["Notepad Test", "CMD Ping Test"];

function stateScreen(state) {
  return state.screen ?? state.currentScreen ?? Screen.MAIN_MENU;
}

function scanState(state, kind) {
  return state[kind === "wifi" ? "wifiScan" : "bleScan"] ?? {
    entries: [], count: 0, total: 0, selected: 0, stage: ScanStage.IDLE,
  };
}

function fontColumns(font) {
  if (font.columns instanceof Uint8Array) return font.columns;
  if (Array.isArray(font.columns)) return Uint8Array.from(font.columns);
  if (typeof font.columnsHex !== "string" || font.columnsHex.length % 2) {
    throw new Error("Invalid LogicCube bitmap font data");
  }
  const bytes = new Uint8Array(font.columnsHex.length / 2);
  for (let i = 0; i < bytes.length; i += 1) {
    bytes[i] = Number.parseInt(font.columnsHex.slice(i * 2, i * 2 + 2), 16);
  }
  font.columns = bytes;
  return bytes;
}

export function rgb565(value) {
  const n = Number.parseInt(value.slice(1), 16);
  return ((n >>> 19) << 11) | (((n >>> 10) & 63) << 5) | ((n >>> 3) & 31);
}

export function rgb565ToRgb(value) {
  return [
    Math.floor(((value >>> 11) & 31) * 255 / 31),
    Math.floor(((value >>> 5) & 63) * 255 / 63),
    Math.floor((value & 31) * 255 / 31),
  ];
}

function packedRgb(value) {
  const [r, g, b] = rgb565ToRgb(rgb565(value));
  return (r << 16) | (g << 8) | b;
}

function cssRgb(packed) {
  return `#${packed.toString(16).padStart(6, "0")}`;
}

export class CanvasSurface {
  constructor(context) {
    this.context = context;
    this.context.imageSmoothingEnabled = false;
    this.lastColor = -1;
  }

  fillRect(x, y, width, height, color) {
    if (color !== this.lastColor) {
      this.context.fillStyle = cssRgb(color);
      this.lastColor = color;
    }
    this.context.fillRect(x, y, width, height);
  }
}

export class MemorySurface {
  constructor(width = WIDTH, height = HEIGHT) {
    this.width = width;
    this.height = height;
    this.pixels = new Uint32Array(width * height);
    this.writes = 0;
  }

  fillRect(x, y, width, height, color) {
    if (!Number.isInteger(x) || !Number.isInteger(y) || !Number.isInteger(width) ||
        !Number.isInteger(height) || width <= 0 || height <= 0 || x < 0 || y < 0 ||
        x + width > this.width || y + height > this.height) {
      throw new RangeError(`Out-of-bounds draw: ${x},${y} ${width}x${height}`);
    }
    for (let row = y; row < y + height; row += 1) {
      this.pixels.fill(color, row * this.width + x, row * this.width + x + width);
    }
    this.writes += width * height;
  }

  toRgbBytes() {
    const bytes = new Uint8Array(this.pixels.length * 3);
    for (let i = 0; i < this.pixels.length; i += 1) {
      bytes[i * 3] = this.pixels[i] >>> 16;
      bytes[i * 3 + 1] = (this.pixels[i] >>> 8) & 0xff;
      bytes[i * 3 + 2] = this.pixels[i] & 0xff;
    }
    return bytes;
  }
}

export function asciiText(value) {
  let result = "";
  for (const character of String(value ?? "")) {
    const code = character.codePointAt(0);
    result += code >= 32 && code <= 126 ? character : "?";
  }
  return result;
}

export function fitText(value, maxChars) {
  const text = String(value);
  if (maxChars <= 3) return "";
  return text.length <= maxChars ? text : `${text.slice(0, maxChars - 3)}...`;
}

function createPrimitives(surface, design, font) {
  const color = Object.fromEntries(
    Object.entries(design.colors).map(([name, value]) => [name, packedRgb(value)]),
  );
  const layout = design.layout;
  const scale = design.font;
  const columns = fontColumns(font);
  const first = font.firstCodePoint ?? 32;

  const fillRect = (x, y, width, height, fill) => surface.fillRect(x, y, width, height, fill);
  const hLine = (x, y, width, fill) => fillRect(x, y, width, 1, fill);
  const vLine = (x, y, height, fill) => fillRect(x, y, 1, height, fill);
  const rect = (x, y, width, height, fill) => {
    hLine(x, y, width, fill);
    hLine(x, y + height - 1, width, fill);
    vLine(x, y, height, fill);
    vLine(x + width - 1, y, height, fill);
  };
  const drawChar = (x, y, character, foreground, background, size) => {
    let code = String(character).charCodeAt(0);
    if (code < 32 || code > 127) code = 63;
    for (let yy = 0; yy < 8; yy += 1) {
      for (let xx = 0; xx < 6; xx += 1) {
        const byte = xx < 5 ? columns[(code - first) * 5 + xx] : 0;
        const on = xx < 5 && ((byte >>> yy) & 1) !== 0;
        fillRect(x + xx * size, y + yy * size, size, size, on ? foreground : background);
      }
    }
  };
  const text = (x, y, value, foreground, background, size) => {
    let cursorX = x;
    let cursorY = y;
    for (const character of String(value)) {
      if (character === "\n") {
        cursorX = x;
        cursorY += 10 * size;
      } else {
        drawChar(cursorX, cursorY, character, foreground, background, size);
        cursorX += 6 * size;
      }
    }
  };
  const uiText = (x, y, value, foreground, background, size, width) => {
    text(x, y, fitText(asciiText(value), Math.floor(width / (6 * size))), foreground, background, size);
  };
  const textRight = (edge, y, value, foreground, background, size, width) => {
    const fitted = fitText(asciiText(value), Math.floor(width / (6 * size)));
    text(edge - fitted.length * 6 * size, y, fitted, foreground, background, size);
  };
  return { color, layout, scale, fillRect, hLine, vLine, rect, text, uiText, textRight };
}

function renderWith(p, state) {
  const { color: c, layout: l, scale: s, fillRect, hLine, vLine, rect, text, uiText, textRight } = p;
  const screen = stateScreen(state);
  const menuIndex = state.menuIndex ?? 0;

  const topBar = (title) => {
    fillRect(0, 0, WIDTH, l.headerHeight, c.background);
    hLine(0, l.headerHeight - 1, WIDTH, c.line);
    uiText(l.margin, 10, "LogicCube", c.accent, c.background, s.titleScale, 150);
    textRight(WIDTH - l.margin, 10, title, c.text, c.background,
      title === "MAIN MENU" ? 1 : s.titleScale, 288);
  };
  const bottomBar = (left, center, right) => {
    const y = HEIGHT - l.footerHeight;
    fillRect(0, y, WIDTH, l.footerHeight, c.background);
    hLine(0, y, WIDTH, c.line);
    uiText(l.margin, y + 9, left, c.muted, c.background, 2, 150);
    const middle = fitText(asciiText(center), left.length || right.length ? 14 : 36);
    text((WIDTH - middle.length * 12) / 2, y + 9, middle, c.text, c.background, 2);
    textRight(WIDTH - l.margin, y + 9, right, c.accent, c.background, 2, 132);
  };
  const beginScreen = (title) => {
    fillRect(0, 0, WIDTH, HEIGHT, c.background);
    topBar(title);
  };
  const badge = (x, y, value, foreground, background) => {
    const width = String(value).length * 6 + 12;
    rect(x, y, width, 18, foreground);
    text(x + 6, y + 5, value, foreground, background, 1);
  };
  const keyboardMark = (x, y, foreground) => {
    rect(x, y, 36, 24, foreground);
    for (let row = 0; row < 2; row += 1) {
      for (let column = 0; column < 5; column += 1) {
        fillRect(x + 4 + column * 6, y + 4 + row * 6, 3, 3, foreground);
      }
    }
    fillRect(x + 10, y + 17, 16, 3, foreground);
  };
  const wifiMark = (x, y) => {
    hLine(x + 8, y, 24, c.accent);
    fillRect(x + 2, y + 3, 6, 3, c.accent);
    fillRect(x + 32, y + 3, 6, 3, c.accent);
    hLine(x + 12, y + 10, 16, c.accent);
    fillRect(x + 8, y + 13, 4, 3, c.accent);
    fillRect(x + 28, y + 13, 4, 3, c.accent);
    fillRect(x + 17, y + 22, 6, 6, c.accent);
  };
  const signalBars = (x, bottom, rssi, background) => {
    const bars = rssi >= -50 ? 4 : rssi >= -65 ? 3 : rssi >= -75 ? 2 : 1;
    for (let i = 0; i < 4; i += 1) {
      const height = 4 + i * 4;
      fillRect(x + i * 12, bottom - height, 8, height, background);
      if (i < bars) fillRect(x + i * 12, bottom - height, 8, height, c.accent);
      else rect(x + i * 12, bottom - height, 8, height, c.muted);
    }
  };

  const drawHome = () => {
    beginScreen("MAIN MENU");
    bottomBar("UP/DOWN Move", "RIGHT Info", "OK Open");
    for (let index = 0; index < MENU_TITLES.length; index += 1) {
      const x = l.margin;
      const y = l.homeTop + index * (l.homeRowHeight + l.homeRowGap);
      const selected = index === menuIndex;
      const background = selected ? c.selected : c.panel;
      fillRect(x, y, l.homeListWidth, l.homeRowHeight, background);
      rect(x, y, l.homeListWidth, l.homeRowHeight, selected ? c.accent : c.line);
      if (selected) {
        fillRect(x, y, 4, l.homeRowHeight, c.accent);
        text(x + 8, y + 12, ">", c.accent, background, s.nameScale);
      }
      uiText(x + 30, y + 12, MENU_TITLES[index], selected ? c.accent : c.text,
        background, s.nameScale, index === 3 ? 104 : l.homeListWidth - 36);
      if (index === 3) badge(x + l.homeListWidth - 60, y + 11, "PLANNED", c.warning, background);
    }
    const x = l.margin + l.homeListWidth + l.homeColumnGap;
    const width = WIDTH - l.margin - x;
    const y = l.homeTop;
    const height = 5 * l.homeRowHeight + 4 * l.homeRowGap;
    fillRect(x, y, width, height, c.background);
    vLine(x - 5, y, height, c.line);
    uiText(x + 10, y + 10, MENU_CATEGORIES[menuIndex], c.accent, c.background, 1, width - 20);
    uiText(x + 10, y + 36, MENU_TITLES[menuIndex], c.text, c.background, s.titleScale, width - 20);
    for (let line = 0; line < 3; line += 1) {
      uiText(x + 10, y + 80 + line * 20, MENU_DESCRIPTIONS[menuIndex][line], c.muted, c.background, 1, width - 20);
    }
    if (menuIndex === 0) wifiMark(x + width - 52, y + 148);
    if (menuIndex === 2) keyboardMark(x + width - 48, y + 146, c.accent);
    badge(x + 10, y + height - 24, MENU_BADGES[menuIndex], menuIndex === 3 ? c.warning : c.accent, c.background);
    textRight(x + width - 4, y + height - 17, "OK OPEN", c.text, c.background, 1, 48);
  };

  const drawModules = () => {
    beginScreen("Modules");
    bottomBar("LEFT Back", "", "");
    badge(24, 58, "PLANNED", c.warning, c.background);
    text(24, 104, "Module bus not configured.", c.text, c.background, 2);
    text(24, 144, "Pin map and protocol are not confirmed.", c.muted, c.background, 1);
    text(24, 164, "No module GPIO is configured or read.", c.muted, c.background, 1);
    rect(24, 206, 432, 48, c.line);
    text(40, 226, "Planned: NFC / Radio / GPS / Crypto", c.muted, c.background, 1);
  };

  const drawUsb = () => {
    const selectedIndex = state.badUsbPayloadIndex ?? state.usbIndex ?? 0;
    const running = Boolean(state.badUsbRunning ?? state.usbRunning);
    const executed = Boolean(state.badUsbExecuted ?? state.usbExecuted);
    beginScreen("USB HID Demo");
    text(16, 52, "Choose a demo", c.text, c.background, s.titleScale);
    fillRect(16, 226, 6, 8, c.warning);
    text(28, 226, "Use only on your practice PC.", c.warning, c.background, 1);
    for (let index = 0; index < 2; index += 1) {
      const y = l.usbTop + index * (l.usbRowHeight + l.usbRowGap);
      const selected = index === selectedIndex;
      const background = selected ? c.selected : c.panel;
      fillRect(16, y, 448, l.usbRowHeight, background);
      rect(16, y, 448, l.usbRowHeight, selected ? c.accent : c.line);
      if (selected) {
        fillRect(16, y, 4, l.usbRowHeight, c.accent);
        text(24, y + 18, ">", c.accent, background, s.nameScale);
      }
      uiText(46, y + 18, USB_NAMES[index], selected ? c.accent : c.text, background, s.nameScale, 348);
      keyboardMark(412, y + 14, c.text);
    }
    fillRect(16, 246, 448, 8, c.background);
    text(16, 246, running ? "Running the selected demo..." :
      executed ? "Demo sequence finished." : "Runs only after pressing OK.",
    running || executed ? c.accent : c.muted, c.background, 1);
    if (running) bottomBar("", "Running... please wait", "");
    else bottomBar("LEFT Back", "UP/DOWN Select", "OK Run");
  };

  const drawScanRow = (view, index, wifi) => {
    const row = index % 3;
    const x = l.margin;
    const y = l.listTop + row * (l.listRowHeight + l.listRowGap);
    const width = WIDTH - 2 * x;
    const selected = index === view.selected;
    const background = selected ? c.selected : c.panel;
    const entry = view.entries[index];
    fillRect(x, y, width, l.listRowHeight, background);
    rect(x, y, width, l.listRowHeight, selected ? c.accent : c.line);
    if (selected) fillRect(x, y, 4, l.listRowHeight, c.accent);
    uiText(x + 16, y + 10, entry.name, c.text, background, s.nameScale, 288);
    textRight(x + width - 14, y + 12, `${entry.rssi} dBm`, c.text, background, 2, 120);
    if (wifi) {
      text(x + 16, y + 38, `CH ${entry.channel}`, c.muted, background, 2);
      uiText(x + 94, y + 38, entry.security, entry.security === "OPEN" ? c.warning : c.muted, background, 2, 170);
    } else {
      uiText(x + 16, y + 38, entry.address, c.muted, background, 2, 280);
    }
    signalBars(x + width - 60, y + l.listRowHeight - 10, entry.rssi, background);
  };

  const drawScan = (wifi) => {
    const view = scanState(state, wifi ? "wifi" : "ble");
    beginScreen(wifi ? "WiFi Scan" : "BLE Scan");
    const page = Math.floor((view.selected ?? 0) / 3);
    fillRect(l.margin, 46, WIDTH - 2 * l.margin, 24, c.background);
    let summary;
    if (view.stage === ScanStage.READY) {
      summary = `${view.total} ${wifi ? "AP found" : "devices found"}`;
      if (view.count > 0) summary += `   ${page * 3 + 1}-${Math.min(page * 3 + 3, view.count)}/${view.count} stored`;
    } else if (view.stage === ScanStage.RUNNING) summary = "Searching nearby...";
    else if (view.stage === ScanStage.FAILED) summary = "Scan failed";
    else summary = "Ready to scan";
    uiText(l.margin, 48, summary, c.muted, c.background, 1, 360);
    const stageText = view.stage === ScanStage.READY ? "DONE" : view.stage === ScanStage.RUNNING ? "SCAN" :
      view.stage === ScanStage.FAILED ? "ERROR" : "IDLE";
    textRight(WIDTH - l.margin, 48, stageText, view.stage === ScanStage.FAILED ? c.danger : c.accent,
      c.background, 1, 54);
    if (view.stage === ScanStage.READY && view.count > 0) text(l.margin, 60, "UP/DOWN Select", c.muted, c.background, 1);
    const listHeight = 3 * l.listRowHeight + 2 * l.listRowGap;
    fillRect(l.margin, l.listTop, WIDTH - 2 * l.margin, listHeight, c.background);
    if (view.stage === ScanStage.READY && view.count > 0) {
      for (let index = page * 3; index < Math.min(page * 3 + 3, view.count); index += 1) drawScanRow(view, index, wifi);
    } else {
      const message = view.stage === ScanStage.RUNNING ? "Scanning..." : view.stage === ScanStage.FAILED ? "Unable to scan." :
        view.stage === ScanStage.READY ? (wifi ? "No networks found." : "No devices found.") : "Press OK to scan.";
      text(28, 116, message, view.stage === ScanStage.FAILED ? c.danger : c.text, c.background, 2);
      const detail = view.stage === ScanStage.RUNNING ? (wifi ? "Passive 2.4 GHz scan. Please wait." : "BLE advertising scan: 4 seconds.") :
        view.stage === ScanStage.FAILED ? "Press OK to retry." : view.stage === ScanStage.READY ?
          "Press OK to scan again." : "Results will appear here.";
      text(28, 152, detail, c.muted, c.background, 1);
    }
    if (view.stage === ScanStage.RUNNING) bottomBar("", "Scanning... please wait", "");
    else bottomBar("LEFT Back", view.count > 0 ? "RIGHT Detail" : "", "OK Scan");
  };

  const drawDetail = (wifi) => {
    const view = scanState(state, wifi ? "wifi" : "ble");
    beginScreen(wifi ? "WiFi Detail" : "BLE Detail");
    bottomBar("LEFT List", "UP/DOWN Move", "OK List");
    fillRect(24, 48, 432, 222, c.background);
    if (view.count <= 0) {
      text(24, 64, "No result selected.", c.text, c.background, 2);
      return;
    }
    const entry = view.entries[view.selected];
    const name = asciiText(entry.name);
    uiText(24, 56, name.slice(0, 34), c.text, c.background, 2, 432);
    uiText(24, 80, name.slice(34), c.text, c.background, 2, 432);
    text(24, 124, "Signal", c.muted, c.background, 2);
    text(144, 124, `${entry.rssi} dBm`, c.text, c.background, 3);
    text(24, 158, wifi ? "Channel" : "Address", c.muted, c.background, 2);
    uiText(144, 158, wifi ? String(entry.channel) : entry.address, c.text, c.background, 3, 312);
    if (wifi) {
      text(24, 188, "Security", c.muted, c.background, 2);
      uiText(144, 188, entry.security, entry.security === "OPEN" ? c.warning : c.accent, c.background, 3, 312);
      text(24, 218, "BSSID", c.muted, c.background, 2);
      uiText(144, 218, entry.address, c.text, c.background, 3, 312);
    }
    text(24, 252, wifi ? "Discovery only; no connection." : "Advertising devices only.", c.muted, c.background, 2);
  };

  const drawInfo = () => {
    beginScreen("About this activity");
    bottomBar("LEFT Back", "", "OK Open");
    uiText(24, 58, MENU_TITLES[menuIndex], c.text, c.background, 2, 432);
    badge(24, 98, menuIndex === 3 ? "PLANNED" : "IMPLEMENTED", menuIndex === 3 ? c.warning : c.accent, c.background);
    for (let line = 0; line < 3; line += 1) uiText(24, 142 + line * 26, MENU_DESCRIPTIONS[menuIndex][line], c.muted, c.background, 1, 432);
    uiText(24, 246, menuIndex === 2 ? "OK opens the demo menu; it does not run it." :
      "OK opens the activity screen.", c.muted, c.background, 1, 432);
  };

  const drawBoard = () => {
    beginScreen("Board Info");
    bottomBar("LEFT Back", "", "OK Refresh");
    text(24, 54, "LogicCube Hardware", c.text, c.background, 2);
    rect(24, 86, 432, 182, c.line);
    const labels = ["Board", "Firmware", "Display", "Buttons", "Module bus", "Power", "Free heap"];
    const values = ["ESP32-S3 N16R8", "v4.1 UI", "ILI9488 480x320", "4/5/6/7/15", "PLANNED", "Physical switch"];
    for (let index = 0; index < labels.length; index += 1) {
      text(40, 102 + index * 23, labels[index], c.muted, c.background, 1);
      if (index < values.length) text(176, 102 + index * 23, values[index], index === 4 ? c.warning : c.text, c.background, 1);
    }
    fillRect(176, 240, 260, 8, c.background);
    text(176, 240, `${state.boardFreeHeapKb ?? 192} KB`, c.accent, c.background, 1);
  };

  switch (screen) {
    case Screen.MAIN_MENU: drawHome(); break;
    case Screen.MODULES: drawModules(); break;
    case Screen.USB_HID: drawUsb(); break;
    case Screen.WIFI_SCAN: drawScan(true); break;
    case Screen.BLE_SCAN: drawScan(false); break;
    case Screen.BOARD_INFO: drawBoard(); break;
    case Screen.MENU_INFO: drawInfo(); break;
    case Screen.WIFI_DETAIL: drawDetail(true); break;
    case Screen.BLE_DETAIL: drawDetail(false); break;
    default: throw new Error(`Unsupported screen: ${screen}`);
  }
}

export function renderScreen(surface, state, design, font) {
  if (design.target.width !== WIDTH || design.target.height !== HEIGHT) {
    throw new Error("The preview target must remain 480x320");
  }
  renderWith(createPrimitives(surface, design, font), state);
  return surface;
}

export function renderCanvas(canvas, state, design, font) {
  canvas.width = WIDTH;
  canvas.height = HEIGHT;
  const context = canvas.getContext("2d", { alpha: false });
  return renderScreen(new CanvasSurface(context), state, design, font);
}

export const LCD_WIDTH = WIDTH;
export const LCD_HEIGHT = HEIGHT;
