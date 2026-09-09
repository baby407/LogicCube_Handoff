/**
 * Browser-side validation for the bounded LogicCube v1 design contract.
 *
 * Keep the blocking rules in sync with tools/generate_ui_theme.py. Contrast
 * checks are intentionally advisory and never make an otherwise valid design
 * fail validation.
 */

export const COLOR_KEYS = Object.freeze([
  "background",
  "panel",
  "selected",
  "line",
  "accent",
  "text",
  "muted",
  "warning",
  "danger",
]);

export const LAYOUT_RANGES = Object.freeze({
  margin: Object.freeze([8, 16]),
  headerHeight: Object.freeze([34, 40]),
  footerHeight: Object.freeze([30, 36]),
  homeTop: Object.freeze([46, 52]),
  homeListWidth: Object.freeze([204, 214]),
  homeColumnGap: Object.freeze([10, 16]),
  homeRowHeight: Object.freeze([36, 42]),
  homeRowGap: Object.freeze([4, 8]),
  listTop: Object.freeze([72, 78]),
  listRowHeight: Object.freeze([58, 64]),
  listRowGap: Object.freeze([4, 8]),
  usbTop: Object.freeze([86, 92]),
  usbRowHeight: Object.freeze([48, 54]),
  usbRowGap: Object.freeze([8, 12]),
});

const ROOT_KEYS = Object.freeze(["schemaVersion", "target", "colors", "layout", "font"]);
const TARGET_KEYS = Object.freeze(["width", "height", "font"]);
const FONT_KEYS = Object.freeze(["titleScale", "nameScale", "metaScale"]);
const HEX_COLOR = /^#[0-9a-fA-F]{6}$/;

const GROUP_LABELS = Object.freeze({
  design: "디자인",
  target: "대상 화면",
  colors: "색상",
  layout: "배치",
  font: "글꼴",
});

const COLOR_LABELS = Object.freeze({
  background: "배경색",
  panel: "패널색",
  selected: "선택 배경색",
  line: "경계선색",
  accent: "강조색",
  text: "본문색",
  muted: "보조 본문색",
  warning: "주의색",
  danger: "오류색",
});

const CONTRAST_PAIRS = Object.freeze([
  ["text", "background"],
  ["text", "panel"],
  ["text", "selected"],
  ["muted", "background"],
  ["muted", "panel"],
  ["muted", "selected"],
  ["accent", "background"],
  ["accent", "panel"],
  ["accent", "selected"],
  ["warning", "background"],
  ["warning", "panel"],
  ["warning", "selected"],
  ["danger", "background"],
]);

export class DesignValidationError extends Error {
  constructor(code, path, message) {
    super(message);
    this.name = "DesignValidationError";
    this.code = code;
    this.path = path;
  }
}

function fail(code, path, message) {
  throw new DesignValidationError(code, path, message);
}

function isRecord(value) {
  return typeof value === "object" && value !== null && !Array.isArray(value);
}

function assertExactKeys(value, expectedKeys, path) {
  const label = GROUP_LABELS[path] ?? path;
  if (!isRecord(value)) {
    fail("invalid-group", path, `${label} 데이터는 객체 형식이어야 합니다.`);
  }

  const actualKeys = Object.keys(value);
  const expected = new Set(expectedKeys);
  const actual = new Set(actualKeys);
  const missing = expectedKeys.filter((key) => !actual.has(key));
  const unknown = actualKeys.filter((key) => !expected.has(key));

  if (missing.length > 0) {
    fail(
      "missing-key",
      path,
      `${label}에 필수 항목이 없습니다: ${missing.join(", ")}.`,
    );
  }
  if (unknown.length > 0) {
    fail(
      "unknown-key",
      path,
      `${label}에 지원하지 않는 항목이 있습니다: ${unknown.join(", ")}.`,
    );
  }
}

function assertInteger(value, path, message) {
  if (!Number.isInteger(value)) fail("invalid-integer", path, message);
}

/**
 * Validate a design with the same blocking contract as generate_ui_theme.py.
 * The input is not cloned or mutated; successful validation returns it.
 */
export function validateDesign(design) {
  assertExactKeys(design, ROOT_KEYS, "design");

  if (!Number.isInteger(design.schemaVersion) || design.schemaVersion !== 1) {
    fail(
      "unsupported-schema",
      "schemaVersion",
      "schemaVersion은 정수 1이어야 합니다.",
    );
  }

  assertExactKeys(design.target, TARGET_KEYS, "target");
  assertInteger(
    design.target.width,
    "target.width",
    "대상 화면 너비는 정수여야 합니다.",
  );
  assertInteger(
    design.target.height,
    "target.height",
    "대상 화면 높이는 정수여야 합니다.",
  );
  if (
    design.target.width !== 480 ||
    design.target.height !== 320 ||
    design.target.font !== "logiccube-5x7-ascii"
  ) {
    fail(
      "unsupported-target",
      "target",
      "대상 화면은 480×320 및 logiccube-5x7-ascii 글꼴로 고정되어 있습니다.",
    );
  }

  assertExactKeys(design.colors, COLOR_KEYS, "colors");
  for (const key of COLOR_KEYS) {
    if (typeof design.colors[key] !== "string" || !HEX_COLOR.test(design.colors[key])) {
      fail(
        "invalid-color",
        `colors.${key}`,
        `${COLOR_LABELS[key]}은 #RRGGBB 형식이어야 합니다.`,
      );
    }
  }

  const layoutKeys = Object.keys(LAYOUT_RANGES);
  assertExactKeys(design.layout, layoutKeys, "layout");
  for (const key of layoutKeys) {
    const [minimum, maximum] = LAYOUT_RANGES[key];
    const value = design.layout[key];
    if (!Number.isInteger(value) || value < minimum || value > maximum) {
      fail(
        "invalid-layout-value",
        `layout.${key}`,
        `${key}은 ${minimum}~${maximum} 범위의 정수여야 합니다.`,
      );
    }
  }

  assertExactKeys(design.font, FONT_KEYS, "font");
  for (const key of FONT_KEYS) {
    const allowed = key === "metaScale" ? [1] : [1, 2];
    if (!Number.isInteger(design.font[key]) || !allowed.includes(design.font[key])) {
      fail(
        "unsupported-font-scale",
        `font.${key}`,
        key === "metaScale"
          ? "metaScale은 첫 버전에서 정수 1로 고정되어 있습니다."
          : `${key}은 정수 1 또는 2여야 합니다.`,
      );
    }
  }

  const layout = design.layout;
  const footerTop = 320 - layout.footerHeight;
  if (
    layout.homeTop + 5 * layout.homeRowHeight + 4 * layout.homeRowGap >
    footerTop - 6
  ) {
    fail(
      "home-footer-overlap",
      "layout",
      "홈의 마지막 행이 하단 안내 영역과 겹칩니다. homeTop, homeRowHeight 또는 homeRowGap을 줄이세요.",
    );
  }
  if (
    layout.listTop + 3 * layout.listRowHeight + 2 * layout.listRowGap >
    footerTop - 6
  ) {
    fail(
      "list-footer-overlap",
      "layout",
      "스캔 목록의 마지막 행이 하단 안내 영역과 겹칩니다. listTop, listRowHeight, listRowGap 또는 footerHeight를 줄이세요.",
    );
  }
  if (layout.usbTop + 2 * layout.usbRowHeight + layout.usbRowGap > 218) {
    fail(
      "usb-notice-overlap",
      "layout",
      "USB 메뉴가 실습 PC 안내 영역과 겹칩니다. usbTop, usbRowHeight 또는 usbRowGap을 줄이세요.",
    );
  }
  if (480 - 2 * layout.margin - layout.homeListWidth - layout.homeColumnGap < 216) {
    fail(
      "home-description-too-narrow",
      "layout",
      "홈 설명 영역 너비가 216px보다 좁습니다. margin, homeListWidth 또는 homeColumnGap을 줄이세요.",
    );
  }

  return design;
}

function rgb565Channels(value) {
  const source = Number.parseInt(value.slice(1), 16);
  const packed =
    ((source >>> 19) << 11) |
    (((source >>> 10) & 63) << 5) |
    ((source >>> 3) & 31);
  return [
    Math.floor(((packed >>> 11) & 31) * 255 / 31),
    Math.floor(((packed >>> 5) & 63) * 255 / 63),
    Math.floor((packed & 31) * 255 / 31),
  ];
}

function relativeLuminance(value) {
  const channels = rgb565Channels(value).map((channel) => {
    const normalized = channel / 255;
    return normalized <= 0.04045
      ? normalized / 12.92
      : ((normalized + 0.055) / 1.055) ** 2.4;
  });
  return 0.2126 * channels[0] + 0.7152 * channels[1] + 0.0722 * channels[2];
}

/** Calculate contrast after the same RGB565 quantization used by the LCD. */
export function contrastRatio(foreground, background) {
  if (!HEX_COLOR.test(foreground) || !HEX_COLOR.test(background)) {
    throw new TypeError("대비 계산 색상은 #RRGGBB 형식이어야 합니다.");
  }
  const foregroundLuminance = relativeLuminance(foreground);
  const backgroundLuminance = relativeLuminance(background);
  return (
    (Math.max(foregroundLuminance, backgroundLuminance) + 0.05) /
    (Math.min(foregroundLuminance, backgroundLuminance) + 0.05)
  );
}

/**
 * Return advisory contrast warnings. Invalid or incomplete color data is
 * ignored here because blocking schema validation owns those errors.
 */
export function getContrastWarnings(design, options = {}) {
  const requestedMinimum = options?.minimumRatio;
  const minimumRatio = Number.isFinite(requestedMinimum) && requestedMinimum > 0
    ? requestedMinimum
    : 4.5;
  const colors = isRecord(design) && isRecord(design.colors) ? design.colors : {};
  const warnings = [];

  for (const [foreground, background] of CONTRAST_PAIRS) {
    const foregroundColor = colors[foreground];
    const backgroundColor = colors[background];
    if (
      typeof foregroundColor !== "string" ||
      typeof backgroundColor !== "string" ||
      !HEX_COLOR.test(foregroundColor) ||
      !HEX_COLOR.test(backgroundColor)
    ) {
      continue;
    }

    const ratio = contrastRatio(foregroundColor, backgroundColor);
    if (ratio >= minimumRatio) continue;
    const roundedRatio = Math.round(ratio * 100) / 100;
    warnings.push(Object.freeze({
      code: "low-contrast",
      foreground,
      background,
      ratio: roundedRatio,
      minimumRatio,
      message:
        `${COLOR_LABELS[foreground]}과 ${COLOR_LABELS[background]}의 대비가 낮습니다` +
        `(${roundedRatio.toFixed(2)}:1). ${minimumRatio.toFixed(2)}:1 이상을 권장합니다.`,
    }));
  }

  return Object.freeze(warnings);
}

/** Validate without exceptions so form controls can keep the last valid design. */
export function validateDesignResult(design) {
  try {
    const validatedDesign = validateDesign(design);
    return Object.freeze({
      valid: true,
      design: validatedDesign,
      error: null,
      warnings: getContrastWarnings(validatedDesign),
    });
  } catch (error) {
    if (!(error instanceof DesignValidationError)) throw error;
    return Object.freeze({
      valid: false,
      design: null,
      error,
      warnings: Object.freeze([]),
    });
  }
}
