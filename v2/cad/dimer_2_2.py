"""Dimer 2.2: the 2.1 split made printable and stable (CadQuery). Docstring below still lists the 2.1 split; see step/2_2/README.md for 2.2.

    python v2/cad/dimer_2_2.py            STEP files into v2/cad/step/2_2/, clash check, insertion check
    DIMER_TILT=25 python ...              same checks with the head tilted up (files go to a temp folder)
Axes: X forward, Y left, Z up, table at Z = 0, mm.

2.0 was one closed tub with the motors inside: the motors could not go in (38.6 mm long with the shaft,
34 mm between the walls, the shaft has to go through the wall). 2.1 splits the body where the parts need it:

  base         floor and walls up to the board line (z = 27). Motors drop in from above: the shaft slots
               and gearbox pockets in the walls are open at the top. Idler bosses, nut traps, saddles.
  motor caps   two small clamps screwed onto the base, one over each gearbox; they close the shaft slots.
  bay shell    walls of the electronics bay from the board line up, the riser and the step plate.
               It sits on the base and clamps the power board's front edge; 5 screws into the base.
  bay lid      top cover, 3 screws. Holds the servo down in its notch.
  head body    sides, roof, floor and back of the head, the left arm, speaker cup, amplifier posts, XIAO shelf.
  head face    front plate with the display and camera windows and the camera sleeve; 4 screws.
  display clips two clips that press the display against the face.
  right arm    screwed to the head body after the head is on the servo, then pivots on an M3 screw.
  shovel       blade and sensor shelf, 2 screws into bosses in the front wall.
  sensor hood  covers both sensors' plugs and turns their wires back toward the body.

Wiring is modelled where it needs room: Dupont plugs on every header that is used, the battery plug in its
socket and its leads through the board's corner notch, and the edge-sensor wires' slot in the front wall.
"""
import json, os, sys, tempfile
import cadquery as cq

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "lib"))
sys.path.insert(0, HERE)
from cadtree import Node, Leaf, write_step, flatten
import dimer_parts_2_0 as P

TILT = float(os.environ.get("DIMER_TILT", "0"))
OUT = tempfile.mkdtemp() if TILT else os.path.join(HERE, "step", "2_2")
os.makedirs(os.path.join(OUT, "shell"), exist_ok=True)

# ---------------- parameters ----------------
# Print rules used throughout (0.4 mm nozzle, PLA/PETG): walls 1.8 mm or more, 2.0 mm or more around every screw,
# M2 self-tapping pilot 1.7 mm in a boss of 5.2 mm or more, M2 clearance 2.4 mm, M3 clearance 3.4 mm,
# M3 nut pocket 5.7 mm across flats, 0.25 mm per side on sliding fits, pan-head screws (no countersinks).
TUB_L, TUB_W_IN, WALL = 78.0, 34.0, 2.0
TUB_W = TUB_W_IN + 2 * WALL                    # 38
XI = TUB_L / 2 - WALL                          # 37
YI = TUB_W_IN / 2                              # 17
FLOOR_Z, FLOOR_T = 3.0, 2.0
FLOOR_TOP = FLOOR_Z + FLOOR_T                  # 5
AXLE_Z, WHEELBASE = 19.5, 48.0                 # Pololu 22T
TRACK_W, TRACK_GAP = 14.6, 1.0
TRACK_IN = TUB_W / 2 + TRACK_GAP
TRACK_Y = TRACK_IN + TRACK_W / 2               # 27.3
TRACK_TOP = 2 * AXLE_Z                         # 39
GEARBOX_Y = YI                                 # gearbox front face flat on the wall's inside face: the wall stays a full 2 mm
MOTORS = ((-WHEELBASE / 2, 1), (WHEELBASE / 2, -1))
BAR_Z0 = AXLE_Z + 5.0 + 0.3                    # motor bar underside: 0.3 mm over the gearbox for a strip of foam tape
BAR_T = 3.2
SPLIT_Z = BAR_Z0 + BAR_T                       # 28: base / bay shell parting line = power board underside = motor bar top
DECK_Z = SPLIT_Z
STEP_TOP = SPLIT_Z
STEP_T = 2.4
XS = 8.0                                       # riser: 4.5 mm gap in front of the board for wires going up
BAY_TOP = 53.0
LID_T = 3.0
BOARD_X0, BOARD_Y0 = -36.0, 16.5
PX, PZ = -6.5, TRACK_TOP + 7.5                 # head tilt axis
HEAD_W, HEAD_L = 38.0, 38.0
HEAD_Z = STEP_TOP + STEP_T + 2.0               # 32.4
HEAD_X0 = XS + WALL + 5.5                      # 15.5
HEAD_X1 = HEAD_X0 + HEAD_L                     # 53.5
FACE_T = 2.4
TONGUE_T = 2.1
LCD_Z = HEAD_Z + 2.0 + TONGUE_T + 0.1 + 12.0   # display bottom edge sits on the face's tongue
CAM_Z = LCD_Z + 18.0
HEAD_H = CAM_Z + 9.5 + 2.0 - HEAD_Z
HEAD_TOP = HEAD_Z + HEAD_H
SPK_X, SPK_Z = HEAD_X0 + 13.0, HEAD_Z + 14.5
AMP_X, AMP_Y, AMP_Z = HEAD_X0 + 11.2, -HEAD_W / 2 + 12.5, HEAD_Z + 3.4   # amplifier turned 180 deg: header toward the middle
EDGE_X, EDGE_Y, EDGE_Z = HEAD_X1 + 8.5, TRACK_Y, 10.0
SHELF_Z0 = 7.0                                 # shovel shelf 3 mm thick, sensors on top at EDGE_Z
BLADE_X, BLADE_H = EDGE_X + 7.8, 15.0
BLADE_W = 2 * (TRACK_Y + TRACK_W / 2) + 1.0
HORN_TOP_Y = TUB_W_IN / 2 - 2.5 + 14.6 + 0.1   # outer face of the servo horn
ARM_T = 3.5
ARM_L_Y = HORN_TOP_Y - 1.0                     # left arm: the horn sits in a 1 mm pocket in its inside face
ARM_R_Y = -TUB_W / 2 - 6.3 - 0.3 - ARM_T       # right arm, outside the pivot boss with 0.3 mm float
PIVOT_D = 6.4                                  # shoulder on the pivot boss; the right arm's hole is 6.8
PIVOT_L = 0.3 + ARM_T + 0.2                    # through the arm plus 0.2 mm end play
PIVOT_Y0 = -TUB_W / 2 - 6.3 - PIVOT_L          # outer end of the shoulder (the washer sits here)
IDLER_HUB = TRACK_IN + 4.45
PLUG_L = 14.0                                  # Dupont housing length
PCB_BACK = HEAD_X1 - FACE_T - 4.6              # back of the display module's board

BOARD = json.load(open(os.path.join(HERE, "..", "pcb", "dimer_v2_power_parts.json")))
PB = {p["ref"]: p for p in BOARD["parts"]}
def board_to_robot(X, Y): return X + BOARD_X0, BOARD_Y0 - Y
def _centre(ref): p = PB[ref]; return (p["x0"] + p["x1"]) / 2, (p["y0"] + p["y1"]) / 2
USB_C_XY, SWITCH_XY, LEDS_XY = _centre("J1"), PB["SW1"]["lever"], [_centre("D1"), _centre("D2")]
HOLE_X, HOLE_Y = board_to_robot(*BOARD["holes"][0])

box, xbox, zcyl = P.B, P.XB, P.CZ
def ycyl(d, length, x, z, y0): return P.CY(d, length, x=x, z=z, y0=y0)
def xcyl(d, length, y, z, x0): return P.CX(d, length, y=y, z=z, x0=x0)
soft = P.fil
M2_PILOT, M2_CLEAR, M3_CLEAR, M2_HEAD = 1.7, 2.4, 3.4, 4.4
def pilot(x, y, ztop, depth=8): return zcyl(M2_PILOT, depth + 1, x, y, ztop - depth)          # M2 self-tapping pilot, from the top
def clear_z(x, y, z0, z1, cb=None):
    """M2 clearance hole from z0 to z1, with an optional flat-bottom head pocket from the top surface down to cb"""
    s = zcyl(M2_CLEAR, z1 - z0 + 2, x, y, z0 - 1)
    if cb is not None: s = s.union(zcyl(M2_HEAD, z1 - cb + 1, x, y, cb))
    return s
def hexagon_z(af, depth, x, y, z0):            # nut pocket, axis Z, corners on X
    return cq.Workplane("XY").polygon(6, af / 0.8660254).extrude(depth).translate((x, y, z0))
def hexagon_y(af, y0, y1, x, z):               # nut pocket, axis Y, corners on X
    return cq.Workplane("XZ").polygon(6, af / 0.8660254).extrude(-(y1 - y0)).translate((x, y0, z))
def wedge_xz(pts, y0, y1):                     # prism from an XZ outline, between y0 and y1
    return cq.Workplane("XZ").polyline(pts).close().extrude(-(y1 - y0)).translate((0, y0, 0))
def wedge_yz(pts, x0, x1):                     # prism from a YZ outline, between x0 and x1
    return cq.Workplane("YZ").polyline(pts).close().extrude(x1 - x0).translate((x0, 0, 0))

FRONT_SCREWS = [(34.0, 13.6), (34.0, -13.6)]   # bay shell to base, through the step
REAR_TAB = (-42.0, -12.0)                      # bay shell to base, outside the rear wall
LID_SCREWS = [(-34.0, 14.0), (-34.0, -14.0), (5.0, -14.0)]
BAR_SCREW_DX = 8.9                             # motor bar ear screw, outboard of the motor
FACE_TOP_SCREWS = [(13.9, HEAD_TOP - 5.6), (-13.9, HEAD_TOP - 5.6)]
DISPLAY_SCREWS = [(13.9, LCD_Z + 15.4), (-13.9, LCD_Z + 15.4)]
ARM_SCREWS = [(HEAD_X0 + 4.75, PZ + 14.0), (HEAD_X0 + 4.75, PZ + 21.0)]
ARM_Z1 = PZ + 25.0
HOOD_SCREWS = [(EDGE_X - 10.1, 3.4), (EDGE_X - 10.1, -3.4)]
SERVO_EARS = [PX - 5.9 - 13.75, PX - 5.9 + 13.75]
STEP_KEYS = [(10.5, 16.0)]                     # x ranges of the bay shell's locating keys under the step


# ======================= base =======================
def board_ledge(x0, x1, sy):
    """1.6 mm ledge with a 45 degree underside, so it prints without support"""
    w = sy * YI
    pts = [(w, SPLIT_Z), (w - sy * 1.6, SPLIT_Z), (w - sy * 1.6, SPLIT_Z - 2.0), (w, SPLIT_Z - 3.6)]
    return wedge_yz(pts, x0, x1)


def base():
    outer = soft(box(TUB_L, TUB_W, SPLIT_Z - FLOOR_Z, z0=FLOOR_Z), "|Z", 4.0)
    outer = P.cham(outer, "<Z", 1.0)                       # chamfer, not a round, on the bed edge
    b = outer.cut(soft(box(TUB_L - 2 * WALL, TUB_W_IN, 40, z0=FLOOR_TOP), "|Z", 2.0))
    for mx, sy in MOTORS:
        sx = 1 if mx > 0 else -1
        # notches in both wall tops for the motor bar's ends (the bay shell / step plate presses them down)
        for side in (-1, 1):
            b = b.cut(xbox(mx - 6.25, mx + 6.25, side * (YI - 0.5), side * (TUB_W / 2 + 1), BAR_Z0, SPLIT_Z + 1))
        # shaft: U-slot 3.8 wide from the axle up, a 0.8 mm counterbore for the gearbox bushing
        b = b.cut(ycyl(3.8, WALL + 2, mx, AXLE_Z, min(sy * (YI - 1), sy * (YI + WALL + 1)))).cut(xbox(mx - 1.9, mx + 1.9, sy * (YI - 1), sy * (YI + WALL + 1), AXLE_Z, SPLIT_Z + 1))
        b = b.cut(ycyl(4.8, 0.8, mx, AXLE_Z, min(sy * YI, sy * (YI + 0.8)))).cut(xbox(mx - 2.4, mx + 2.4, sy * YI, sy * (YI + 0.8), AXLE_Z, SPLIT_Z + 1))
        # cradle: saddle under gearbox and can, side ribs either side of the gearbox (torque reaction)
        ys = sorted((sy * YI, sy * 4.0))
        b = b.union(xbox(mx - 6.0, mx + 6.0, ys[0], ys[1], FLOOR_TOP - 0.1, AXLE_Z - 5.0).intersect(xbox(sx * 20.2, sx * 40, -20, 20, 0, 30)))
        for rx0, rx1, ry in ((mx - 7.9, mx - 6.15, 13.0), (mx + 6.15, mx + 7.9, 13.0)):
            inner = abs(rx0) < abs(mx)                                      # the rib on the battery side stays clear of the battery
            b = b.union(xbox(rx0, rx1, sy * (15.2 if inner else ry), sy * (YI + 0.1), FLOOR_TOP - 0.1, AXLE_Z + 2.0))
        # floor post under the bar's ear screw
        ex = mx + sx * BAR_SCREW_DX
        post = zcyl(6.0, BAR_Z0 - FLOOR_TOP + 0.1, ex, 0, FLOOR_TOP - 0.1).intersect(xbox(sx * (abs(mx) + 6.2), sx * 40, -5, 5, 0, 30))   # flat face 0.2 off the motor
        b = b.union(post).cut(pilot(ex, 0, BAR_Z0, 8))
        # idler on the other wall: spacer boss outside (9 mm), M3 clearance, nut pocket 0.6 mm into the wall with a ring round it
        iy = -sy * YI
        boss = ycyl(9.0, IDLER_HUB - 0.3 - TUB_W / 2 + 0.5, mx, AXLE_Z, TUB_W / 2 - 0.5)
        k = 4.5 * 0.7071                                                # 45 deg keel under the boss: prints without support
        boss = boss.union(wedge_xz([(mx - k, AXLE_Z - k), (mx + k, AXLE_Z - k), (mx, AXLE_Z - 2 * k)], TUB_W / 2 - 0.5, IDLER_HUB - 0.3))
        if sy > 0: boss = boss.mirror("XZ")
        b = b.union(boss)
        b = b.union(soft(xbox(mx - 4.95, mx + 4.95, iy - sy * 0.1, iy + sy * 2.0, AXLE_Z - 4.5, AXLE_Z + 4.5), "|Y", 1.5))
        b = b.union(wedge_yz([(iy, AXLE_Z - 4.4), (iy + sy * 2.0, AXLE_Z - 4.4), (iy, AXLE_Z - 6.5)], mx - 4.95, mx + 4.95))   # 45 deg under the nut ring
        b = b.cut(ycyl(M3_CLEAR, IDLER_HUB + 2 - YI + 3, mx, AXLE_Z, -(IDLER_HUB + 1.0) if sy > 0 else YI - 3))
        b = b.cut(hexagon_y(5.7, min(iy - sy * 0.6, iy + sy * 2.1), max(iy - sy * 0.6, iy + sy * 2.1), mx, AXLE_Z))
    # board ledges (not under the left motor bar, which carries the board there, nor at the pillar)
    for sy in (-1, 1):
        for x0, x1 in ((-XI + 0.5, MOTORS[0][0] - 6.4), (MOTORS[0][0] + 6.4, XS - 1.5)):
            if sy < 0 and x0 < -30: x0 = HOLE_X + 2.7
            b = b.union(board_ledge(x0, x1, sy))
    # board screw pillar (rear right), M2 x 6
    b = b.union(soft(xbox(HOLE_X - 2.6, HOLE_X + 2.6, -YI - 0.1, HOLE_Y + 2.7, FLOOR_TOP - 0.1, DECK_Z), "|Z", 0.8)).cut(pilot(HOLE_X, HOLE_Y, DECK_Z, 8))
    # front corner blocks for the bay shell's two front screws
    for x, y in FRONT_SCREWS:
        sy = 1 if y > 0 else -1
        blk = xbox(x - 3.0, XI + 0.1, y - sy * 3.0, sy * (YI + 0.1), SPLIT_Z - 9, SPLIT_Z)
        blk = blk.union(wedge_xz([(XI, SPLIT_Z - 9), (x - 3.0, SPLIT_Z - 9), (XI, SPLIT_Z - 15.2)], min(y - sy * 3, sy * YI), max(y - sy * 3, sy * YI)))
        b = b.union(blk).cut(pilot(x, y, SPLIT_Z, 8))
    # rear tab, with a gusset under it
    rx, ry = REAR_TAB
    tab = soft(xbox(-TUB_L / 2 - 6.0, -TUB_L / 2 + 0.1, ry - 3.8, ry + 3.8, SPLIT_Z - 6, SPLIT_Z), "|Z", 1.5)
    tab = tab.union(wedge_xz([(-TUB_L / 2, SPLIT_Z - 6), (-TUB_L / 2 - 6.0, SPLIT_Z - 6), (-TUB_L / 2, SPLIT_Z - 12)], ry - 3.8, ry + 3.8))   # full-width gusset
    b = b.union(tab).cut(pilot(rx, ry, SPLIT_Z, 6))
    # front wall: bosses for the shovel screws, slot for the edge-sensor wires
    for y in (-5, 5):
        b = b.union(xbox(XI - 4.0, XI + 0.1, y - 3.0, y + 3.0, 9.0, 15.0)).union(wedge_xz([(XI + 0.1, 9.1), (XI - 4.0, 9.1), (XI + 0.1, 5.0)], y - 3.0, y + 3.0))
        b = b.cut(xcyl(M2_PILOT, 8.0, y, 12, XI - 5.0))     # pilot runs through the boss: the screw tip never bottoms
    b = b.cut(soft(xbox(XI - 1, XI + WALL + 1, -6, 6, 17.0, 23.5), "|X", 1.5))
    # rear wall: lower part of the USB-C opening
    ux, uy = board_to_robot(*USB_C_XY)
    b = b.cut(soft(box(WALL + 2, 12.5, 7.0, cx=-XI - WALL / 2, cy=uy, z0=DECK_Z + 1.6 + 1.63 - 3.5), "|X", 2.0))
    # battery: 1.5 mm locating rails round the pouch (0.4 mm clearance), strap slots, a push-out window
    for sx in (-1, 1):
        b = b.union(xbox(sx * 20.4, sx * 22.2, -4.0, 4.0, FLOOR_TOP - 0.1, FLOOR_TOP + 1.5))
    for sy in (-1, 1):
        for x0, x1 in ((-18.0, -14.0), (14.0, 18.0)):
            b = b.union(xbox(x0, x1, sy * 15.4, sy * (YI + 0.1), FLOOR_TOP - 0.1, FLOOR_TOP + 1.5))
    for x in (-12, 12):
        b = b.cut(soft(box(2.4, 24, FLOOR_T + 2, cx=x, z0=FLOOR_Z - 1), "|Z", 1.0))
    b = b.cut(soft(box(14, 14, FLOOR_T + 2, cx=0, z0=FLOOR_Z - 1), "|Z", 3))
    return b


def motor_bar(mx, sy):
    """3.2 mm bar across the body over one motor: ends in the wall-top notches, a finger closing the shaft slot,
    one M2 x 8 through an ear into a floor post. The bay shell (left) or the step plate (right) sits on its ends."""
    sx = 1 if mx > 0 else -1
    bar = xbox(mx - 6.0, mx + 6.0, -TUB_W / 2 + 0.05, TUB_W / 2 - 0.05, BAR_Z0, SPLIT_Z)
    ex = mx + sx * BAR_SCREW_DX
    ear = xbox(mx + sx * 5.9, ex + sx * 3.8, -4.2, 4.2, BAR_Z0, SPLIT_Z)
    bar = soft(bar.union(ear), "|Z", 1.0)
    finger = xbox(mx - 1.65, mx + 1.65, sy * (YI + 0.8), sy * (TUB_W / 2 - 0.05), AXLE_Z + 2.3, BAR_Z0 + 0.1)
    finger = finger.union(xbox(mx - 2.15, mx + 2.15, sy * (YI + 0.05), sy * (YI + 0.75), AXLE_Z + 2.6, BAR_Z0 + 0.1))   # fills the bushing recess above the bushing
    bar = bar.union(finger)
    bar = bar.cut(clear_z(ex, 0, BAR_Z0, SPLIT_Z, cb=SPLIT_Z - 1.6))
    if mx < 0:                                                  # the left bar is under the board: clear the board pillar
        bar = bar.cut(xbox(HOLE_X - 2.9, HOLE_X + 2.9, -YI - 3, HOLE_Y + 3.0, 0, 40))
        bar = bar.cut(soft(xbox(-26.0, -22.3, -15.5, -13.4, BAR_Z0 - 1, SPLIT_Z + 1), "|Z", 0.8))   # through slot for the battery socket's two pins
    return bar


# ======================= bay shell =======================
def bay_shell():
    bay = soft(xbox(-TUB_L / 2, XS + WALL, -TUB_W / 2, TUB_W / 2, SPLIT_Z, BAY_TOP), "|Z", 4.0)
    step = soft(xbox(XS, TUB_L / 2, -TUB_W / 2, TUB_W / 2, SPLIT_Z, SPLIT_Z + STEP_T), "|Z", 4.0)
    s = bay.union(step).cut(soft(xbox(-XI, XS, -YI, YI, SPLIT_Z - 1, BAY_TOP + 1), "|Z", 2.0))
    # tilt servo: notch for its gear tower (open at the top, the lid closes it); its ears screw into pads outside the wall
    s = s.cut(xbox(PX - 5.9 - 11.45, PX - 5.9 + 11.45, YI - 1.0, TUB_W / 2 + 2.3, PZ - 6.15, BAY_TOP + 1))
    for ex in SERVO_EARS:
        s = s.union(soft(xbox(ex - 3.0, ex + 3.0, TUB_W / 2 - 0.1, TUB_W / 2 + 2.0, PZ - 4.0, PZ + 4.0), "|Y", 1.0)).cut(xbox(PX - 5.9 - 11.45, PX - 5.9 + 11.45, YI - 1.0, TUB_W / 2 + 2.3, PZ - 6.15, BAY_TOP + 1))
        s = s.cut(ycyl(M2_PILOT, WALL + 3.0, ex, PZ, YI - 0.5))
    # right pivot boss with a 6.4 mm shoulder through the arm: the M3 screw clamps the shoulder, not the arm, so the arm turns freely
    k = 5.0 * 0.7071
    pv = ycyl(10, 6.6, PX, PZ, -TUB_W / 2 - 6.3).union(ycyl(PIVOT_D, PIVOT_L, PX, PZ, -TUB_W / 2 - 6.3 - PIVOT_L))
    pv = pv.union(wedge_xz([(PX - k, PZ + k), (PX + k, PZ + k), (PX, PZ + 2 * k)], -TUB_W / 2 - 6.3, -TUB_W / 2 + 0.1).intersect(xbox(-60, 60, -40, 0, 0, BAY_TOP)))   # keel, stops at the top rim: prints upside down without support
    s = s.union(pv).cut(ycyl(2.5, 14, PX, PZ, -TUB_W / 2 - 6.3 - PIVOT_L - 1))
    # rear wall: USB-C opening (upper part), switch slot open at the bottom so the shell drops over the lever, light window
    ux, uy = board_to_robot(*USB_C_XY); sx_, sy_ = board_to_robot(*SWITCH_XY)
    s = s.cut(soft(box(WALL + 2, 12.5, 7.0, cx=-XI - WALL / 2, cy=uy, z0=DECK_Z + 1.6 + 1.63 - 3.5), "|X", 2.0))
    s = s.cut(xbox(-XI - WALL - 1, -XI + 1, sy_ - 3.25, sy_ + 3.25, SPLIT_Z - 1, DECK_Z + 1.6 + 3.2))
    s = s.cut(soft(xbox(-XI - WALL - 1, -XI + 1, 13.9, 16.9, DECK_Z + 2.0, DECK_Z + 4.6), "|X", 1.0))
    # riser: head cable slot; lips (2.4 thick, with a gusset) that hold the board's front edge down
    s = s.cut(soft(box(WALL + 2, 16, 9, cx=XS + WALL / 2, z0=STEP_TOP + STEP_T + 3), "|X", 2))
    lz0, lz1 = DECK_Z + 1.6 + 0.05, DECK_Z + 1.6 + 2.45
    for y0, y1 in ((-15.0, -3.0), (11.5, 15.5)):
        s = s.union(xbox(2.4, XS + 0.1, y0, y1, lz0, lz1)).union(wedge_xz([(XS + 0.1, lz1), (XS - 3.5, lz1), (XS + 0.1, lz1 + 3.5)], y0, y1))
    # rear tab (3 mm, 7.6 wide) and the two front screws through the step plate (pan heads, no countersink)
    rx, ry = REAR_TAB
    s = s.union(soft(xbox(-TUB_L / 2 - 6.0, -TUB_L / 2 + 0.1, ry - 4.2, ry + 4.2, SPLIT_Z, SPLIT_Z + 3.0), "|Z", 1.5)).cut(clear_z(rx, ry, SPLIT_Z, SPLIT_Z + 3.0))
    for g0, g1 in ((ry - 4.2, ry - 2.2), (ry + 2.2, ry + 4.2)):                # gussets either side of the screw head (support when printed upside down)
        s = s.union(wedge_xz([(-TUB_L / 2 + 0.1, SPLIT_Z + 2.9), (-TUB_L / 2 - 6.0, SPLIT_Z + 2.9), (-TUB_L / 2 + 0.1, SPLIT_Z + 9.0)], g0, g1))
    for x, y in FRONT_SCREWS:
        s = s.cut(clear_z(x, y, SPLIT_Z, SPLIT_Z + STEP_T))
    # locating keys that drop 2.5 mm inside the base walls (0.25 mm clearance), so the shell cannot shift on its screws
    for kx0, kx1 in STEP_KEYS:
        for sy in (-1, 1):
            s = s.union(xbox(kx0, kx1, sy * (YI - 0.25), sy * (YI - 2.05), SPLIT_Z - 2.5, SPLIT_Z + 0.1))
    for sy in (-1, 1):
        s = s.union(xbox(XI - 2.05, XI - 0.25, sy * 4.6, sy * 10.0, SPLIT_Z - 2.5, SPLIT_Z + 0.1))
    # bosses under the lid screws: 6 x 6 blocks in the corners
    for x, y in LID_SCREWS:
        sy = 1 if y > 0 else -1
        bx = xbox(x - 3.0, x + 3.0, y - sy * 3.0, sy * (YI + 0.1), BAY_TOP - 8, BAY_TOP)
        if x < 0: bx = bx.union(xbox(-XI - 0.1, x + 3.0, y - sy * 3.0, sy * (YI + 0.1), BAY_TOP - 8, BAY_TOP))
        else: bx = bx.union(xbox(x - 3.0, XS + 0.1, y - sy * 3.0, sy * (YI + 0.1), BAY_TOP - 8, BAY_TOP))
        bx = bx.union(wedge_yz([(sy * YI, BAY_TOP - 8), (y - sy * 3.0, BAY_TOP - 8), (sy * YI, BAY_TOP - 12)], x - 3.0, x + 3.0))
        s = s.union(bx).cut(pilot(x, y, BAY_TOP, 7))
    return s


def bay_lid():
    lid = soft(xbox(-TUB_L / 2, XS + WALL, -TUB_W / 2, TUB_W / 2, BAY_TOP, BAY_TOP + LID_T), "|Z", 4.0)
    lid = P.cham(lid, ">Z", 0.8)
    for x, y in LID_SCREWS:
        lid = lid.cut(clear_z(x, y, BAY_TOP, BAY_TOP + LID_T))
    for gx in range(4):                                                       # vents over the boost converter: 2 mm slots, 2 mm webs
        lid = lid.cut(soft(box(2.0, 12, LID_T + 4, cx=-27 + 4.0 * gx, cy=-6, z0=BAY_TOP - 1), "|Z", 0.95))
    # keys that drop 2 mm inside the bay walls, clear of the servo and the lid bosses
    for x0, x1, y0, y1 in ((-24.0, -12.0, -YI + 0.25, -YI + 2.05), (4.3, 6.8, YI - 2.05, YI - 0.25), (-XI + 0.25, -XI + 2.05, -5.0, 5.0)):
        lid = lid.union(xbox(x0, x1, y0, y1, BAY_TOP - 2.0, BAY_TOP + 0.1))
    lid = lid.cut(soft(xbox(-TUB_L / 2 - 1, -TUB_L / 2 + 1.5, -4, 4, BAY_TOP + 1.8, BAY_TOP + LID_T + 1), "|X", 1.0))   # finger notch to lift it
    return lid


# ======================= head =======================
def head_body():
    hx = (HEAD_X0 + HEAD_X1 - FACE_T) / 2
    shell = soft(box(HEAD_L - FACE_T, HEAD_W, HEAD_H, cx=hx, z0=HEAD_Z), "|X", 6.0)
    shell = P.cham(shell, "<X", 1.5)
    h = shell.cut(soft(xbox(HEAD_X0 + 2, HEAD_X1, -HEAD_W / 2 + 2, HEAD_W / 2 - 2, HEAD_Z + 2, HEAD_TOP - 2), "|X", 4.0))   # inner round = outer 6 - wall 2: 2 mm all round
    # speaker grille (1.5 mm holes, 1.7 mm webs) and the cup that locates the speaker (1.75 mm ring)
    for gx in (-6.4, -3.2, 0, 3.2, 6.4):
        for gz in (-6.4, -3.2, 0, 3.2, 6.4):
            if abs(gx) + abs(gz) <= 9.7:
                h = h.cut(ycyl(1.5, 6, SPK_X + gx, SPK_Z + gz, HEAD_W / 2 - 4))
    h = h.union(ycyl(24.0, 1.6, SPK_X, SPK_Z, HEAD_W / 2 - 2 - 1.6).cut(ycyl(20.5, 3, SPK_X, SPK_Z, HEAD_W / 2 - 4)))
    # amplifier posts, 5.5 mm
    for sx in (-6.4, 6.4):
        h = h.union(zcyl(5.5, AMP_Z - HEAD_Z - 1.9, AMP_X + sx, AMP_Y - 6.4, HEAD_Z + 1.9)).cut(pilot(AMP_X + sx, AMP_Y - 6.4, AMP_Z, 3.4))
    # XIAO shelf: 2.8 mm, joined to the left wall, stiffened by a 2.4 mm rib under it
    sz = CAM_Z - 8.9
    h = h.union(xbox(HEAD_X1 - 13.6, HEAD_X1 - 8.4, -10, HEAD_W / 2 - 1.9, sz - 2.8, sz))
    h = h.union(xbox(HEAD_X1 - 11.9, HEAD_X1 - 9.5, -10, HEAD_W / 2 - 1.9, sz - 7.2, sz - 2.7))
    h = h.union(wedge_yz([(HEAD_W / 2 - 1.9, sz - 7.2), (HEAD_W / 2 - 1.9, sz - 14.0), (HEAD_W / 2 - 8.7, sz - 7.2)], HEAD_X1 - 11.9, HEAD_X1 - 9.5))
    # roof bosses for the face's two top screws: 5.9 wide, joined to roof and side wall, 6.5 mm pilot
    for y, z in FACE_TOP_SCREWS:
        sy = 1 if y > 0 else -1
        h = h.union(xbox(HEAD_X1 - 8.5, HEAD_X1 - FACE_T, sy * 11.0, sy * (HEAD_W / 2 - 1.9), z - 3.0, HEAD_TOP - 1.9))
        hb_ = HEAD_TOP - 1.9 - (z - 3.0)                                 # 45 deg behind the boss (the head prints back-down)
        h = h.union(wedge_xz([(HEAD_X1 - 8.4, z - 3.0), (HEAD_X1 - 8.4, HEAD_TOP - 1.8), (HEAD_X1 - 8.4 - hb_, HEAD_TOP - 1.8)], min(sy * 11.0, sy * (HEAD_W / 2 - 1.9)), max(sy * 11.0, sy * (HEAD_W / 2 - 1.9))))
        h = h.cut(xcyl(M2_PILOT, 7.5, y, z, HEAD_X1 - FACE_T - 6.5))
    # bridge on the floor that takes the face's tongue (the display stands on the tongue)
    tz0 = HEAD_Z + 2.0
    bt = tz0 + TONGUE_T + 0.35 + 2.2
    h = h.union(xbox(HEAD_X1 - 14.5, HEAD_X1 - 9.0, -8.3, 8.3, tz0 - 0.1, bt))
    h = h.union(wedge_xz([(HEAD_X1 - 14.4, tz0 - 0.1), (HEAD_X1 - 14.4, bt), (HEAD_X1 - 14.4 - (bt - tz0), tz0 - 0.1)], -8.3, 8.3))   # 45 deg ramp behind the bridge
    h = h.cut(xbox(HEAD_X1 - 15, HEAD_X1 - 8.5, -6.25, 6.25, tz0 - 0.05, tz0 + TONGUE_T + 0.35))
    # inside pads behind the arm screws, above the speaker, on both sides
    for sy in (-1, 1):
        h = h.union(xbox(HEAD_X0 + 1.9, HEAD_X0 + 7.5, sy * (HEAD_W / 2 - 1.9), sy * (HEAD_W / 2 - 4.6), ARM_SCREWS[0][1] - 3.5, ARM_SCREWS[1][1] + 3.5))
        for x, z in ARM_SCREWS:
            h = h.cut(ycyl(M2_PILOT, 6.0, x, z, -HEAD_W / 2 - 1 if sy < 0 else HEAD_W / 2 - 5))
    # back: cable entry at the bottom, vents behind the XIAO
    h = h.cut(soft(xbox(HEAD_X0 - 1, HEAD_X0 + 3, -6, 6, HEAD_Z - 1, HEAD_Z + 7), "|X", 2.0))
    for k in range(4):
        h = h.cut(soft(xbox(HEAD_X0 - 1, HEAD_X0 + 3, -7 + 4.7 * k - 1.0, -7 + 4.7 * k + 1.0, CAM_Z - 6, CAM_Z + 6), "|X", 0.9))
    return h


def head_face():
    f = soft(xbox(HEAD_X1 - FACE_T, HEAD_X1, -HEAD_W / 2, HEAD_W / 2, HEAD_Z, HEAD_TOP), "|X", 6.0)
    f = P.cham(f, ">X", 0.8)
    f = f.cut(soft(box(6, 23, 12, cx=HEAD_X1 - 1, cy=0.5, z0=LCD_Z - 6), "|X", 1.0))      # display window (display mounted upside down)
    f = f.cut(xcyl(8.0, 6, 0, CAM_Z, HEAD_X1 - 4))                                   # camera window
    f = f.cut(xcyl(1.5, 6, 7.75, CAM_Z, HEAD_X1 - 4))                                # microphone hole
    # camera sleeve, 1.55 mm walls: holds the front of the XIAO stack by the camera's square holder
    sl = xbox(HEAD_X1 - 6.4, HEAD_X1 - FACE_T + 0.1, -6.25, 6.25, CAM_Z - 5.95, CAM_Z + 6.25).cut(xbox(HEAD_X1 - 7, HEAD_X1, -4.45, 4.45, CAM_Z - 4.45, CAM_Z + 4.45))
    f = f.union(sl)
    # tongue under the display: slides into the bridge on the head floor
    f = f.union(soft(xbox(HEAD_X1 - 14.3, HEAD_X1 - FACE_T + 0.1, -6.0, 6.0, HEAD_Z + 2.05, HEAD_Z + 2.05 + TONGUE_T), "|Z", 0.8))
    # bosses for the two display brackets, above the display, as deep as the display
    for y, z in DISPLAY_SCREWS:
        sy = 1 if y > 0 else -1
        f = f.union(xbox(PCB_BACK, HEAD_X1 - FACE_T + 0.1, sy * 11.0, sy * 16.6, LCD_Z + 12.3, LCD_Z + 18.6)).cut(xcyl(M2_PILOT, 5.0, y, z, PCB_BACK - 0.5))
    for y, z in FACE_TOP_SCREWS:
        f = f.cut(xcyl(M2_CLEAR, 4, y, z, HEAD_X1 - 3))
    return f


def display_bracket(sy):
    """2.4 mm plate screwed to the face boss; its lower edge presses on the display board's top corner"""
    y0, y1 = (11.0, 16.8) if sy > 0 else (-16.8, -11.0)
    zb = LCD_Z + (9.6 if sy > 0 else 10.5)                    # right side stays above the display's header
    y, z = DISPLAY_SCREWS[0] if sy > 0 else DISPLAY_SCREWS[1]
    c = xbox(PCB_BACK - 2.4, PCB_BACK, y0, y1, zb, LCD_Z + 18.6 + 1.8)
    c = c.union(xbox(PCB_BACK - 0.1, PCB_BACK + 3.0, y0, y1, LCD_Z + 18.6 + 0.1, LCD_Z + 18.6 + 1.8))   # lip over the boss: stops it turning
    return soft(c, "|X", 0.8).cut(xcyl(M2_CLEAR, 4, y, z, PCB_BACK - 3))


def head_arm(sy):
    """separate arm, printed flat: pivot disc, a 3.5 mm plate to the head side, and a block screwed to the head
    with 2 x M2 x 8 (heads in pockets). Left (sy=1): the servo horn sits in a pocket in its inside face.
    Right (sy=-1): turns on an M3 x 10 in the bay shell's pivot boss."""
    t = ARM_T + (1.5 if sy > 0 else 0)                         # left arm 5 mm: 4.4 mm of thread for the horn screws, outer face stays flat
    y_in = ARM_L_Y if sy > 0 else ARM_R_Y + ARM_T              # face toward the body
    y_out = y_in + sy * t
    ya, yb = min(y_in, y_out), max(y_in, y_out)
    a = ycyl(12, t, PX, PZ, ya).union(xbox(PX, HEAD_X0 + 9.2, ya, yb, PZ - 6, PZ + 6))
    hb = sy * HEAD_W / 2
    blk = xbox(HEAD_X0 + 0.3, HEAD_X0 + 9.2, min(hb, y_out), max(hb, y_out), PZ - 6, ARM_Z1)
    a = a.union(blk)
    a = a.union(wedge_xz([(HEAD_X0 + 0.3, PZ + 6), (HEAD_X0 + 0.3, PZ + 14), (HEAD_X0 - 7, PZ + 6)], ya, yb))   # gusset between plate and block
    a = soft(a, "|Y", 1.0)
    for x, z in ARM_SCREWS:
        a = a.cut(ycyl(M2_CLEAR, 30, x, z, -40 if sy < 0 else 10))
        pocket_end = hb + sy * 3.0                                      # leaves 3 mm of block under the screw head
        a = a.cut(ycyl(M2_HEAD, abs(y_out - pocket_end) + 1, x, z, min(pocket_end, y_out + sy * 1)))
    if sy > 0:
        a = a.cut(ycyl(4.2, t + 2, PX, PZ, ya - 1))                  # access to the horn's centre screw
        hub = ycyl(7.6, 1.0, PX, PZ, ya - 0.01).union(xbox(PX, PX + 15.5, ya - 0.01, ya + 1.0, PZ - 3.3, PZ + 3.3)).union(ycyl(4.4, 1.0, PX + 15.5, PZ, ya - 0.01))
        a = a.cut(hub)                                                  # pocket for the horn
        # the horn screws come from the servo side, through the horn into the arm
        for hx_ in (6.5, 10.5):
            a = a.cut(ycyl(M2_PILOT, ARM_T + 4, PX + hx_, PZ, ya - 1))
    else:
        a = a.cut(ycyl(PIVOT_D + 0.4, ARM_T + 2, PX, PZ, ya - 1))                 # turns on the boss's shoulder
    return a


# ======================= front =======================
def shovel():
    x0 = TUB_L / 2
    flange = soft(xbox(x0, x0 + 2.4, -17.0, 13.0, SHELF_Z0, 17.0), "|X", 1.5)
    for y in (-5, 5):
        flange = flange.cut(xcyl(M2_CLEAR, 4, y, 12, x0 - 1))
    shelf = xbox(x0 + 2.0, BLADE_X, -TUB_W / 2, TUB_W / 2, SHELF_Z0, EDGE_Z).union(xbox(EDGE_X - 8.5, BLADE_X, -BLADE_W / 2, BLADE_W / 2, SHELF_Z0, EDGE_Z))
    shelf = soft(shelf, "|Z", 1.0)
    shelf = shelf.union(wedge_xz([(x0 + 2.0, EDGE_Z), (x0 + 2.0, EDGE_Z + 4), (x0 + 6.0, EDGE_Z)], -15, -9)).union(wedge_xz([(x0 + 2.0, EDGE_Z), (x0 + 2.0, EDGE_Z + 4), (x0 + 6.0, EDGE_Z)], 6, 11))
    # under the shelf: nut bosses for the sensors' M3 screws (nut goes in from below), pilot bosses for the hood
    for sy in (-1, 1):
        shelf = shelf.cut(box(12, 8, 6, cx=EDGE_X, cy=sy * EDGE_Y, z0=SHELF_Z0 - 1))
        ny = sy * (EDGE_Y - 10)
        shelf = shelf.union(zcyl(10.6, SHELF_Z0 - 3.6 + 0.1, EDGE_X, ny, 3.6))
        shelf = shelf.cut(zcyl(M3_CLEAR, 10, EDGE_X, ny, 2)).cut(hexagon_z(5.7, 2.6, EDGE_X, ny, 3.5))
    for sy in (-1, 1):                                                   # relief for the header pins under each sensor board
        shelf = shelf.cut(xbox(EDGE_X - 4.6, EDGE_X + 4.6, sy * 1.0, sy * 2.6, EDGE_Z - 1.4, EDGE_Z + 0.1))
    for ry in (-10.0, 10.0):                                             # two ribs under the shelf, flange to blade
        shelf = shelf.union(xbox(x0 + 2.0, BLADE_X + 0.5, ry - 1.1, ry + 1.1, 4.5, SHELF_Z0 + 0.1))
    for x, y in HOOD_SCREWS:
        shelf = shelf.union(zcyl(5.2, SHELF_Z0 - 4.0 + 0.1, x, y, 4.0)).cut(pilot(x, y, EDGE_Z, 5.5))
    blade = (cq.Workplane("XZ").polyline([(BLADE_X, 2), (BLADE_X + 7, 1), (BLADE_X + 8, 1), (BLADE_X + 8, 2.8), (BLADE_X + 1.5, 2 + BLADE_H), (BLADE_X, 2 + BLADE_H)]).close()
             .extrude(-BLADE_W).translate((0, -BLADE_W / 2, 0)))
    return flange.union(shelf).union(soft(blade, "|X", 1.0))


def sensor_hood():
    """1.6 mm box over both sensors' plugs; the wires leave through a window high in its back"""
    z0, z1 = EDGE_Z + 1.6 + 0.3, EDGE_Z + 1.6 + 2.5 + PLUG_L + 4.0 + 0.4 + 1.8
    outer = soft(xbox(EDGE_X - 7.3, EDGE_X + 7.3, -5.0, 5.0, z0, z1), "|Z", 1.0)
    h = outer.cut(xbox(EDGE_X - 5.5, EDGE_X + 5.5, -3.2, 3.2, z0 - 1, z1 - 1.8))
    h = h.cut(soft(xbox(EDGE_X - 8, EDGE_X - 5, -3.0, 3.0, z1 - 9.0, z1 - 2.6), "|X", 1.0))
    foot = soft(xbox(EDGE_X - 13.1, EDGE_X - 7.2, -8.0, 8.0, EDGE_Z, EDGE_Z + 3.0), "|Z", 1.0)
    for g0, g1 in ((-8.0, -5.8), (-1.0, 1.0), (5.8, 8.0)):              # three gusset webs beside the screw heads: the hood prints top-down
        foot = foot.union(wedge_xz([(EDGE_X - 7.2, EDGE_Z + 2.9), (EDGE_X - 13.1, EDGE_Z + 2.9), (EDGE_X - 7.2, EDGE_Z + 8.8)], g0, g1))
    h = h.union(foot)
    for x, y in HOOD_SCREWS:
        h = h.cut(clear_z(x, y, EDGE_Z, EDGE_Z + 3.0))
        h = h.cut(zcyl(M2_HEAD, 10, x, y, EDGE_Z + 3.0))                  # room for the screw head and driver, between the webs
    return h


# ======================= placing everything =======================
L = cq.Location
def T(x, y, z): return L(cq.Vector(x, y, z))
def R(axis, deg): return L(cq.Vector(0, 0, 0), cq.Vector(*axis), deg)
RX, RY, RZ = (1, 0, 0), (0, 1, 0), (0, 0, 1)
HEAD_TILT = T(PX, 0, PZ) * R(RY, -TILT) * T(-PX, 0, -PZ)

GROUPS = [("drive", "Tracks and motors"), ("power", "Battery and power board"), ("head_tilt", "Tilt servo"), ("face", "Display"),
          ("brain_and_camera", "XIAO ESP32S3 Sense"), ("voice", "Speaker and amplifier"), ("senses", "Edge sensors"),
          ("wiring", "Plugs and leads"), ("screws", "Screws and nuts")]
groups = {g: Node(g) for g, _ in GROUPS}
LABELS, LOCS = {}, {}
def put(group, name, node, loc, label):
    node.name = name
    groups[group].add(node, loc)
    LABELS[name] = label; LOCS[name] = loc

LOC_DISPLAY = HEAD_TILT * T(HEAD_X1 - FACE_T, 0, LCD_Z) * R(RX, 180)       # upside down: its header ends up on the -y side
LOC_BRAIN = HEAD_TILT * T(HEAD_X1 - 2.6, 0, CAM_Z)            # lens tip 2.6 behind the face front; the SD slot stays 0.2 clear of the display board
LOC_AMP = HEAD_TILT * T(AMP_X, AMP_Y, AMP_Z) * R(RZ, 180)
LOC_EDGE = {"left": T(EDGE_X, EDGE_Y, EDGE_Z), "right": T(EDGE_X, -EDGE_Y, EDGE_Z) * R(RZ, 180)}

put("drive", "track_left", P.pololu_track_22t(), T(MOTORS[0][0], TRACK_Y, AXLE_Z) * R(RX, 90), "Pololu 22T track, left (driven at the rear)")
put("drive", "track_right", P.pololu_track_22t(), T(MOTORS[1][0], -TRACK_Y, AXLE_Z) * R(RZ, 180) * R(RX, 90), "Pololu 22T track, right (driven at the front)")
put("drive", "motor_left", P.motor_ga12_n20(), T(MOTORS[0][0], GEARBOX_Y, AXLE_Z), "GA12-N20 motor, left (rear)")
put("drive", "motor_right", P.motor_ga12_n20(), T(MOTORS[1][0], -GEARBOX_Y, AXLE_Z) * R(RZ, 180), "GA12-N20 motor, right (front)")
put("power", "battery", P.lipo_803040(leads=False), T(0, 0, FLOOR_TOP), "LiPo 803040, 1000 mAh")
put("power", "power_board", P.power_board(), T(BOARD_X0, BOARD_Y0, DECK_Z), "Power board (KiCad 3D)")
put("head_tilt", "servo_tilt", P.servo_sg90(horn=None, lead=18.0), T(PX, TUB_W_IN / 2 - 2.5, PZ) * R(RX, -90), "SG90 tilt servo")
put("head_tilt", "servo_horn", P.servo_sg90(horn="single", horn_only=True), HEAD_TILT * T(PX, TUB_W_IN / 2 - 2.5, PZ) * R(RX, -90), "SG90 single horn (turns with the head)")
put("face", "face_display", P.display_st7735_096(), LOC_DISPLAY, "0.96 in IPS display")
put("brain_and_camera", "brain_camera", P.xiao_esp32s3_sense(), LOC_BRAIN, "XIAO ESP32S3 Sense")
put("voice", "speaker", P.speaker_20mm(), HEAD_TILT * T(SPK_X, HEAD_W / 2 - 2.4, SPK_Z) * R(RZ, -90), "20 mm speaker")
put("voice", "speaker_amplifier", P.amp_max98357a(terminal=False), LOC_AMP, "MAX98357A amplifier (speaker leads soldered, no terminal block)")
put("senses", "edge_sensor_left", P.tcrt5000_module(), LOC_EDGE["left"], "TCRT5000 edge sensor, left")
put("senses", "edge_sensor_right", P.tcrt5000_module(), LOC_EDGE["right"], "TCRT5000 edge sensor, right")

# ---------------- wiring ----------------
STRIP_TOP = DECK_Z + 1.6 + 2.5
WIRING_HOST = {}
for ref, label in (("J3", "EDGE L"), ("J4", "EDGE R"), ("J5", "TILT servo"), ("J6", "MOT L"), ("J7", "MOT R"), ("J8", "HEAD"), ("J9", "SV G 3V G"), ("J11", "PL PR")):
    p = PB[ref]; n = round(abs(p["x1"] - p["x0"]) / 2.54)
    cx, cy = board_to_robot(*_centre(ref))
    name = "plug_" + ref
    put("wiring", name, P.dupont_row(n), T(cx, cy, STRIP_TOP), "Dupont plug on %s (%s)" % (ref, label))
    WIRING_HOST[name] = "power_board"
put("wiring", "plug_display", P.dupont_row(8, along="x"), LOC_DISPLAY * T(-7.1, 12.7, 0) * R(RY, -90), "Dupont plug on the display")
WIRING_HOST["plug_display"] = "face_display"
for k, zz in enumerate((-7.62, 7.62)):
    put("wiring", "plug_xiao_%d" % k, P.dupont_row(7, along="y"), LOC_BRAIN * T(-10.2 - 1.0 - 2.5, 0, zz) * R(RY, -90), "Dupont plug on the XIAO, row %d" % (k + 1))
    WIRING_HOST["plug_xiao_%d" % k] = "brain_camera"
put("wiring", "plug_amp", P.dupont_row(7, wire=2.5), LOC_AMP * T(0, -7.8, 1.6 + 2.5), "Dupont plug on the amplifier")
WIRING_HOST["plug_amp"] = "speaker_amplifier"
for side in ("left", "right"):
    put("wiring", "plug_edge_" + side, P.dupont_row(4), LOC_EDGE[side] * T(0, -25.5, 1.6 + 2.5), "Dupont plug on the %s edge sensor" % side)
    WIRING_HOST["plug_edge_" + side] = "edge_sensor_" + side
jx, jy = board_to_robot(*_centre("J2"))
put("wiring", "plug_battery", P.jst_ph_plug(), T(jx, jy, DECK_Z + 1.6), "JST PH plug in the battery socket")
WIRING_HOST["plug_battery"] = "power_board"
lead = Node("battery_lead")
for dy, col in ((0.65, "red"), (-0.65, "black")):
    pts = [(-20.3, dy, FLOOR_TOP + 4.0), (-25.0, -6.0 + dy, FLOOR_TOP + 3.5), (-34.6, -14.0 + dy, FLOOR_TOP + 3.5),
           (-34.6, -14.0 + dy, DECK_Z + 4.5), (-29.0, -14.0 + dy, DECK_Z + 12.5), (jx, jy + dy, DECK_Z + 1.6 + 9.5)]
    lead.children.append(Leaf("lead_" + col, P.wire_path(pts, 1.1), P.COL[col]))
put("wiring", "battery_lead", lead, L(), "Battery leads, up through the board's corner notch")

# ---------------- screws ----------------
def screw(d, length, hd, hh, name):
    head_ = zcyl(hd, hh, z0=-hh).cut(xbox(-hd * 0.33, hd * 0.33, -0.25, 0.25, -hh - 1, -hh * 0.4)).cut(xbox(-0.25, 0.25, -hd * 0.33, hd * 0.33, -hh - 1, -hh * 0.4))
    n = Node(name)
    n.children += [Leaf("head", soft(head_, "<Z", hh * 0.35), P.COL["steel"]), Leaf("shank", zcyl(d, length), P.COL["steel"])]
    return n
M2, M3 = (2.0, 3.8, 1.4), (3.0, 5.5, 1.8)
DIR = {"+x": R(RY, 90), "-x": R(RY, -90), "+y": R(RX, -90), "-y": R(RX, 90), "-z": R(RX, 180), "+z": L()}
SCREW_COUNT = {}
def sc(size, length, at, v, name, tilt=False):
    d, hd, hh = size
    loc = T(*at) * DIR[v]
    if tilt: loc = HEAD_TILT * loc
    put("screws", name, screw(d, length, hd, hh, "M%d x %d" % (d, length)), loc, "M%d x %d screw" % (d, length))
    SCREW_COUNT["M%d x %d" % (d, length)] = SCREW_COUNT.get("M%d x %d" % (d, length), 0) + 1
def nut(name, loc):
    n = Node("M3 nut"); n.children.append(Leaf("nut", cq.Workplane("XZ").polygon(6, 6.2).extrude(2.4).cut(P.CY(3.0, 4, y0=-3)), P.COL["steel"]))
    put("screws", name, n, loc, "M3 nut"); SCREW_COUNT["M3 nut"] = SCREW_COUNT.get("M3 nut", 0) + 1

for i, (mx, sy) in enumerate(MOTORS):
    sx = 1 if mx > 0 else -1
    sc(M2, 8, (mx + sx * BAR_SCREW_DX, 0, SPLIT_Z - 1.6), "-z", "screw_motor_bar_%d" % i)
    nut("nut_idler_%d" % i, T(mx, -sy * (YI + 0.5), AXLE_Z) * (R(RZ, 180) if sy > 0 else L()))
sc(M3, 20, (MOTORS[1][0], TRACK_Y + TRACK_W / 2 - 1.8, AXLE_Z), "-y", "screw_idler_left")
sc(M3, 20, (MOTORS[0][0], -(TRACK_Y + TRACK_W / 2 - 1.8), AXLE_Z), "+y", "screw_idler_right")
sc(M2, 6, (HOLE_X, HOLE_Y, DECK_Z + 1.6), "-z", "screw_board")
for i, (x, y) in enumerate(FRONT_SCREWS):
    sc(M2, 8, (x, y, SPLIT_Z + STEP_T), "-z", "screw_step_%d" % i)
sc(M2, 8, (REAR_TAB[0], REAR_TAB[1], SPLIT_Z + 3.0), "-z", "screw_rear_tab")
for i, (x, y) in enumerate(LID_SCREWS):
    sc(M2, 8, (x, y, BAY_TOP + LID_T), "-z", "screw_lid_%d" % i)
for i, ex in enumerate(SERVO_EARS):
    sc(M2, 8, (ex, TUB_W_IN / 2 - 2.5, PZ), "+y", "screw_servo_ear_%d" % i)
for i, hx in enumerate((6.5, 10.5)):
    sc(M2, 6, (PX + hx, HORN_TOP_Y - 1.6, PZ), "+y", "screw_horn_%d" % i, tilt=True)   # from the servo side, through the horn
sc(M3, 10, (PX, PIVOT_Y0 - 0.5, PZ), "+y", "screw_head_pivot")
put("screws", "washer_head_pivot", Node("M3 washer", [Leaf("washer", ycyl(7.0, 0.5, 0, 0, 0).cut(ycyl(3.2, 2, 0, 0, -1)), P.COL["steel"])]), T(PX, PIVOT_Y0 - 0.5, PZ), "M3 washer (7 mm), under the pivot screw head")
SCREW_COUNT["M3 washer"] = 1
for sy, nm in ((1, "left"), (-1, "right")):
    for i, (x, z) in enumerate(ARM_SCREWS):
        sc(M2, 8, (x, sy * (HEAD_W / 2 + 3.0), z), "-y" if sy > 0 else "+y", "screw_arm_%s_%d" % (nm, i), tilt=True)
for i, (y, z) in enumerate(FACE_TOP_SCREWS):
    sc(M2, 8, (HEAD_X1, y, z), "-x", "screw_face_top_%d" % i, tilt=True)
for i, (y, z) in enumerate(DISPLAY_SCREWS):
    sc(M2, 6, (PCB_BACK - 2.4, y, z), "+x", "screw_display_bracket_%d" % i, tilt=True)
for i, sx in enumerate((-6.4, 6.4)):
    sc(M2, 5, (AMP_X + sx, AMP_Y - 6.4, AMP_Z + 1.6), "-z", "screw_amp_%d" % i, tilt=True)
for i, y in enumerate((-5, 5)):
    sc(M2, 8, (TUB_L / 2 + 2.4, y, 12), "-x", "screw_shovel_%d" % i)
for i, sy in enumerate((-1, 1)):
    sc(M3, 8, (EDGE_X, sy * (EDGE_Y - 10), EDGE_Z + 1.6), "-z", "screw_edge_sensor_%d" % i)
    nut("nut_edge_sensor_%d" % i, T(EDGE_X, sy * (EDGE_Y - 10), 6.05) * R(RX, 90))
for i, (x, y) in enumerate(HOOD_SCREWS):
    sc(M2, 8, (x, y, EDGE_Z + 3.0), "-z", "screw_hood_%d" % i)

# ---------------- printed pieces ----------------
def tilted(fn): return lambda: fn().rotate((PX, 0, PZ), (PX, 1, PZ), -TILT)
SHELL = {
    "shell_2_2_base": (base, (0.62, 0.72, 0.74), "Base (floor and lower walls)"),
    "shell_2_2_motor_bar_left": (lambda: motor_bar(*MOTORS[0]), (0.93, 0.62, 0.25), "Motor bar, left (rear)"),
    "shell_2_2_motor_bar_right": (lambda: motor_bar(*MOTORS[1]), (0.93, 0.62, 0.25), "Motor bar, right (front)"),
    "shell_2_2_bay_shell": (bay_shell, (0.55, 0.67, 0.71), "Bay shell, riser and step"),
    "shell_2_2_bay_lid": (bay_lid, (0.48, 0.6, 0.64), "Bay lid"),
    "shell_2_2_head_body": (tilted(head_body), (0.74, 0.84, 0.86), "Head body"),
    "shell_2_2_head_face": (tilted(head_face), (0.9, 0.92, 0.92), "Head face"),
    "shell_2_2_display_bracket_left": (tilted(lambda: display_bracket(1)), (0.93, 0.62, 0.25), "Display bracket, left"),
    "shell_2_2_display_bracket_right": (tilted(lambda: display_bracket(-1)), (0.93, 0.62, 0.25), "Display bracket, right"),
    "shell_2_2_head_arm_left": (tilted(lambda: head_arm(1)), (0.66, 0.76, 0.78), "Head arm, left (servo horn side)"),
    "shell_2_2_head_arm_right": (tilted(lambda: head_arm(-1)), (0.66, 0.76, 0.78), "Head arm, right (pivot side)"),
    "shell_2_2_shovel": (shovel, (0.85, 0.45, 0.38), "Shovel and sensor shelf"),
    "shell_2_2_sensor_hood": (sensor_hood, (0.93, 0.62, 0.25), "Sensor plug hood"),
}
shell = Node("shell_2_2")
shell_solids = {}
for name, (fn, col, label) in SHELL.items():
    s = fn().clean()
    s = s.val() if len(s.vals()) == 1 else cq.Compound.makeCompound(s.vals())
    shell_solids[name] = s
    shell.children.append(Leaf(name, s, col))
    LABELS[name] = label

parts_root = Node("bought_parts", [groups[g] for g, _ in GROUPS])
full = Node("dimer_2_2", [shell, parts_root])

# what each piece is attached to, for the insertion check: (moving item, direction, distance, fixed items)
INSERTION = [
    ("battery", (0, 0, 1), 12, ["shell_2_2_base"]),
    ("motor_left", (0, 0, 1), 20, ["shell_2_2_base"]),
    ("motor_right", (0, 0, 1), 20, ["shell_2_2_base"]),
    ("nut_idler_0", (0, 1, 0), 6, ["shell_2_2_base"]),
    ("nut_idler_1", (0, -1, 0), 6, ["shell_2_2_base"]),
    ("shell_2_2_motor_bar_left", (0, 0, 1), 15, ["shell_2_2_base", "motor_left"]),
    ("shell_2_2_motor_bar_right", (0, 0, 1), 15, ["shell_2_2_base", "motor_right"]),
    ("power_board", (0, 0, 1), 30, ["shell_2_2_base", "shell_2_2_motor_bar_left", "motor_left", "battery"]),
    ("shell_2_2_bay_shell", (0, 0, 1), 40, ["shell_2_2_base", "power_board", "shell_2_2_motor_bar_left", "shell_2_2_motor_bar_right"]),
    ("servo_tilt", (0, 0, 1), 20, ["shell_2_2_bay_shell", "power_board"]),
    ("shell_2_2_bay_lid", (0, 0, 1), 20, ["shell_2_2_bay_shell", "servo_tilt"]),
    ("speaker", (0, -1, 0), 8, ["shell_2_2_head_body"]),
    ("speaker_amplifier", ((0, 0, 1, 5), (1, 0, 0, 30)), 35, ["shell_2_2_head_body", "speaker"]),
    ("brain_camera", (1, 0, 0), 20, ["shell_2_2_head_body", "speaker_amplifier"]),
    ("face_display", (-1, 0, 0), 12, ["shell_2_2_head_face"]),
    ("shell_2_2_display_bracket_left", (-1, 0, 0), 10, ["shell_2_2_head_face", "face_display"]),
    ("shell_2_2_display_bracket_right", (-1, 0, 0), 10, ["shell_2_2_head_face", "face_display", "plug_display"]),
    ("shell_2_2_head_face", (1, 0, 0), 25, ["shell_2_2_head_body", "brain_camera", "speaker_amplifier", "speaker"]),
    ("shell_2_2_head_arm_left", (0, 1, 0), 15, ["shell_2_2_head_body", "shell_2_2_bay_shell"]),
    ("shell_2_2_head_arm_right", (0, -1, 0), 15, ["shell_2_2_head_body", "shell_2_2_bay_shell"]),
    ("shell_2_2_shovel", (1, 0, 0), 15, ["shell_2_2_base", "track_left", "track_right"]),
    ("edge_sensor_left", (0, 0, 1), 15, ["shell_2_2_shovel"]),
    ("edge_sensor_right", (0, 0, 1), 15, ["shell_2_2_shovel"]),
    ("shell_2_2_sensor_hood", (0, 0, 1), 15, ["shell_2_2_shovel", "edge_sensor_left", "edge_sensor_right"]),
]

if __name__ == "__main__":
    if not TILT:
        write_step(full, os.path.join(OUT, "dimer_2_2_full_assembly.step"))
        write_step(Node("dimer_2_2_parts_only", [groups[g] for g, _ in GROUPS]), os.path.join(OUT, "dimer_2_2_parts_only.step"))
        write_step(shell, os.path.join(OUT, "dimer_2_2_shell_only.step"))
        for name, s in shell_solids.items():
            write_step(Node(name, [Leaf(name, s, SHELL[name][1])]), os.path.join(OUT, "shell", name + ".step"))
        for f in sorted(os.listdir(OUT)):
            if f.endswith(".step"): print("%-36s %6.0f kB" % (f, os.path.getsize(os.path.join(OUT, f)) / 1024))
    for name, s in shell_solids.items():
        b = s.BoundingBox(); print("%-32s %s %5.1f x %5.1f x %5.1f mm  %.1f cm3" % (name, "valid" if s.isValid() else "INVALID", b.xlen, b.ylen, b.zlen, s.Volume() / 1000))
    print("screws:", SCREW_COUNT)

    bodies = dict(shell_solids)
    for g in groups.values():
        for ch in g.children:
            bodies[ch.name] = cq.Compound.makeCompound([s for _, s, _, _ in flatten(ch)])

    def overlap(A, B):
        ba, bb = A.BoundingBox(), B.BoundingBox()
        if ba.xmin > bb.xmax or bb.xmin > ba.xmax or ba.ymin > bb.ymax or bb.ymin > ba.ymax or ba.zmin > bb.zmax or bb.zmin > ba.zmax: return 0, None
        try: i = A.intersect(B); return i.Volume(), i
        except Exception: return 0, None

    if not os.environ.get("DIMER_NO_CHECK"):
        allowed = {("track_left", "motor_left"), ("track_right", "motor_right"), ("screw_idler_left", "track_left"), ("screw_idler_right", "track_right"),
                   ("screw_board", "power_board"), ("plug_battery", "battery_lead"), ("servo_horn", "screw_horn_0"), ("servo_horn", "screw_horn_1"), ("servo_tilt", "servo_horn")}
        allowed |= {(k, v) for k, v in WIRING_HOST.items()}
        names = list(bodies); bad = 0
        for i in range(len(names)):
            for j in range(i + 1, len(names)):
                a, b = names[i], names[j]
                if (a, b) in allowed or (b, a) in allowed: continue
                if any(n.startswith(("screw", "nut")) for n in (a, b)) and any(n.startswith(("shell", "screw", "nut")) for n in (a, b)): continue
                vol, inter = overlap(bodies[a], bodies[b])
                if vol > 0.2:
                    bad += 1; bx = inter.BoundingBox()
                    print("CLASH %s x %s: %.1f mm3 at x %.1f..%.1f y %.1f..%.1f z %.1f..%.1f" % (a, b, vol, bx.xmin, bx.xmax, bx.ymin, bx.ymax, bx.zmin, bx.zmax))
        print("clashes over 0.2 mm3:", bad)

        # insertion check: slide each piece out along its assembly direction and look for anything in the way
        blocked = 0
        if not TILT:
            for item, d, dist, fixed in INSERTION:
                fx = cq.Compound.makeCompound([bodies[f] for f in fixed])
                worst, where = 0, ""
                base_vol, _ = overlap(bodies[item], fx)              # intended contact (screws, press fits) at the start is not a block
                segs = d if isinstance(d[0], tuple) else [d + (dist,)]   # a path: one or more (dx, dy, dz, length) legs
                steps, at = [], [0.0, 0.0, 0.0]
                for sx, sy, sz, ln in segs:
                    for k in range(2, int(ln) + 1, 2):
                        steps.append((k, (at[0] + sx * k, at[1] + sy * k, at[2] + sz * k)))
                    at = [at[0] + sx * ln, at[1] + sy * ln, at[2] + sz * ln]
                for n, (k, (mx, my, mz)) in enumerate(steps):
                    k = 2 * (n + 1)
                    moved = bodies[item].moved(T(mx, my, mz))
                    vol, inter = overlap(moved, fx)
                    if vol - base_vol > worst:
                        worst = vol - base_vol; bx = inter.BoundingBox()
                        hit = [f for f in fixed if overlap(moved, bodies[f])[0] > 0.3]
                        where = " at %d mm, %s, x %.1f..%.1f y %.1f..%.1f z %.1f..%.1f" % (k, "+".join(hit), bx.xmin, bx.xmax, bx.ymin, bx.ymax, bx.zmin, bx.zmax)
                ok = worst < 0.5
                blocked += 0 if ok else 1
                print("%-30s out along %-11s %3d mm: %s" % (item, "up, then forward" if isinstance(d[0], tuple) else d, dist, "clear" if ok else "BLOCKED (%.1f mm3%s)" % (worst, where)))
            print("insertion paths blocked:", blocked)
