import assert from "node:assert/strict";
import test from "node:test";

import { keepsNativeKey } from "../src/input-policy.js";

const target = (tagName, extra = {}) => ({ tagName, isContentEditable: false, ...extra });

test("form fields keep every key in their native control", () => {
  for (const tagName of ["INPUT", "TEXTAREA", "SELECT"]) {
    assert.equal(keepsNativeKey(target(tagName), "ArrowDown"), true);
    assert.equal(keepsNativeKey(target(tagName), "Enter"), true);
  }
  assert.equal(keepsNativeKey(target("DIV", { isContentEditable: true }), "e"), true);
});

test("Enter activates focused web controls instead of becoming device OK", () => {
  assert.equal(keepsNativeKey(target("BUTTON"), "Enter"), true);
  assert.equal(keepsNativeKey(target("SUMMARY"), "Enter"), true);
  assert.equal(keepsNativeKey(target("A", { hasAttribute: (name) => name === "href" }), "Enter"), true);
  assert.equal(keepsNativeKey(target("DIV"), "Enter"), false);
});

test("device shortcuts still work while a button holds focus", () => {
  for (const key of ["ArrowUp", "ArrowDown", "ArrowLeft", "ArrowRight", "w", "s", "a", "d", "e"]) {
    assert.equal(keepsNativeKey(target("BUTTON"), key), false, key);
  }
});
