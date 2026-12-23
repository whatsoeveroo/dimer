# Theodor housing v3

![Changed parts in orange](../../docs/images/changed.jpg)

## Print it

| File | What it is |
|---|---|
| `plates/plate_A_supports_on.3mf` | 15 parts |
| `plates/plate_B_supports_on.3mf` | 13 parts |
| `plates/plate_upgrade_only.3mf` | **Already have a v2 robot?** Print only this: the new cover and the six changed parts |
| `parts/` | Every part as STL and STEP, turned the way it should print |
| `theodor_housing_v3.step` | All parts in place, to edit in CAD. New and changed parts are orange |

The plates are made for a 256 x 256 mm bed (Bambu Lab P2S, P1, X1), with the left corners kept free.

**Settings:** PLA or PETG, 0.20 mm layers, 3 to 4 walls, 15 to 30 % infill, brim on auto, **supports on, tree (auto), and "on build plate only" off**. The curved parts start in mid-air and fail without supports. In the preview, check that the shells have support under them before you print.

Clean the small screw holes with a 1.7 mm drill, or let the screw cut its own way.

## What changed from v2, and why

The plugs on the back of the XIAO are 14 mm long. In v2 the closed back plate left about 2 mm behind them, and the lid about 3 mm below. The wires had nowhere to bend, so they came out through the gaps. The amplifier plugs did not fit in the head either.

| Part | Change |
|---|---|
| **28 wire cover** | New. A round cover behind the head with room for the wires. Three screws |
| **10 back plate** | A window for the plugs and wires |
| **11 lid** | A window for the wires, screw blocks for the cover, and a mount for the amplifier |
| **16 head ring** | The loop at the back is replaced by a curved shield that slides inside the cover when the head tilts |
| **08 head body, 07 face, 12 bay shell** | A flat tunnel for the six edge-sensor wires, which used to run round the outside |

Checked in CAD: 26 wires of 1.4 mm with their plugs, and the head at 0, 5, 10, 15, 20, 25 and 27 degrees. No part touches another while the head moves, and the smallest gap between ring and cover is 0.36 mm at 27 degrees. Three of the drawn wires brush an inner edge of a printed part; real, soft wires bend round it. **Not printed yet.**

Part 25 is a 2 mm leftover block that touched a sensor plug. It is in the assembly but not on the plates. You do not need it.

## Upgrading a v2 robot

1. Print `plate_upgrade_only.3mf` and swap the seven parts.
2. Stand the XIAO upright on its shelf with its **pins facing back**, so the plugs go through the new window in the back plate. If it lay flat with the plugs coming out of the roof, turn it now.
3. Move the amplifier onto the lid.
4. Replace the long wires with 10 cm ones and follow step 6 of the [build guide](../../docs/BUILD.md).

## Change it yourself

`source/make_housing_v3.py` builds the changed parts from the v2 parts in `source/v2_parts/` (which also has the old ring with the loop). `source/pack_plates.py` lays out the plates.

```
pip install cadquery trimesh manifold3d pymeshfix shapely matplotlib networkx lxml
cd hardware/housing/source
python make_housing_v3.py v2_parts out
python pack_plates.py ../parts ../plates plate_upgrade_only
```
