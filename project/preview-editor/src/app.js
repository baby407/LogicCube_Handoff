import {
  Button,
  Effect,
  MENU_ITEMS,
  SCREEN_LABELS,
  ScanStage,
  Screen,
  USB_PAYLOADS,
  applyScanScenario,
  buttonFromKey,
  completeScan,
  completeUsbMock,
  createInitialState,
  handleButton,
  selectScreen,
} from "./navigation.js";
import { SCAN_FIXTURES } from "./fixtures.js";
import { keepsNativeKey } from "./input-policy.js";
import { renderCanvas } from "./renderer.js?v=4";
import { getContrastWarnings, validateDesign, validateDesignResult } from "./validation.js";

const SIDEBAR_SCREENS = [
  Screen.MAIN_MENU,
  Screen.WIFI_SCAN,
  Screen.WIFI_DETAIL,
  Screen.BLE_SCAN,
  Screen.BLE_DETAIL,
  Screen.USB_HID,
  Screen.MODULES,
  Screen.BOARD_INFO,
];

const COLOR_FIELDS = [
  ["background", "배경"], ["panel", "패널"], ["selected", "선택 배경"],
  ["line", "경계선"], ["accent", "강조"], ["text", "본문"],
  ["muted", "보조"], ["warning", "주의"], ["danger", "오류"],
];

const LAYOUT_FIELDS = {
  frame: [
    ["margin", "바깥 여백", 8, 16],
    ["headerHeight", "상단 높이", 34, 40],
    ["footerHeight", "하단 높이", 30, 36],
  ],
  home: [
    ["homeTop", "시작 Y", 46, 52],
    ["homeListWidth", "목록 너비", 204, 214],
    ["homeColumnGap", "열 간격", 10, 16],
    ["homeRowHeight", "행 높이", 36, 42],
    ["homeRowGap", "행 간격", 4, 8],
  ],
  list: [
    ["listTop", "시작 Y", 72, 78],
    ["listRowHeight", "행 높이", 58, 64],
    ["listRowGap", "행 간격", 4, 8],
  ],
  usb: [
    ["usbTop", "시작 Y", 86, 92],
    ["usbRowHeight", "행 높이", 48, 54],
    ["usbRowGap", "행 간격", 8, 12],
  ],
};

const FONT_FIELDS = [
  ["titleScale", "헤더·제목"],
  ["nameScale", "목록 이름"],
];

const elements = {
  canvas: document.querySelector("#lcd-canvas"),
  baselineCanvas: document.querySelector("#baseline-canvas"),
  canvasViewport: document.querySelector("#canvas-viewport"),
  compareControls: document.querySelector("#compare-controls"),
  compareMode: document.querySelector("#compare-mode"),
  comparePosition: document.querySelector("#compare-position"),
  compareDivider: document.querySelector("#compare-divider"),
  pixelGridToggle: document.querySelector("#pixel-grid-toggle"),
  lcdDescription: document.querySelector("#lcd-description"),
  currentScreen: document.querySelector("#current-screen"),
  currentSelection: document.querySelector("#current-selection"),
  screenList: document.querySelector("#screen-list"),
  wifiScenario: document.querySelector("#wifi-scenario"),
  bleScenario: document.querySelector("#ble-scenario"),
  activityLog: document.querySelector("#activity-log"),
  activityAnnouncement: document.querySelector("#activity-announcement"),
  clearLog: document.querySelector("#clear-log"),
  reset: document.querySelector("#reset-button"),
  resetDesign: document.querySelector("#reset-design-button"),
  zoom: document.querySelector("#zoom-select"),
  editStatus: document.querySelector("#edit-status"),
  changeSummary: document.querySelector("#change-summary"),
  designValidation: document.querySelector("#design-validation"),
  designWarnings: document.querySelector("#design-warnings"),
  colorFields: document.querySelector("#color-fields"),
  frameFields: document.querySelector("#frame-fields"),
  homeFields: document.querySelector("#home-fields"),
  listFields: document.querySelector("#list-fields"),
  usbFields: document.querySelector("#usb-fields"),
  fontFields: document.querySelector("#font-fields"),
  error: document.querySelector("#error-banner"),
};

let design;
let baselineDesign;
let font;
let state = createInitialState();
let hiddenLogIds = new Set();
let lastAnnouncedLogId = 0;
const pendingTimers = new Map();

function showError(error) {
  elements.error.textContent = `미리보기를 불러오지 못했습니다: ${error.message}`;
  elements.error.hidden = false;
  console.error(error);
}

function clearError() {
  elements.error.hidden = true;
  elements.error.textContent = "";
}

function cloneDesign(value) {
  return JSON.parse(JSON.stringify(value));
}

function changedDesignKeys() {
  if (!design || !baselineDesign) return [];
  const changed = [];
  for (const group of ["colors", "layout", "font"]) {
    for (const key of Object.keys(baselineDesign[group])) {
      const before = baselineDesign[group][key];
      const after = design[group][key];
      if (typeof before === "string"
        ? before.toUpperCase() !== String(after).toUpperCase()
        : before !== after) {
        changed.push(`${group}.${key}`);
      }
    }
  }
  return changed;
}

function showDesignValidation(message, invalid = false) {
  elements.designValidation.textContent = message;
  elements.designValidation.classList.toggle("is-error", invalid);
  elements.designValidation.classList.toggle("is-valid", !invalid);
}

function renderDesignWarnings() {
  const warnings = getContrastWarnings(design);
  elements.designWarnings.replaceChildren(...warnings.map((warning) => {
    const item = document.createElement("li");
    item.textContent = typeof warning === "string" ? warning : warning.message;
    return item;
  }));
}

function updateDesignStatus() {
  const changed = changedDesignKeys();
  const modified = changed.length > 0;
  elements.editStatus.textContent = modified ? "수정됨 · 세션 전용" : "편집 가능 · 2단계";
  elements.editStatus.classList.toggle("has-changes", modified);
  elements.changeSummary.textContent = modified ? `${changed.length}개 속성 변경` : "기본 디자인";
  elements.resetDesign.disabled = !modified;
  renderDesignWarnings();
}

function updateComparison() {
  const mode = elements.compareMode.value;
  const position = Number(elements.comparePosition.value);
  elements.canvasViewport.dataset.view = mode;
  elements.compareControls.hidden = mode !== "compare";
  elements.baselineCanvas.style.clipPath = mode === "compare"
    ? `inset(0 ${100 - position}% 0 0)`
    : "none";
  elements.compareDivider.style.left = `${position}%`;
}

function updatePixelGrid() {
  const visible = elements.pixelGridToggle.checked && Number(elements.zoom.value) > 1;
  elements.canvasViewport.classList.toggle("grid-enabled", visible);
  elements.pixelGridToggle.title = elements.pixelGridToggle.checked && !visible
    ? "픽셀 격자는 2× 또는 3× 확대에서 표시됩니다."
    : "";
}

function syncDesignControl(group, key) {
  for (const control of document.querySelectorAll(`[data-design-group="${group}"][data-design-key="${key}"]`)) {
    control.value = design[group][key];
    control.setAttribute("aria-invalid", "false");
  }
  for (const output of document.querySelectorAll(`[data-design-output="${group}.${key}"]`)) {
    output.value = design[group][key];
    output.textContent = design[group][key];
  }
}

function syncAllDesignControls() {
  for (const group of ["colors", "layout", "font"]) {
    for (const key of Object.keys(design[group])) syncDesignControl(group, key);
  }
}

function proposeDesignValue(group, key, value, source) {
  const candidate = cloneDesign(design);
  candidate[group][key] = value;
  const result = validateDesignResult(candidate);
  if (!result.valid) {
    source.setAttribute("aria-invalid", "true");
    showDesignValidation(result.error.message, true);
    window.requestAnimationFrame(() => syncDesignControl(group, key));
    return;
  }
  design = candidate;
  syncDesignControl(group, key);
  showDesignValidation("현재 값이 유효합니다.");
  updateDesignStatus();
  render();
}

function createColorFields() {
  const fields = COLOR_FIELDS.map(([key, labelText]) => {
    const label = document.createElement("label");
    label.className = "color-field";
    const input = document.createElement("input");
    input.type = "color";
    input.dataset.designGroup = "colors";
    input.dataset.designKey = key;
    input.setAttribute("aria-label", `${labelText} 색상`);
    const copy = document.createElement("span");
    copy.textContent = labelText;
    const output = document.createElement("output");
    output.dataset.designOutput = `colors.${key}`;
    copy.append(output);
    label.append(input, copy);
    input.addEventListener("input", () => proposeDesignValue("colors", key, input.value.toUpperCase(), input));
    return label;
  });
  elements.colorFields.replaceChildren(...fields);
}

function createRangeFields(container, fields) {
  container.replaceChildren(...fields.map(([key, labelText, min, max]) => {
    const row = document.createElement("label");
    row.className = "range-field";
    const title = document.createElement("span");
    title.textContent = labelText;
    const range = document.createElement("input");
    range.type = "range";
    range.min = min;
    range.max = max;
    range.step = 1;
    range.dataset.designGroup = "layout";
    range.dataset.designKey = key;
    range.setAttribute("aria-label", `${labelText} 슬라이더`);
    const number = document.createElement("input");
    number.type = "number";
    number.min = min;
    number.max = max;
    number.step = 1;
    number.dataset.designGroup = "layout";
    number.dataset.designKey = key;
    number.setAttribute("aria-label", `${labelText} 값`);
    const apply = (control) => {
      const value = Number(control.value);
      proposeDesignValue("layout", key, value, control);
    };
    range.addEventListener("input", () => apply(range));
    number.addEventListener("change", () => apply(number));
    row.append(title, range, number);
    return row;
  }));
}

function createFontFields() {
  elements.fontFields.replaceChildren(...FONT_FIELDS.map(([key, labelText]) => {
    const label = document.createElement("label");
    label.className = "font-field";
    label.append(document.createTextNode(labelText));
    const select = document.createElement("select");
    select.dataset.designGroup = "font";
    select.dataset.designKey = key;
    select.setAttribute("aria-label", `${labelText} 배율`);
    for (const scale of [1, 2]) {
      const option = document.createElement("option");
      option.value = scale;
      option.textContent = `${scale}×`;
      select.append(option);
    }
    select.addEventListener("change", () => proposeDesignValue("font", key, Number(select.value), select));
    label.append(select);
    return label;
  }));
}

function createDesignInspector() {
  createColorFields();
  createRangeFields(elements.frameFields, LAYOUT_FIELDS.frame);
  createRangeFields(elements.homeFields, LAYOUT_FIELDS.home);
  createRangeFields(elements.listFields, LAYOUT_FIELDS.list);
  createRangeFields(elements.usbFields, LAYOUT_FIELDS.usb);
  createFontFields();
  syncAllDesignControls();
  updateDesignStatus();
}

function screenLabel(screen) {
  return SCREEN_LABELS[screen] ?? screen;
}

function scanSelection(view) {
  if (view.stage === ScanStage.RUNNING) return "입력 잠금 · 검색 중";
  if (view.stage === ScanStage.FAILED) return "검색 오류";
  if (view.stage === ScanStage.IDLE) return "검색 전";
  if (view.count <= 0) return "결과 없음";
  return `${view.selected + 1}/${view.count} · ${view.entries[view.selected].name}`;
}

function selectedLabel() {
  switch (state.screen) {
    case Screen.MAIN_MENU:
    case Screen.MENU_INFO:
      return MENU_ITEMS[state.menuIndex].title;
    case Screen.WIFI_SCAN:
    case Screen.WIFI_DETAIL:
      return scanSelection(state.wifiScan);
    case Screen.BLE_SCAN:
    case Screen.BLE_DETAIL:
      return scanSelection(state.bleScan);
    case Screen.USB_HID:
      return USB_PAYLOADS[state.badUsbPayloadIndex].name;
    case Screen.MODULES:
      return "해당 없음 · PLANNED";
    case Screen.BOARD_INFO:
      return "예제 메모리 값";
    default:
      return "-";
  }
}

function scanSummary(kind, view) {
  const name = kind === "wifi" ? "Wi-Fi" : "BLE";
  if (view.stage === ScanStage.RUNNING) return `${name} 검색 중. 다섯 버튼 입력이 잠겨 있습니다.`;
  if (view.stage === ScanStage.FAILED) return `${name} 검색 오류. OK를 눌러 다시 검색할 수 있습니다.`;
  if (view.stage === ScanStage.IDLE) return `${name} 검색 전. OK를 누르면 모의 검색을 시작합니다.`;
  if (view.count <= 0) return `${name} 검색 완료. 발견 결과가 없습니다.`;
  const entry = view.entries[view.selected];
  const detail = kind === "wifi"
    ? `채널 ${entry.channel}, 보안 ${entry.security}, 주소 ${entry.address}`
    : `주소 ${entry.address}`;
  return `${name} ${view.total}개 발견, ${view.count}개 저장. ${view.selected + 1}번째 ${entry.name}, 신호 ${entry.rssi} dBm, ${detail}.`;
}

function lcdSummary() {
  switch (state.screen) {
    case Screen.MAIN_MENU:
      return `홈 메뉴. ${MENU_ITEMS[state.menuIndex].title} 선택.`;
    case Screen.MENU_INFO:
      return `${MENU_ITEMS[state.menuIndex].title} 기능 설명 화면.`;
    case Screen.WIFI_SCAN:
    case Screen.WIFI_DETAIL:
      return scanSummary("wifi", state.wifiScan);
    case Screen.BLE_SCAN:
    case Screen.BLE_DETAIL:
      return scanSummary("ble", state.bleScan);
    case Screen.USB_HID: {
      const status = state.badUsbRunning ? "모의 실행 중" : state.badUsbExecuted ? "모의 시퀀스 완료" : "실행 전";
      return `USB HID 교육 데모. ${USB_PAYLOADS[state.badUsbPayloadIndex].name} 선택, ${status}. 실제 PC 입력은 보내지 않습니다.`;
    }
    case Screen.MODULES:
      return "모듈 화면. 버스 핀과 프로토콜이 확정되지 않아 계획 상태이며 감지를 수행하지 않습니다.";
    case Screen.BOARD_INFO:
      return `보드 정보. ESP32-S3 N16R8, ILI9488 480×320, 예제 가용 메모리 ${state.boardFreeHeapKb ?? 192} KB.`;
    default:
      return screenLabel(state.screen);
  }
}

function createSidebar() {
  elements.screenList.replaceChildren(...SIDEBAR_SCREENS.map((screen) => {
    const button = document.createElement("button");
    button.type = "button";
    button.className = "screen-button";
    button.dataset.screen = screen;
    button.textContent = screenLabel(screen);
    button.addEventListener("click", () => {
      commit(selectScreen(state, screen));
    });
    return button;
  }));
}

function fillScenarioSelect(select, kind) {
  const options = Object.values(SCAN_FIXTURES[kind]).map((scenario) => {
    const option = document.createElement("option");
    option.value = scenario.id;
    option.textContent = scenario.label;
    return option;
  });
  select.replaceChildren(...options);
  select.addEventListener("change", () => {
    cancelTimer(`scan-${kind}`);
    commit(applyScanScenario(state, kind, select.value));
  });
}

function renderLog() {
  const entries = state.activityLog.filter((entry) => !hiddenLogIds.has(entry.id));
  const newest = entries.at(-1);
  if (newest && newest.id > lastAnnouncedLogId) {
    elements.activityAnnouncement.textContent = newest.message;
    lastAnnouncedLogId = newest.id;
  }
  if (entries.length === 0) {
    const empty = document.createElement("li");
    empty.className = "empty-log";
    empty.textContent = "아직 실행 기록이 없습니다.";
    elements.activityLog.replaceChildren(empty);
    return;
  }
  elements.activityLog.replaceChildren(...entries.map((entry) => {
    const item = document.createElement("li");
    const message = document.createElement("strong");
    message.textContent = entry.message;
    item.append(message);
    return item;
  }));
  elements.activityLog.scrollTop = elements.activityLog.scrollHeight;
}

function render() {
  if (!design || !baselineDesign || !font) return;
  try {
    renderCanvas(elements.canvas, state, design, font);
    renderCanvas(elements.baselineCanvas, state, baselineDesign, font);
    clearError();
  } catch (error) {
    showError(error);
    return;
  }
  elements.currentScreen.textContent = screenLabel(state.screen);
  elements.currentSelection.textContent = selectedLabel();
  elements.lcdDescription.textContent = lcdSummary();
  for (const button of elements.screenList.querySelectorAll("[data-screen]")) {
    button.setAttribute("aria-current", button.dataset.screen === state.screen ? "page" : "false");
  }
  elements.wifiScenario.value = state.wifiScan.scenarioId;
  elements.bleScenario.value = state.bleScan.scenarioId;
  updateComparison();
  renderLog();
}

function cancelTimer(key) {
  const timer = pendingTimers.get(key);
  if (timer !== undefined) window.clearTimeout(timer);
  pendingTimers.delete(key);
}

function schedule(key, delay, callback) {
  cancelTimer(key);
  const timer = window.setTimeout(() => {
    pendingTimers.delete(key);
    callback();
  }, delay);
  pendingTimers.set(key, timer);
}

function processEffects(effects) {
  for (const effect of effects) {
    if (effect.type === Effect.SCAN_REQUESTED) {
      schedule(`scan-${effect.kind}`, effect.kind === "wifi" ? 1100 : 1400, () => {
        commit(completeScan(state, effect.kind));
      });
    } else if (effect.type === Effect.USB_MOCK_EXECUTE) {
      schedule("usb", 850, () => commit(completeUsbMock(state)));
    } else if (effect.type === Effect.BOARD_INFO_REFRESHED) {
      const samples = [192, 190, 191];
      state = { ...state, boardFreeHeapKb: samples[state.boardInfoRevision % samples.length] };
    }
  }
}

function commit(result) {
  state = result.state;
  processEffects(result.effects ?? []);
  render();
}

function press(button) {
  commit(handleButton(state, button));
}

function animateButton(button) {
  const element = document.querySelector(`[data-button="${button}"]`);
  if (!element) return;
  element.classList.add("is-pressed");
  window.setTimeout(() => element.classList.remove("is-pressed"), 110);
}

function bindInputs() {
  for (const button of document.querySelectorAll("[data-button]")) {
    button.addEventListener("click", () => press(button.dataset.button));
  }
  window.addEventListener("keydown", (event) => {
    if (event.repeat || keepsNativeKey(event.target, event.key)) return;
    const button = buttonFromKey(event.key);
    if (!button) return;
    event.preventDefault();
    animateButton(button);
    press(button);
  });
  elements.zoom.addEventListener("change", () => {
    document.documentElement.style.setProperty("--zoom", elements.zoom.value);
    updatePixelGrid();
  });
  elements.pixelGridToggle.addEventListener("change", updatePixelGrid);
  elements.compareMode.addEventListener("change", updateComparison);
  elements.comparePosition.addEventListener("input", updateComparison);
  elements.reset.addEventListener("click", () => {
    for (const key of pendingTimers.keys()) cancelTimer(key);
    state = createInitialState();
    hiddenLogIds = new Set();
    lastAnnouncedLogId = 0;
    elements.activityAnnouncement.textContent = "";
    render();
  });
  elements.resetDesign.addEventListener("click", () => {
    design = cloneDesign(baselineDesign);
    syncAllDesignControls();
    showDesignValidation("기본 디자인으로 되돌렸습니다.");
    updateDesignStatus();
    render();
  });
  elements.clearLog.addEventListener("click", () => {
    hiddenLogIds = new Set(state.activityLog.map((entry) => entry.id));
    elements.activityAnnouncement.textContent = "";
    renderLog();
  });
}

async function loadJson(url) {
  const response = await fetch(url, { cache: "no-store" });
  if (!response.ok) throw new Error(`${url} 응답 ${response.status}`);
  return response.json();
}

async function start() {
  createSidebar();
  fillScenarioSelect(elements.wifiScenario, "wifi");
  fillScenarioSelect(elements.bleScenario, "ble");
  bindInputs();
  try {
    [design, font] = await Promise.all([
      loadJson("../design/logiccube-ui.json"),
      loadJson("./generated/font.json"),
    ]);
    validateDesign(design);
    baselineDesign = cloneDesign(design);
    createDesignInspector();
    updatePixelGrid();
    render();
  } catch (error) {
    showError(error);
  }
}

start();
