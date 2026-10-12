"""Place the electrical draft onto a provisional KiCad carrier PCB.

No copper routing or Gerbers are produced because connector mechanics are
unverified. Run with KiCad's bundled Python so pcbnew is available.
"""
from __future__ import annotations

from pathlib import Path

import pcbnew as p
from generate_draft import NAME, PARTS, REF_FOOTPRINTS, ROOT, ROOT_UUID, symbol_uuid


def mm(x: float) -> int:
    return p.FromMM(x)


def point(x: float, y: float) -> p.VECTOR2I:
    return p.VECTOR2I(mm(x), mm(y))


def add_edge(board, x1, y1, x2, y2):
    edge = p.PCB_SHAPE(board)
    edge.SetShape(p.SHAPE_T_SEGMENT)
    edge.SetStart(point(x1, y1))
    edge.SetEnd(point(x2, y2))
    edge.SetLayer(p.Edge_Cuts)
    edge.SetWidth(mm(0.05))
    board.Add(edge)


def add_silk(board, label, x, y, size=1.0):
    t = p.PCB_TEXT(board)
    t.SetText(label)
    t.SetPosition(point(x, y))
    t.SetLayer(p.F_SilkS)
    t.SetTextSize(point(size, size))
    t.SetTextThickness(mm(0.15))
    board.Add(t)


def main():
    board = p.BOARD()
    nets = {}
    for _, _, _, _, _, pin_nets in PARTS:
        for name in pin_nets:
            if name and name not in nets:
                item = p.NETINFO_ITEM(board, name)
                board.Add(item)
                nets[name] = item

    positions = {
        "J1": (38, 52), "J2": (82, 28), "J3": (13, 110),
        "J4": (26, 110), "J5": (39, 110), "SW1": (53, 110),
        "J6": (92, 68), "J7": (92, 87),
        "SW2": (16, 96), "SW3": (30, 96), "SW4": (44, 96),
        "SW5": (58, 96), "SW6": (72, 96),
        "R1": (65, 49), "R2": (73, 49), "R3": (81, 49),
        "R4": (89, 49), "R5": (65, 60), "R6": (73, 60),
        "C1": (81, 60), "C2": (65, 77), "C3": (73, 77),
    }
    for ref, _, value, _, _, pin_nets in PARTS:
        lib_id = REF_FOOTPRINTS.get(ref, REF_FOOTPRINTS.get(ref[0], ""))
        library, fp_name = lib_id.split(":", 1)
        if library == "LogicCube":
            library_path = ROOT / "LogicCube.pretty"
        else:
            library_path = Path(r"C:\Program Files\KiCad\10.0\share\kicad\footprints") / f"{library}.pretty"
        footprint = p.FootprintLoad(str(library_path), fp_name)
        if footprint is None:
            raise RuntimeError(f"Footprint not found: {lib_id}")
        board.Add(footprint)
        footprint.SetReference(ref)
        footprint.SetValue(value)
        footprint.SetPosition(point(*positions[ref]))
        footprint.SetPath(p.KIID_PATH(f"/{ROOT_UUID}/{symbol_uuid(ref)}"))
        if ref[0] in ("R", "C"):
            footprint.Reference().SetLayer(p.F_Fab)
        for pad in footprint.Pads():
            n = int(pad.GetNumber())
            net_name = pin_nets[n - 1]
            if net_name:
                pad.SetNet(nets[net_name])

    outline = [(5, 5), (105, 5), (105, 120), (5, 120)]
    for a, b in zip(outline, outline[1:] + outline[:1]):
        add_edge(board, *a, *b)
    add_silk(board, "LOGICCUBE MAIN CARRIER", 56, 10, 1.4)
    add_silk(board, "DRAFT - VERIFY MECHANICS AND LCD PINS", 56, 15, 0.9)
    p.SaveBoard(str(ROOT / f"{NAME}.kicad_pcb"), board)


if __name__ == "__main__":
    main()
