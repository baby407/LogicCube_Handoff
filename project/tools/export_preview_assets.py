"""Export firmware-owned bitmap assets for the dependency-free browser preview.

Usage: python tools/export_preview_assets.py [--check]
"""
import argparse
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FONT_SOURCE = ROOT / "LogicCube_main" / "font5x7.h"
FONT_OUTPUT = ROOT / "preview-editor" / "generated" / "font.json"


def export_font(source: str) -> dict:
    columns = re.findall(r"0x([0-9A-Fa-f]{2})", source)
    expected_columns = (127 - 32 + 1) * 5
    if len(columns) != expected_columns:
        raise ValueError(
            f"Expected {expected_columns} bitmap columns in font5x7.h, found {len(columns)}"
        )
    return {
        "source": "LogicCube_main/font5x7.h",
        "firstCodePoint": 32,
        "lastCodePoint": 127,
        "glyphWidth": 5,
        "glyphHeight": 8,
        "columnsHex": "".join(columns).upper(),
    }


def serialized_font() -> str:
    data = export_font(FONT_SOURCE.read_text(encoding="utf-8"))
    return json.dumps(data, ensure_ascii=False, indent=2) + "\n"


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    expected = serialized_font()
    if args.check:
        if not FONT_OUTPUT.exists() or FONT_OUTPUT.read_text(encoding="utf-8") != expected:
            raise SystemExit("Preview font asset is out of date; run without --check")
        print("PASS: preview font asset matches font5x7.h")
        return
    FONT_OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    temporary = FONT_OUTPUT.with_suffix(FONT_OUTPUT.suffix + ".tmp")
    temporary.write_text(expected, encoding="utf-8")
    temporary.replace(FONT_OUTPUT)
    print("Generated", FONT_OUTPUT)


if __name__ == "__main__":
    main()
