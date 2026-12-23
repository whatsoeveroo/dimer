# Theodor

A small robot that lives on your desk. It drives on two tracks, sees with a camera, finds faces and balls, stops at the table edge, and shows how it feels with two blue eyes. Everything you need to build one is here.

| | |
|---|---|
| ![Theodor chasing a ball](docs/images/theodor_photo.jpg) | ![Theodor with the new housing](docs/images/front.jpg) |
| The first robot (housing v2, wires outside) | Housing v3, in this repository (wires inside) |

## What it does

- Chases a ball, follows movement, finds your face and turns to follow you
- Stops at the edge of the table
- Reacts to claps, squeaks when you pick it up, gets tired and falls asleep
- Has a phone page with live camera, joystick and settings. No app and no internet needed

About 160 x 100 x 105 mm. One XIAO ESP32S3 Sense, one custom power board, 28 printed parts, roughly $75 to $90 in parts.

## Build your own

1. **Buy** the parts: [docs/BOM.md](docs/BOM.md)
2. **Order** the power board: [hardware/pcb/ORDER_AT_JLCPCB.md](hardware/pcb/ORDER_AT_JLCPCB.md)
3. **Print** the housing: [hardware/housing](hardware/housing/README.md)
4. **Put it together**: [docs/BUILD.md](docs/BUILD.md), with every wire in [docs/WIRING.md](docs/WIRING.md)
5. **Upload** the program: [firmware](firmware/README.md)

![Exploded view](docs/images/exploded.jpg)

## What is in here

| Folder | What it holds |
|---|---|
| [`hardware/housing`](hardware/housing/README.md) | Print plates (3MF), every part as STL and STEP, the full assembly, and the script that made the v3 changes |
| [`hardware/pcb`](hardware/pcb/README.md) | Power board: KiCad file, Gerbers, parts list, placement file, ordering guide |
| `hardware/theodor_bought_parts_and_wires.step` | 3D models of the motors, boards, battery, screws and all 26 wires, in place. Open it together with the housing assembly: they line up |
| [`firmware`](firmware/README.md) | Nine short test sketches and the full robot program (Arduino) |
| [`docs`](docs) | Parts list, build guide, wiring table |
| [`archive/v1`](archive/v1/README.md) | The first concept, never built |

## Status

- The electronics, the power board and the program run in a finished robot.
- **Housing v3 is new.** It fixes the wires that stuck out of v2. It is checked in CAD (no collisions with any part or wire from 0 to 27 degrees of head tilt) but **has not been printed yet**. If something does not fit, please open an issue.
- The head servo is switched off in the program (`TILT_ENABLED 0`), because it buzzed at every angle in the first robot. The head stays at its resting angle.

Many file names still say `dimer`. That was Theodor's working name.

## Licence

You may use, change, share and sell all of it, as long as you give credit.

- Programs and scripts: [MIT](LICENSE)
- 3D models, circuit board, drawings, pictures and text: [CC BY 4.0](LICENSE-HARDWARE.txt)
- Parts made by others: [THIRD_PARTY.md](THIRD_PARTY.md)

Credit line: "Theodor, github.com/whatsoeveroo/dimer"

## Safety

Theodor has a lithium battery. Check the battery plug's + and − before you connect it, never leave it charging alone, and do not use a dented or swollen battery.
