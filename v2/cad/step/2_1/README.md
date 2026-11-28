# Dimer 2.1 STEP files

Made by `v2/cad/dimer_2_1.py`. The bought parts are the detailed models from `dimer_parts_2_0.py` (each on its own in `../2_0/parts/`).
Axes: X forward, Y left, Z up, table at Z = 0, millimetres. Web viewer: `v2/docs/web/dimer_2_1.html` (has an exploded view).

| File | What is in it |
|---|---|
| `dimer_2_1_full_assembly.step` | All 12 printed pieces, every bought part, plugs, leads, screws and nuts, in folders |
| `dimer_2_1_parts_only.step` | Bought parts, plugs and screws without the printed pieces |
| `dimer_2_1_shell_only.step` | The 12 printed pieces |
| `shell/*.step` | Each printed piece on its own, in assembly position |

## What 2.0 got wrong and what 2.1 changes

| 2.0 problem | 2.1 fix |
|---|---|
| Motors (38.6 mm with shaft) could not go into a 34 mm closed tub with the shaft through the wall | Body split at the board line (z 27). Base has gearbox pockets and shaft slots open at the top; a motor cap screws over each gearbox (2 x M2 x 8) |
| Board, battery and servo had no way in | Bay shell drops over the board and clamps its front edge (4 x M2 x 8 through the step, 1 at the rear tab); lid (3 x M2 x 8) closes the servo notch |
| No wire paths | 12 x 6.5 mm slot in the front wall for the sensor wires, riser 3 mm further forward (4.5 mm gap in front of the board) with a head-cable slot, battery leads up through the board's corner notch |
| No room checked for plugs | Dupont plugs on every used header and the PH plug in J2 are modelled and clash-checked; sensors 3.5 mm further forward so their plugs clear the head at any tilt, under a hood |
| Head could not be filled; display rails blocked it | Head body open at the front plus a face plate (4 x M2); display held by two screwed clips; XIAO on a shelf and in a camera sleeve |
| Right arm fixed to the head, so the head could not go between the bay walls | Separate right arm, 2 x M2 x 12, fitted after the head is on the servo |
| Switch slot closed at the bottom | Open at the bottom so the shell drops over the lever |
| Light holes in the lid, 25 mm above the LEDs | Light window in the rear wall next to the LEDs |
| Shovel screwed into a bare 2 mm wall; lid had nothing to screw into | Bosses in the front wall and under the lid |
| Sensor M3 screws into a thin shelf | M3 nuts under the shelf |
| Amplifier terminal block hit the display plug | Block left off (it ships loose); speaker leads soldered to the pads |

## Assembly order

1. Drop the two M3 nuts into the idler traps (open at the top).
2. Battery into the floor (strap through the floor slots), lead along the floor to the rear-right corner.
3. Motors into their pockets from above; motor caps (2 x M2 x 8 each).
4. Power board onto the ledges and left cap; battery lead up through the notch into J2; M2 x 6 into the pillar; motor leads to J6 and J7.
5. Bay shell over the board; 4 x M2 x 8 through the step, 1 x M2 x 8 at the rear tab.
6. Servo into its notch, ears to the wall (2 x M2 x 6), lead to J5; lid (3 x M2 x 8).
7. Head: amplifier on its posts (2 x M2 x 5), speaker in its cup, XIAO on its shelf; display into the face with the two clips (2 x M2 x 5); face onto the body (2 x M2 x 6 top, 2 x M2 x 5 bottom).
8. Head cable through the riser slot to J8 and J9; horn onto the left arm (2 x M2 x 5); head onto the servo; right arm (2 x M2 x 12); pivot M3 x 10.
9. Shovel (2 x M2 x 8); sensors (M3 x 8 with a nut under the shelf); plugs on, wires through the hood and the front-wall slot to J3 and J4; hood (2 x M2 x 6).
10. Sprockets onto the shafts (drop of superglue), idlers on their M3 x 20 screws, tracks on.

## Checks (run by the script)

- No overlaps between any two items with the head level, tilted 6° and 25° (`DIMER_TILT=6`, `DIMER_TILT=25`), apart from intended fits (shaft in sprocket, screws in holes, plugs on their headers).
- Each of the 18 assembly moves (motor down into the base, bay shell down over the board, face onto the head, and so on) slides free of everything already in place.

Print notes: the motor caps, display clips and sensor hood are small; print them in PETG or PLA at 0.12 mm layers. Measure your motors' gearbox (12 x 10 mm) before printing the base.
