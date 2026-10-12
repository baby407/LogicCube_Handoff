"""Generate the electrical LogicCube carrier schematic from verified net names.

This deliberately leaves board-specific footprints unresolved until their actual
dimensions are measured. Do not use the output as manufacturing data.
"""
from __future__ import annotations

import json
import uuid
from pathlib import Path


ROOT = Path(__file__).resolve().parent
NAME = "LogicCube_Main_Carrier_DRAFT"
U = lambda: str(uuid.uuid4())
ROOT_UUID = str(uuid.uuid5(uuid.NAMESPACE_URL, f"logiccube/{NAME}/root"))


def symbol_uuid(ref: str) -> str:
    return str(uuid.uuid5(uuid.NAMESPACE_URL, f"logiccube/{NAME}/{ref}"))


def q(value: str) -> str:
    return json.dumps(value, ensure_ascii=False)


def f(value: float) -> str:
    return f"{value:.3f}".rstrip("0").rstrip(".")


def symbol_def(kind: str, pins: list[str], *, two_sided=False) -> str:
    height = max(7.62, (len(pins) + 1) * 2.54)
    top = height / 2
    body = [f'(rectangle (start -5.08 {f(top)}) (end 5.08 {f(-top)}) '
            '(stroke (width 0.254) (type default)) (fill (type background)))']
    pin_expr = []
    for i, name in enumerate(pins, 1):
        if two_sided:
            x, y, angle = (-7.62, 0, 0) if i == 1 else (7.62, 0, 180)
        else:
            x, y, angle = -7.62, top - i * 2.54, 0
        pin_expr.append(
            f'(pin passive line (at {f(x)} {f(y)} {angle}) (length 2.54) '
            f'(name {q(name)} (effects (font (size 1.016 1.016)))) '
            f'(number {q(str(i))} (effects (font (size 1.016 1.016)))))'
        )
    return (f'(symbol "LogicCube:{kind}" (pin_names (offset 1.016)) '
            '(in_bom yes) (on_board yes) '
            f'(property "Reference" "X" (at 0 {f(top + 2.54)} 0) '
            '(effects (font (size 1.27 1.27)))) '
            f'(property "Value" {q(kind)} (at 0 {f(-top - 2.54)} 0) '
            '(effects (font (size 1.27 1.27)))) '
            f'(symbol "{kind}_0_1" {" ".join(body)}) '
            f'(symbol "{kind}_1_1" {" ".join(pin_expr)}))')


SPECS = {
    # Pin 1..21: left edge top to bottom; 22..42: right edge top to bottom.
    "ESP_Interface": ["GND", "3V3", "RST", "GPIO4", "GPIO5", "GPIO6",
                      "GPIO7", "GPIO15", "GPIO16", "GPIO17", "GPIO18",
                      "GPIO8", "GPIO3", "GPIO46", "GPIO9", "GPIO10",
                      "GPIO11", "GPIO12", "GPIO13", "GPIO14", "3V3",
                      "GND", "GPIO1", "GPIO2", "GPIO42", "GPIO41",
                      "GPIO40", "GPIO39", "GPIO38", "GPIO37", "GPIO36",
                      "GPIO35", "GPIO0", "GPIO45", "GPIO48", "GPIO47",
                      "UNVERIFIED37", "UNVERIFIED38", "UNVERIFIED39",
                      "UNVERIFIED40", "UNVERIFIED41",
                      "5V"],
    "LCD_ILI9488": ["VCC", "GND", "CS", "RST", "DC", "MOSI", "SCK", "LED"],
    "TP4056_MODULE": ["B+", "B-", "OUT+", "OUT-"],
    "MT3608_MODULE": ["IN+", "IN-", "OUT+", "OUT-"],
    "POGO_PORT": ["3V3", "GND", "SDA", "SCL"],
    "PAIR": ["1", "2"],
    "R": ["1", "2"],
    "C": ["1", "2"],
}

# The net names are taken from LogicCube_main/hardware_config.h and the
# tested battery/power wiring. "ESP_Interface" is a logical pin interface;
# its physical header number/order remains unresolved on purpose.
PARTS = [
    ("J1", "ESP_Interface", "ESP32-S3-N16R8", 55, 80,
     ["GND", "3V3", None, "BTN_UP", "BTN_DOWN", "BTN_LEFT",
      "BTN_RIGHT", "BTN_OK", None, None, None, "BAT_ADC", None,
      None, "TFT_SCK", "TFT_MOSI", "TFT_RST", "TFT_DC", None,
      None, "3V3", "GND", "L_SDA", "L_SCL", "R_SDA", "R_SCL",
      None, None, None, None, None, None, None, None, None, None,
      None, None, None, None, None, "SYS_5V"]),
    ("J2", "LCD_ILI9488", "ILI9488-480x320", 100, 52,
     ["SYS_5V", "GND", "GND", "TFT_RST", "TFT_DC", "TFT_MOSI", "TFT_SCK", "3V3"]),
    ("J3", "PAIR", "BATTERY-1S", 25, 125, ["BAT_B+", "BAT_B-"]),
    ("J4", "TP4056_MODULE", "TP4056-PROTECTED", 55, 125,
     ["BAT_B+", "BAT_B-", "BOOST_IN+", "GND"]),
    ("J5", "MT3608_MODULE", "MT3608-SET-5V", 85, 125,
     ["BOOST_IN+", "GND", "BOOST_5V", "GND"]),
    ("SW1", "PAIR", "POWER-SPST", 115, 125, ["BOOST_5V", "SYS_5V"]),
    ("J6", "POGO_PORT", "LEFT-SECURITY", 145, 65,
     ["3V3", "GND", "L_SDA", "L_SCL"]),
    ("J7", "POGO_PORT", "RIGHT-AUX", 145, 90,
     ["3V3", "GND", "R_SDA", "R_SCL"]),
    ("SW2", "PAIR", "UP", 35, 160, ["BTN_UP", "GND"]),
    ("SW3", "PAIR", "DOWN", 60, 160, ["BTN_DOWN", "GND"]),
    ("SW4", "PAIR", "LEFT-BACK", 85, 160, ["BTN_LEFT", "GND"]),
    ("SW5", "PAIR", "RIGHT", 110, 160, ["BTN_RIGHT", "GND"]),
    ("SW6", "PAIR", "OK", 135, 160, ["BTN_OK", "GND"]),
    ("R1", "R", "4.7k", 180, 60, ["3V3", "L_SDA"]),
    ("R2", "R", "4.7k", 200, 60, ["3V3", "L_SCL"]),
    ("R3", "R", "4.7k", 180, 80, ["3V3", "R_SDA"]),
    ("R4", "R", "4.7k", 200, 80, ["3V3", "R_SCL"]),
    ("R5", "R", "100k", 180, 110, ["BAT_B+", "BAT_ADC"]),
    ("R6", "R", "100k", 200, 110, ["BAT_ADC", "GND"]),
    ("C1", "C", "100n", 180, 130, ["BAT_ADC", "GND"]),
    ("C2", "C", "10u", 200, 130, ["SYS_5V", "GND"]),
    ("C3", "C", "100n", 180, 150, ["3V3", "GND"]),
]

REF_FOOTPRINTS = {
    "J1": "LogicCube:ESP32_S3_42P_DRAFT",
    "J2": "Connector_PinSocket_2.54mm:PinSocket_1x08_P2.54mm_Vertical",
    "J3": "Connector_PinHeader_2.54mm:PinHeader_1x02_P2.54mm_Vertical",
    "J4": "Connector_PinHeader_2.54mm:PinHeader_1x04_P2.54mm_Vertical",
    "J5": "Connector_PinHeader_2.54mm:PinHeader_1x04_P2.54mm_Vertical",
    "J6": "LogicCube:MG0425AF_4P_DRAFT",
    "J7": "LogicCube:MG0425AF_4P_DRAFT",
    "SW1": "Connector_PinHeader_2.54mm:PinHeader_1x02_P2.54mm_Vertical",
    "R": "Resistor_SMD:R_0603_1608Metric",
    "C": "Capacitor_SMD:C_0603_1608Metric",
    # These are functional mounting points, subject to exact part dimensions.
    "SW2": "Button_Switch_THT:SW_PUSH_6mm",
    "SW3": "Button_Switch_THT:SW_PUSH_6mm",
    "SW4": "Button_Switch_THT:SW_PUSH_6mm",
    "SW5": "Button_Switch_THT:SW_PUSH_6mm",
    "SW6": "Button_Switch_THT:SW_PUSH_6mm",
}


def make_instance(ref, kind, value, x, y, nets, root_uuid):
    # 1.27 mm is KiCad's normal symbol connection grid.
    x = round(x / 1.27) * 1.27
    y = round(y / 1.27) * 1.27
    inst_uuid = symbol_uuid(ref)
    height = max(7.62, (len(nets) + 1) * 2.54)
    top = height / 2
    footprint = REF_FOOTPRINTS.get(ref, REF_FOOTPRINTS.get(ref[0], ""))
    props = [
        f'(property "Reference" {q(ref)} (at {f(x)} {f(y - top - 2.54)} 0) '
        '(effects (font (size 1.27 1.27))))',
        f'(property "Value" {q(value)} (at {f(x)} {f(y + top + 2.54)} 0) '
        '(effects (font (size 1.27 1.27))))',
        f'(property "Footprint" {q(footprint)} (at {f(x)} {f(y)} 0) '
        '(effects (font (size 1.27 1.27)) (hide yes)))',
    ]
    pin_uuids = ' '.join(f'(pin {q(str(i))} (uuid {q(U())}))'
                         for i in range(1, len(nets) + 1))
    inst = (f'(symbol (lib_id "LogicCube:{kind}") (at {f(x)} {f(y)} 0) '
            '(unit 1) (in_bom yes) (on_board yes) (dnp no) '
            f'(uuid {q(inst_uuid)}) {" ".join(props)} {pin_uuids} '
            f'(instances (project {q(NAME)} (path {q("/" + root_uuid)} '
            f'(reference {q(ref)}) (unit 1)))))')
    labels = []
    no_connects = []
    for i, net in enumerate(nets, 1):
        if kind in ("R", "C"):
            lx = x - 7.62 if i == 1 else x + 7.62
            ly = y
            angle = 0 if i == 1 else 180
        else:
            lx, ly, angle = x - 7.62, y - (top - i * 2.54), 0
        if net is None:
            no_connects.append(f'(no_connect (at {f(lx)} {f(ly)}) (uuid {q(U())}))')
            continue
        labels.append(
            f'(label {q(net)} (at {f(lx)} {f(ly)} {angle}) '
            '(effects (font (size 1.016 1.016)) '
            f'(justify {"left" if angle == 0 else "right"} bottom)) '
            f'(uuid {q(U())}))'
        )
    return inst, labels + no_connects


def main():
    root_uuid = ROOT_UUID
    definitions = [symbol_def(k, v, two_sided=k in ("R", "C"))
                   for k, v in SPECS.items()]
    libs = ' '.join(definitions)
    instances = []
    labels = []
    for part in PARTS:
        instance, these_labels = make_instance(*part, root_uuid)
        instances.append(instance)
        labels += these_labels
    doc = (f'(kicad_sch (version 20250114) (generator "eeschema") '
           f'(uuid {q(root_uuid)}) (paper "A3") '
           '(title_block (title "LogicCube Main Carrier - Electrical Draft") '
           '(rev "DRAFT")) '
           f'(lib_symbols {libs}) {" ".join(instances)} {" ".join(labels)} '
           f'(sheet_instances (path "/" (page "1"))))\n')
    (ROOT / f"{NAME}.kicad_sch").write_text(doc, encoding="utf-8")
    (ROOT / "LogicCube.kicad_sym").write_text(
        '(kicad_symbol_lib (version 20231120) (generator "kicad_symbol_editor") '
        + ' '.join(d.replace('symbol "LogicCube:', 'symbol "', 1)
                   for d in definitions) + ')\n', encoding="utf-8")
    (ROOT / "sym-lib-table").write_text(
        '(sym_lib_table (lib (name "LogicCube") (type "KiCad") '
        '(uri "${KIPRJMOD}/LogicCube.kicad_sym") (options "") (descr "")))\n',
        encoding="utf-8")
    pretty = ROOT / "LogicCube.pretty"
    pretty.mkdir(exist_ok=True)
    # Product listing states 62.8 x 27.8 mm board and 42 pins. The 22.86 mm
    # row spacing is a *working assumption* to verify against the real board.
    pads = []
    for row, x in enumerate((-11.43, 11.43)):
        for i in range(21):
            number = i + 1 if row == 0 else i + 22
            pads.append(
                f'(pad "{number}" thru_hole circle (at {f(x)} {f(-25.4 + 2.54*i)}) '
                '(size 1.6 1.6) (drill 0.8) (layers "*.Cu" "*.Mask"))'
            )
    fp = ('(footprint "ESP32_S3_42P_DRAFT" (version 20241229) '
          '(generator "pcbnew") (layer "F.Cu") (descr "DRAFT: verify 42 pin '
          'header spacing on physical UICPAL ESP32-S3 board") '
          '(attr through_hole) '
          '(fp_text reference "REF**" (at 0 -33.5) (layer "F.SilkS") '
          '(effects (font (size 1 1) (thickness 0.15)))) '
          '(fp_text value "ESP32_S3_42P_DRAFT" (at 0 33.5) (layer "F.Fab") '
          '(effects (font (size 1 1) (thickness 0.15)))) '
          '(fp_rect (start -13.9 -31.4) (end 13.9 31.4) '
          '(stroke (width 0.12) (type default)) (fill none) (layer "F.Fab")) '
          '(fp_rect (start -14.2 -31.7) (end 14.2 31.7) '
          '(stroke (width 0.05) (type default)) (fill none) (layer "F.CrtYd")) '
          '(fp_text user "VERIFY ROW SPACING" (at 0 0) (layer "F.SilkS") '
          '(effects (font (size 0.8 0.8) (thickness 0.12)))) '
          + ' '.join(pads) + ')\n')
    (pretty / "ESP32_S3_42P_DRAFT.kicad_mod").write_text(fp, encoding="utf-8")
    pogo_pads = ' '.join(
        f'(pad "{i+1}" thru_hole circle (at {f(-3.81 + 2.54*i)} 0) '
        '(size 1.6 1.6) (drill 0.8) (layers "*.Cu" "*.Mask"))'
        for i in range(4)
    )
    pogo_fp = (
        '(footprint "MG0425AF_4P_DRAFT" (version 20241229) '
        '(generator "pcbnew") (layer "F.Cu") '
        '(descr "4-pin 2.54mm pitch, 24x7.5mm female pogo; verify pin-1 view") '
        '(attr through_hole) '
        '(fp_text reference "REF**" (at 0 -5.2) (layer "F.SilkS") '
        '(effects (font (size 1 1) (thickness 0.15)))) '
        '(fp_text value "MG0425AF_4P_DRAFT" (at 0 5.2) (layer "F.Fab") '
        '(effects (font (size 1 1) (thickness 0.15)))) '
        '(fp_rect (start -12 -3.75) (end 12 3.75) '
        '(stroke (width 0.12) (type default)) (fill none) (layer "F.Fab")) '
        '(fp_rect (start -12.3 -4.05) (end 12.3 4.05) '
        '(stroke (width 0.05) (type default)) (fill none) (layer "F.CrtYd")) '
        '(fp_text user "1=3V3" (at -8 0) (layer "F.SilkS") '
        '(effects (font (size 0.8 0.8) (thickness 0.12)))) '
        + pogo_pads + ')\n'
    )
    (pretty / "MG0425AF_4P_DRAFT.kicad_mod").write_text(
        pogo_fp, encoding="utf-8")
    (ROOT / "fp-lib-table").write_text(
        '(fp_lib_table (lib (name "LogicCube") (type "KiCad") '
        '(uri "${KIPRJMOD}/LogicCube.pretty") (options "") (descr "")))\n',
        encoding="utf-8")
    existing_project = ROOT.parent / "LogicCube_PCB.kicad_pro"
    (ROOT / f"{NAME}.kicad_pro").write_bytes(existing_project.read_bytes())


if __name__ == "__main__":
    main()
