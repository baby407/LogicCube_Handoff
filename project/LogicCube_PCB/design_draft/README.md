# LogicCube main carrier PCB — electrical draft

This is the working KiCad 10 project for the first LogicCube main carrier. Open
`LogicCube_Main_Carrier_DRAFT.kicad_pro` in KiCad. The existing empty
`LogicCube_PCB.kicad_*` files in the parent folder were left untouched because
they were open in KiCad when this work started.

## Current implementation

- ESP32-S3 N16R8 42-pin development-board socket, LCD interface, five buttons,
  two independent pogo connectors, TP4056 and MT3608 module interfaces,
  battery connector and external rocker-switch interface.
- Battery B+ to GPIO8: 100k / 100k divider and 100nF filter.
- Each I2C bus has its own pair of 4.7k pull-ups to 3.3 V.
- Left pogo: 1=3.3 V, 2=GND, 3=GPIO1 SDA, 4=GPIO2 SCL.
- Right pogo: 1=3.3 V, 2=GND, 3=GPIO42 SDA, 4=GPIO41 SCL.
- LCD interface: 5 V VCC, GND CS, 3.3 V LED, GPIO9 SCK,
  GPIO10 MOSI, GPIO11 RESET and GPIO12 DC.
- TP4056 OUT+ to MT3608 IN+, MT3608 OUT+ through the external switch to
  system 5 V. MT3608 OUT- and TP4056 OUT- join system GND.

The schematic uses an 8-way **functional LCD harness**, not a direct 14-pin
LCD socket. Verify the actual LCD pad order before deciding the PCB connector.
The TP4056 and MT3608 connect by short cables to the header footprints in this
draft; their board dimensions alone do not determine their pad spacing.

## Evidence and assumptions

| Item | Evidence | Remaining check |
| --- | --- | --- |
| ESP32-S3 board | User product image: 42 pins, 62.8 × 27.8 mm body | Measure socket row spacing on the actual board. The 22.86 mm draft footprint value is unverified. Check pin 1 orientation. |
| LCD | User product image: ILI9488 3.5 in, 56 × 89 mm, 14-pin board | Obtain the 14-pin labels and header pitch; locate mounting holes. |
| TP4056 | User listing: about 25 × 16.5 mm, USB-C protected board | Measure B+/B-/OUT+/OUT- pad locations if it is to mount directly. |
| MT3608 | User listing: 30 × 17 × 14 mm | Measure IN+/IN-/OUT+/OUT- pad locations if it is to mount directly. |
| Power switch | User drawing: panel rocker, 15 × 10 mm face, two tabs 5.0 mm apart | Confirm switch contact rating at DC 5 V. The draft uses a cable header for panel mounting. |
| Pogo | User drawing: 4 pins at 2.54 mm, 24 × 7.5 mm body, 0.8 mm leads | Confirm male/female on main side and contact pin-1 orientation; physical board trial fit. |

## Validation

- KiCad schematic ERC: **0 errors, 0 warnings** (`erc-report.txt`).
- PCB DRC: **0 footprint/clearance violations**, **64 unrouted connections**
  (`drc-report.txt`). The board placement and 100 × 115 mm outline are
  provisional. Copper routing has not begun.
- No Gerbers or drill files have been exported. **Do not order this draft.**

The design also needs a deliberate USB-versus-battery power-path decision
before routing. With the developer board's 5 V pin tied to system 5 V, USB
power and MT3608 output could meet on the same rail. Confirm whether simultaneous
USB and battery operation is required, then design the isolation accordingly.

`generate_draft.py` regenerates the schematic and project libraries.
`generate_board.py` regenerates the provisional PCB. Do not run them while the
draft files are open and edited in KiCad; regeneration overwrites edits.
