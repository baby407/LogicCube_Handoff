const EDITING_TAGS = new Set(["input", "textarea", "select"]);
const ENTER_ACTIVATION_TAGS = new Set(["button", "summary"]);

/** Keep form editing and native Enter activation out of the device shortcut path. */
export function keepsNativeKey(target, key) {
  const tagName = String(target?.tagName ?? "").toLowerCase();
  if (EDITING_TAGS.has(tagName) || target?.isContentEditable === true) return true;
  if (String(key).toLowerCase() !== "enter") return false;
  return ENTER_ACTIVATION_TAGS.has(tagName) ||
    (tagName === "a" && typeof target?.hasAttribute === "function" && target.hasAttribute("href"));
}
