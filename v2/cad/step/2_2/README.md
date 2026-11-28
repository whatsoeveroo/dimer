# Dimer 2.2 STEP files

Made by `v2/cad/dimer_2_2.py`. The bought parts are the detailed models from `dimer_parts_2_0.py`.
Axes: X forward, Y left, Z up, table at Z = 0, millimetres. Web viewer: `v2/docs/web/dimer_2_2.html` (has an exploded view).

2.1 made every part fit and go in. 2.2 makes every printed piece strong enough to print and use: no wall under
1.6 mm anywhere (one intentional 1.5 mm locating wall, below), 2 mm or more round every screw, nut traps where
screws carry load, and no part held only by a thin clip.

| File | What is in it |
|---|---|
| `dimer_2_2_full_assembly.step` | All 13 printed pieces, every bought part, plugs, leads, screws and nuts, in folders |
| `dimer_2_2_parts_only.step` | Bought parts, plugs and screws without the printed pieces |
| `dimer_2_2_shell_only.step` | The 13 printed pieces |
| `shell/*.step` | Each printed piece on its own, in assembly position |

## How it was reviewed

1. Every 2.1 piece was voxelised at 0.15 mm and opened with a 1.6 mm ball (`v2/cad/lib/printcheck.py`): any material
   the ball cannot reach is thinner than 1.6 mm. 2.1 had thin regions in 11 of its 12 pieces (0.67 to 1.56 mm).
2. The list of problems, plus the plan, went to ChatGPT (GPT-6.2, High) for a blunt DFM review. Its main points and what
   2.2 does about them are in the table below.
3. 2.2 was checked the same way: 0 overlaps with the head level, at 6° and at 25°; all 24 assembly moves slide free;
   no wall under 1.6 mm in any piece apart from the one intentional exception below.

## What changed from 2.1

| 2.1 problem (measured) | 2.2 fix |
|---|---|
| Motor caps 2.4 mm tall, 0.9 mm under the screw heads | Gone. One 3.2 mm bar across the body over each motor, ends in notches in both wall tops, one M2 x 8 through an ear into a floor post, and the bay shell / step plate sits on the ends. A finger fills the shaft slot over the shaft |
| Gearbox pocket left a 1 mm skin in the 2 mm wall | Gearbox sits flat on the inside of the full 2 mm wall. Shaft-in-sprocket engagement drops from 6.2 to 5.2 mm (test this) |
| Floor 1.5 mm | 2.0 mm |
| Board ledges 1.2 mm ribs | Chamfered ledges, 2 mm |
| Bay shell held by one screw through a 1.08 mm tab | 2 x M2 into 6 x 6 front corner blocks with gussets, 1 x M2 through a 3 mm rear tab with a gusset, plus 2.5 mm locating keys that drop inside the base walls |
| Board lips 1.55 mm, 5 mm cantilever | 2.4 mm with a gusset |
| Lid bosses 1.2 mm walls, key strip 0.6 mm | 6 x 6 mm corner bosses with wedges under them; lid keys 1.8 mm; vents 2 mm slots with 2 mm webs |
| Display clips 1.6 mm with 0.15 mm beside the hole | Two 2.4 mm brackets, one M2 x 6 each into a boss on the face, with a lip over the boss so they cannot turn |
| Face tab with 2 mm-deep bottom screws | A 2.1 mm tongue under the display slides into a bridge on the head floor; no bottom screws |
| Face front fillet down to 0.9 mm; face 2 mm | 2.4 mm face, 1 mm front round |
| Roof bosses 0.9 mm walls | Bosses joined to the roof and side wall, 6.5 mm of thread |
| Speaker ring 0.95 mm, amp posts 4 mm | Ring 1.75 mm, posts 5.5 mm |
| XIAO shelf on one 3 x 3 post | 2.8 mm shelf joined to the side wall with a rib and a gusset |
| Left arm part of the head (3 mm), right arm with holes 1.2 mm from the edge | Both arms separate, printed flat, 3.5 mm, M2 holes 2.2 mm from every edge, gusset between plate and block. The left arm takes the stock servo horn in a 1 mm pocket (2 x M2 x 5 through the horn) |
| Shovel blade tip 0.67 mm, shelf 2.5 mm, loose nuts | Tip 2.8 mm flat, shelf 3 mm with two ribs under it, M3 nuts in hex traps (2 mm walls) open from below |
| Hood walls 1.2 mm, counterbores cut into the walls | 1.8 mm walls, a separate 3 mm foot 12.4 mm wide, screw heads clear of the walls |
| Battery loose on the floor | 1.5 mm rails on all four sides (0.4 mm clearance) plus the strap slots |

ChatGPT points also adopted: M2 self-tapping pilot 1.7 mm in a 5.2 mm or larger boss, M2 clearance 2.4, M3 clearance 3.4,
M3 nut pocket 5.7 across flats, sliding fits 0.2 to 0.3 mm per side, pan-head screws only (no countersinks in thin plates).

## Intentional exceptions

- Camera sleeve bottom wall in the face: 1.5 mm. The display board is 0.25 mm below it. It carries no load; it only
  locates the camera holder.
- The 0.8 mm recess for the gearbox bushing leaves 1.2 mm of wall round the top of the shaft slot, over a 4.8 mm wide
  strip. The motor bar's finger fills the recess above the bushing.

## Assembly order

1. Base: M3 nuts into the idler traps.
2. Battery between its rails, strap through the floor slots, lead to the rear-right corner.
3. Motors drop into their cradles; motor bars on (1 x M2 x 8 each). A strip of 0.5 mm foam tape under each bar takes up tolerance.
4. Power board onto the ledges and the left bar; battery plug into J2; M2 x 6 into the pillar; motor leads to J6, J7.
5. Bay shell over the board, keys inside the base walls; 2 x M2 x 8 front, 1 x M2 x 8 rear tab.
6. Servo into its notch, ears to the wall pads (2 x M2 x 8), lead to J5. Lid (3 x M2 x 8).
7. Head: amplifier on its posts (2 x M2 x 5), speaker in its cup, XIAO on its shelf. Display into the face, tongue under it,
   brackets on (2 x M2 x 6). Slide the tongue into the floor bridge; 2 x M2 x 8 at the top.
8. Head cable through the riser slot to J8, J9, with a loop near the pivot. Horn onto the left arm (2 x M2 x 5), both arms
   onto the head (2 x M2 x 8 each), head onto the servo spline, pivot M3 x 10 into the right boss.
9. Shovel (2 x M2 x 8). Sensors on the shelf (M3 x 8 into the trapped nuts), plugs on, wires through the hood and the
   front-wall slot to J3, J4. Hood (2 x M2 x 6).
10. Sprockets onto the shafts, idlers on their M3 x 20 (a shoulder bolt or a brass sleeve is better than bare thread, plus threadlocker), tracks on.

## Print notes

| Piece | Orientation | Notes |
|---|---|---|
| Base | Floor on the bed | Supports only under the idler bosses |
| Motor bars | Flat, ear up | |
| Bay shell | Upright (step plate and wall bottoms on the bed) | Small supports under the two board lips only |
| Lid | Top on the bed | |
| Head body | Back on the bed | The 1.5 mm grille holes print sideways; they bridge fine at that size |
| Face | Front on the bed | |
| Arms, brackets | Flat | 100% infill |
| Shovel | Shelf on the bed, blade up | |
| Hood | Top on the bed | |

PETG or PLA, 0.2 mm layers, 4 perimeters, 30% infill (100% for arms, bars and brackets). If self-tapping screws strip,
M2 heat-set inserts (3.2 mm hole) fit every boss.

Test before the full print: one motor bar plus a 30 mm slice of the base round one motor (checks the gearbox fit and the
5.2 mm shaft engagement), and the shovel with one sensor (sensor height; shim with washers if the reading is weak).
