import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import test from "node:test";
import { fileURLToPath } from "node:url";

import {
  DesignValidationError,
  contrastRatio,
  getContrastWarnings,
  validateDesign,
  validateDesignResult,
} from "../src/validation.js";

const testDirectory = path.dirname(fileURLToPath(import.meta.url));
const projectDirectory = path.resolve(testDirectory, "../..");
const baseline = JSON.parse(
  fs.readFileSync(path.join(projectDirectory, "design/logiccube-ui.json"), "utf8"),
);

const copyDesign = () => structuredClone(baseline);

function expectValidationError(design, code, koreanPattern) {
  assert.throws(
    () => validateDesign(design),
    (error) => {
      assert.ok(error instanceof DesignValidationError);
      assert.equal(error.code, code);
      assert.match(error.message, koreanPattern);
      return true;
    },
  );
}

test("the current design satisfies the browser contract without mutation", () => {
  const design = copyDesign();
  const before = JSON.stringify(design);
  assert.equal(validateDesign(design), design);
  assert.equal(JSON.stringify(design), before);

  const result = validateDesignResult(design);
  assert.equal(result.valid, true);
  assert.equal(result.design, design);
  assert.equal(result.error, null);
  assert.deepEqual(result.warnings, []);
});

test("every object requires exactly the Python generator keys", () => {
  const rootExtra = copyDesign();
  rootExtra.gpio = { OK: 13 };
  expectValidationError(rootExtra, "unknown-key", /지원하지 않는 항목.*gpio/);

  const rootMissing = copyDesign();
  delete rootMissing.target;
  expectValidationError(rootMissing, "missing-key", /필수 항목.*target/);

  for (const [group, key] of [
    ["target", "driver"],
    ["colors", "success"],
    ["layout", "freePosition"],
    ["font", "family"],
  ]) {
    const design = copyDesign();
    design[group][key] = "unsupported";
    expectValidationError(design, "unknown-key", new RegExp(key));
  }

  const arrayGroup = copyDesign();
  arrayGroup.colors = [];
  expectValidationError(arrayGroup, "invalid-group", /객체 형식/);
});

test("schema and fixed target match the Python validator", () => {
  for (const value of [2, 1.5, true, "1", null]) {
    const design = copyDesign();
    design.schemaVersion = value;
    expectValidationError(design, "unsupported-schema", /정수 1/);
  }

  const nonIntegerWidth = copyDesign();
  nonIntegerWidth.target.width = 480.0 + 0.5;
  expectValidationError(nonIntegerWidth, "invalid-integer", /너비는 정수/);

  for (const [key, value] of [
    ["width", 320],
    ["height", 480],
    ["font", "system-ui"],
  ]) {
    const design = copyDesign();
    design.target[key] = value;
    expectValidationError(design, "unsupported-target", /480×320/);
  }
});

test("all colors use a literal six-digit hexadecimal value", () => {
  for (const value of ["red", "#fff", "#00FFFF;code", "#GG0000", 0, null]) {
    const design = copyDesign();
    design.colors.accent = value;
    expectValidationError(design, "invalid-color", /강조색.*#RRGGBB/);
  }

  const lowercase = copyDesign();
  lowercase.colors.accent = "#abcdef";
  assert.equal(validateDesign(lowercase), lowercase);
});

test("every bounded layout value must be an integer inside its exact range", () => {
  for (const [key, value] of [
    ["margin", 7],
    ["headerHeight", 41],
    ["footerHeight", 30.5],
    ["homeTop", true],
    ["homeListWidth", "210"],
    ["homeColumnGap", null],
    ["homeRowHeight", 43],
    ["homeRowGap", 3],
    ["listTop", 79],
    ["listRowHeight", 57],
    ["listRowGap", 9],
    ["usbTop", 85],
    ["usbRowHeight", 55],
    ["usbRowGap", 13],
  ]) {
    const design = copyDesign();
    design.layout[key] = value;
    expectValidationError(design, "invalid-layout-value", new RegExp(key));
  }
});

test("font scales preserve the fixed meta scale and supported bitmap sizes", () => {
  for (const [key, value, pattern] of [
    ["titleScale", 3, /1 또는 2/],
    ["nameScale", 1.5, /1 또는 2/],
    ["nameScale", true, /1 또는 2/],
    ["metaScale", 2, /정수 1로 고정/],
  ]) {
    const design = copyDesign();
    design.font[key] = value;
    expectValidationError(design, "unsupported-font-scale", pattern);
  }
});

test("individually valid values are rejected when home or scan rows overlap", () => {
  const homeOverlap = copyDesign();
  Object.assign(homeOverlap.layout, {
    homeTop: 52,
    homeRowHeight: 42,
    homeRowGap: 8,
  });
  expectValidationError(homeOverlap, "home-footer-overlap", /홈의 마지막 행.*겹칩니다/);

  const listOverlap = copyDesign();
  Object.assign(listOverlap.layout, {
    footerHeight: 36,
    listTop: 78,
    listRowHeight: 64,
    listRowGap: 8,
  });
  expectValidationError(listOverlap, "list-footer-overlap", /스캔 목록의 마지막 행.*겹칩니다/);
});

test("all legal USB and description-width boundaries pass their composite checks", () => {
  const boundary = copyDesign();
  Object.assign(boundary.layout, {
    margin: 16,
    homeListWidth: 214,
    homeColumnGap: 16,
    usbTop: 92,
    usbRowHeight: 54,
    usbRowGap: 12,
  });
  assert.equal(validateDesign(boundary), boundary);
});

test("UI-safe validation returns a Korean error without replacing valid state", () => {
  const invalid = copyDesign();
  invalid.layout.margin = 100;
  const result = validateDesignResult(invalid);

  assert.equal(result.valid, false);
  assert.equal(result.design, null);
  assert.ok(result.error instanceof DesignValidationError);
  assert.equal(result.error.path, "layout.margin");
  assert.match(result.error.message, /8~16 범위의 정수/);
  assert.deepEqual(result.warnings, []);
});

test("contrast warnings are advisory and use RGB565 display colors", () => {
  assert.equal(contrastRatio("#000000", "#000000"), 1);
  assert.ok(Math.abs(contrastRatio("#FFFFFF", "#000000") - 21) < 0.001);
  assert.throws(() => contrastRatio("white", "#000000"), /#RRGGBB/);

  const lowContrast = copyDesign();
  lowContrast.colors.text = lowContrast.colors.background;
  assert.equal(validateDesign(lowContrast), lowContrast, "contrast must not block schema validation");

  const warnings = getContrastWarnings(lowContrast);
  const warning = warnings.find(
    (item) => item.foreground === "text" && item.background === "background",
  );
  assert.ok(warning);
  assert.equal(warning.code, "low-contrast");
  assert.equal(warning.ratio, 1);
  assert.equal(warning.minimumRatio, 4.5);
  assert.match(warning.message, /본문색.*배경색.*대비가 낮습니다/);

  const result = validateDesignResult(lowContrast);
  assert.equal(result.valid, true);
  assert.ok(result.warnings.length > 0);
});

test("contrast warning collection never competes with blocking color validation", () => {
  assert.deepEqual(getContrastWarnings(null), []);
  assert.deepEqual(getContrastWarnings({ colors: { text: "invalid" } }), []);

  const design = copyDesign();
  design.colors.text = "invalid";
  const result = validateDesignResult(design);
  assert.equal(result.valid, false);
  assert.equal(result.error.code, "invalid-color");
});
