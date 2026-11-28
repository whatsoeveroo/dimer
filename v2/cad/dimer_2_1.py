"""Dimer 2.1: the 2.0 layout made buildable (CadQuery).

    python v2/cad/dimer_2_1.py            STEP files into v2/cad/step/2_1/, clash check, insertion check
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
OUT = tempfile.mkdtemp() if TILT else os.path.join(HERE, "step", "2_1")
os.makedirs(os.path.join(OUT, "shell"), exist_ok=True)

# ---------------- parameters ----------------
TUB_L, TUB_W_IN, WALL = 78.0, 34.0, 2.0
TUB_W = TUB_W_IN + 2 * WALL                    # 38
XI = TUB_L / 2 - WALL                          # 37
FLOOR_Z, FLOOR_T = 3.0, 1.5
FLOOR_TOP = FLOOR_Z + FLOOR_T
AXLE_Z, WHEELBASE = 19.5, 48.0                 # Pololu 22T
TRACK_W, TRACK_GAP = 14.6, 1.0
TRACK_IN = TUB_W / 2 + TRACK_GAP
TRACK_Y = TRACK_IN + TRACK_W / 2               # 27.3
TRACK_TOP = 2 * AXLE_Z                         # 39
GEARBOX_Y = TUB_W / 2 - 1.0                    # gearbox front face, 1 mm into the wall
MOTORS = ((-WHEELBASE / 2, 1), (WHEELBASE / 2, -1))
SPLIT_Z = 27.0                                 # base / bay shell parting line = power board underside
DECK_Z = SPLIT_Z
STEP_TOP = SPLIT_Z                             # the step plate lies on the base's front walls
XS = 8.0                                       # riser: 4.5 mm gap in front of the board for wires going up
BAY_TOP = 53.0
LID_T = 2.0
CAP_Z = AXLE_Z + 5.1                           # motor caps: from just above the gearbox (24.5) to the parting line
BOARD_X0, BOARD_Y0 = -36.0, 16.5
PX, PZ = -6.5, TRACK_TOP + 7.5                 # head tilt axis (same as 2.0)
HEAD_W, HEAD_L = 38.0, 38.0
HEAD_Z = STEP_TOP + LID_T + 2.0                # 31
HEAD_X0 = XS + WALL + 5.5                      # 15.5
HEAD_X1 = HEAD_X0 + HEAD_L                     # 53.5
FACE_T = 2.0
LCD_Z = HEAD_Z + 4.0 + 12.0                    # display bottom edge sits on the face's tab, 4 mm above the head floor
CAM_Z = LCD_Z + 18.0
HEAD_H = CAM_Z + 9.5 + 2.0 - HEAD_Z
HEAD_TOP = HEAD_Z + HEAD_H
SPK_X, SPK_Z = HEAD_X0 + 13.0, HEAD_Z + 14.5
AMP_X, AMP_Y, AMP_Z = HEAD_X0 + 11.2, -HEAD_W / 2 + 12.5, HEAD_Z + 3.4   # amplifier turned 180 deg: header toward the middle
EDGE_X, EDGE_Y, EDGE_Z = HEAD_X1 + 8.5, TRACK_Y, 10.0   # sensor plugs stand in front of the head, clear of it at every tilt
BLADE_X, BLADE_H = EDGE_X + 7.8, 15.0
BLADE_W = 2 * (TRACK_Y + TRACK_W / 2) + 1.0
ARM_L_Y = TUB_W_IN / 2 - 2.5 + 14.6 + 0.1
IDLER_HUB = TRACK_IN + 4.45
PLUG_L = 14.0                                  # Dupont housing length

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
def pilot(x, y, ztop, depth=8): return zcyl(1.6, depth + 1, x, y, ztop - depth)          # M2 self-tapping pilot, from the top
def clear_z(x, y, z0, z1, cb=None):
    """M2 clearance hole from z0 to z1, with an optional counterbore (head pocket) from the top surface down to cb"""
    s = zcyl(2.3, z1 - z0 + 2, x, y, z0 - 1)
    if cb is not None: s = s.union(zcyl(4.2, z1 - cb + 1, x, y, cb))
    return s

STEP_SCREWS = [(11.5, 16.0), (11.5, -16.0), (34.8, 10.0), (34.8, -10.0)]   # front pair in the front wall, clear of the right motor cap
REAR_TAB = (-40.75, -12.0)
LID_SCREWS = [(-34.5, 14.5), (-34.5, -14.5), (5.5, -14.5)]
CAP_SCREW_DX, CAP_SCREW_Y = 8.3, 16.3
FACE_TOP_SCREWS = [(12.5, HEAD_TOP - 4.5), (-12.5, HEAD_TOP - 4.5)]
FACE_BOT_SCREWS = [(HEAD_X1 - 5.5, 3.5), (HEAD_X1 - 5.5, -3.5)]
CLIP_SCREWS = [(14.6, LCD_Z + 13.6), (-15.6, LCD_Z + 13.6)]
ARM_SCREWS = [(HEAD_X0 + 4.5, PZ + 3.0), (HEAD_X0 + 4.5, PZ - 3.0)]
HOOD_SCREWS = [(EDGE_X - 8.8, 3.0), (EDGE_X - 8.8, -3.0)]


# ======================= base =======================
def base():
    outer = soft(box(TUB_L, TUB_W, SPLIT_Z - FLOOR_Z, z0=FLOOR_Z), "|Z", 4.0)
    outer = soft(outer, "<Z", 1.2)
    b = outer.cut(soft(box(TUB_L - 2 * WALL, TUB_W_IN, 40, z0=FLOOR_TOP), "|Z", 2.0))
    for mx, sy in MOTORS:
        wall_in = sy * TUB_W_IN / 2
        # motor drops in from above: gearbox pocket and shaft slot open at the top
        b = b.cut(xbox(mx - 6.2, mx + 6.2, wall_in - sy * 0.5, sy * GEARBOX_Y, AXLE_Z - 5.2, SPLIT_Z + 1))
        b = b.cut(ycyl(3.6, WALL + 2, mx, AXLE_Z, min(sy * 16, sy * 20))).cut(xbox(mx - 1.8, mx + 1.8, sy * 16, sy * 20, AXLE_Z, SPLIT_Z + 1))
        b = b.cut(ycyl(4.8, 1.2, mx, AXLE_Z, min(sy * GEARBOX_Y, sy * (GEARBOX_Y + 1.2)))).cut(xbox(mx - 2.4, mx + 2.4, sy * GEARBOX_Y, sy * (GEARBOX_Y + 1.2), AXLE_Z, SPLIT_Z + 1))   # shaft bushing
        # saddle under the can, clear of the battery (|x| < 20.5)
        sx = 1 if mx > 0 else -1
        ys = sorted((sy * GEARBOX_Y, sy * 4.0))
        b = b.union(xbox(sx * 20.8, sx * 30.0, ys[0], ys[1], FLOOR_TOP - 0.1, AXLE_Z - 5.0))
        # two pads for the motor cap screws, on the wall either side of the gearbox
        for dx in (-CAP_SCREW_DX, CAP_SCREW_DX):
            pad = xbox(mx + dx - 2.0, mx + dx + 2.0, sy * 15.2, wall_in + sy * 0.1, AXLE_Z - 5.0, CAP_Z)   # stops at |y| 15.2, clear of the 30 mm battery
            b = b.union(pad).cut(pilot(mx + dx, sy * CAP_SCREW_Y, CAP_Z, 7))
        # idler on the other wall: spacer boss outside, M3 hole, nut trap inside
        iy_in = -sy * TUB_W_IN / 2
        boss = ycyl(7.0, IDLER_HUB - 0.3 - TUB_W / 2 + 0.5, mx, AXLE_Z, TUB_W / 2 - 0.5)
        if sy > 0: boss = boss.mirror("XZ")
        b = b.union(boss).union(xbox(mx - 4.0, mx + 4.0, iy_in, iy_in + sy * 3.0, AXLE_Z - 4.5, AXLE_Z + 4.5))
        ya, yb = -sy * 13.0, -sy * (IDLER_HUB + 1.0)
        b = b.cut(ycyl(3.2, abs(yb - ya), mx, AXLE_Z, min(ya, yb)))
        b = b.cut(cq.Workplane("XZ").polygon(6, 6.4).extrude(2.6).translate((mx, max(iy_in + sy * 0.3, iy_in + sy * 2.9), AXLE_Z)))
        # nut trap is open at the top, so the nut drops in
        b = b.cut(xbox(mx - 3.2, mx + 3.2, min(iy_in + sy * 0.3, iy_in + sy * 2.9), max(iy_in + sy * 0.3, iy_in + sy * 2.9), AXLE_Z, AXLE_Z + 5.0))
    # board ledges on both side walls (the left motor cap carries the board over its own length)
    for sy in (-1, 1):
        led = xbox(-XI + 0.5, XS - 1.5, sy * (TUB_W_IN / 2 - 1.5), sy * TUB_W_IN / 2, SPLIT_Z - 1.2, SPLIT_Z)
        if sy > 0: led = led.cut(xbox(MOTORS[0][0] - 11, MOTORS[0][0] + 11, 10, 20, 20, 30))
        b = b.union(led)
    # board screw pillar (rear right), M2 x 6
    b = b.union(xbox(HOLE_X - 2.2, HOLE_X + 2.6, -TUB_W_IN / 2 - 0.5, HOLE_Y + 2.2, FLOOR_TOP - 0.1, DECK_Z).cut(pilot(HOLE_X, HOLE_Y, DECK_Z, 8)))
    # pads for the bay shell's step-plate screws, and the rear tab
    for x, y in STEP_SCREWS:
        sy = 1 if y > 0 else -1
        if x < 20: pad = xbox(x - 2.0, x + 1.8, sy * 15.2, sy * TUB_W_IN / 2 + sy * 0.1, SPLIT_Z - 9, SPLIT_Z)
        else: pad = xbox(x - 2.4, XI + 0.1, y - 2.4, y + 2.4, SPLIT_Z - 8, SPLIT_Z)
        b = b.union(pad).cut(pilot(x, y, SPLIT_Z, 8))
    rx, ry = REAR_TAB
    b = b.union(soft(xbox(-TUB_L / 2 - 3.5, -TUB_L / 2 + 0.1, ry - 2.6, ry + 2.6, SPLIT_Z - 6, SPLIT_Z), "|Z", 1.0)).cut(pilot(rx, ry, SPLIT_Z, 6))
    # front wall: bosses for the shovel screws, slot for the edge-sensor wires
    for y in (-5, 5):
        b = b.union(xbox(XI - 3.0, XI + 0.1, y - 2.6, y + 2.6, 9.0, 15.0)).cut(xcyl(1.6, 7, y, 12, XI - 4.5))
    b = b.cut(soft(xbox(XI - 1, XI + WALL + 1, -6, 6, 17.0, 23.5), "|X", 1.5))
    # rear wall: lower part of the USB-C opening
    ux, uy = board_to_robot(*USB_C_XY)
    b = b.cut(soft(box(WALL + 2, 12.5, 7.0, cx=-XI - WALL / 2, cy=uy, z0=DECK_Z + 1.6 + 1.63 - 3.5), "|X", 2.0))
    # floor: strap slots and a push-out window under the battery
    for x in (-12, 12):
        b = b.cut(box(2, 24, FLOOR_T + 2, cx=x, z0=FLOOR_Z - 1))
    b = b.cut(soft(box(14, 14, FLOOR_T + 2, cx=0, z0=FLOOR_Z - 1), "|Z", 3))
    return b


def motor_cap(mx, sy):
    """clamp over one gearbox: plate on the cap pads, a tongue into the gearbox pocket and one into the shaft slot"""
    wall_in = sy * TUB_W_IN / 2
    y_in = sy * 15.25
    c = xbox(mx - CAP_SCREW_DX - 2.2, mx + CAP_SCREW_DX + 2.2, y_in, wall_in, CAP_Z, SPLIT_Z)
    c = c.union(xbox(mx - 6.1, mx + 6.1, wall_in, sy * GEARBOX_Y, CAP_Z, SPLIT_Z))                       # fills the pocket above the gearbox
    c = c.union(xbox(mx - 1.7, mx + 1.7, sy * GEARBOX_Y, sy * (TUB_W / 2 - 0.05), AXLE_Z + 1.55, SPLIT_Z).cut(ycyl(3.4, 5, mx, AXLE_Z, min(sy * 16, sy * 21))))
    c = c.cut(ycyl(4.8, 1.2, mx, AXLE_Z, min(sy * GEARBOX_Y, sy * (GEARBOX_Y + 1.2))))
    for dx in (-CAP_SCREW_DX, CAP_SCREW_DX):
        c = c.cut(clear_z(mx + dx, sy * CAP_SCREW_Y, CAP_Z, SPLIT_Z, cb=SPLIT_Z - 1.45))
    return soft(c, "|Z", 0.6)


# ======================= bay shell =======================
def bay_shell():
    bay = soft(xbox(-TUB_L / 2, XS + WALL, -TUB_W / 2, TUB_W / 2, SPLIT_Z, BAY_TOP), "|Z", 4.0)
    step = soft(xbox(XS, TUB_L / 2, -TUB_W / 2, TUB_W / 2, SPLIT_Z, SPLIT_Z + LID_T), "|Z", 4.0)
    s = bay.union(step).cut(soft(xbox(-XI, XS, -TUB_W_IN / 2, TUB_W_IN / 2, SPLIT_Z - 1, BAY_TOP + 1), "|Z", 2.0))
    # tilt servo: notch for its gear tower (open at the top, the lid closes it), M2 pilots for its ears
    s = s.cut(box(23.4, WALL + 2, BAY_TOP - (PZ - 6.4) + 1, cx=PX - 5.9, cy=TUB_W / 2 - WALL / 2, z0=PZ - 6.4))
    for ex in (-13.75, 13.75):
        s = s.cut(ycyl(1.6, WALL + 2, PX - 5.9 + ex, PZ, TUB_W_IN / 2 - 1))
    s = s.union(ycyl(9, 6.6, PX, PZ, -TUB_W / 2 - 6.3).cut(ycyl(2.5, 12, PX, PZ, -TUB_W / 2 - 8)))       # right pivot boss
    # rear wall: USB-C opening (upper part), switch slot open at the bottom so the shell drops over the lever,
    # a window for the two charge lights
    ux, uy = board_to_robot(*USB_C_XY); sx_, sy_ = board_to_robot(*SWITCH_XY)
    s = s.cut(soft(box(WALL + 2, 12.5, 7.0, cx=-XI - WALL / 2, cy=uy, z0=DECK_Z + 1.6 + 1.63 - 3.5), "|X", 2.0))
    s = s.cut(xbox(-XI - WALL - 1, -XI - 1.0, sy_ - 5.5, sy_ + 5.5, SPLIT_Z - 1, DECK_Z + 6))
    s = s.cut(xbox(-XI - WALL - 1, -XI + 1, sy_ - 3.25, sy_ + 3.25, SPLIT_Z - 1, DECK_Z + 1.6 + 3.2))
    s = s.cut(soft(xbox(-XI - WALL - 1, -XI + 1, 14.2, 16.6 + 0.2, DECK_Z + 2.0, DECK_Z + 4.5), "|X", 0.8))
    # riser: head cable slot; lips that hold the board's front edge down
    s = s.cut(soft(box(WALL + 2, 16, 9, cx=XS + WALL / 2, z0=STEP_TOP + LID_T + 3), "|X", 2))
    for y0, y1 in ((-15.0, -3.0), (11.5, 15.5)):
        s = s.union(xbox(3.0, XS + 0.1, y0, y1, DECK_Z + 1.6 + 0.05, DECK_Z + 1.6 + 1.6))
    # rear tab and step-plate screws into the base
    rx, ry = REAR_TAB
    s = s.union(soft(xbox(-TUB_L / 2 - 3.5, -TUB_L / 2 + 0.1, ry - 2.6, ry + 2.6, SPLIT_Z, SPLIT_Z + 5), "|Z", 1.0)).cut(clear_z(rx, ry, SPLIT_Z, SPLIT_Z + 5))
    for x, y in STEP_SCREWS:
        s = s.cut(clear_z(x, y, SPLIT_Z, SPLIT_Z + LID_T, cb=SPLIT_Z + LID_T - 1.0))
    # bosses under the lid screws
    for x, y in LID_SCREWS:
        sx = 1 if x > -10 else -1; sy = 1 if y > 0 else -1
        xa = XS if sx > 0 else -XI
        bx = xbox(xa - sx * 4.6, xa + sx * 0.1, y - sy * 2.5, sy * TUB_W_IN / 2 + sy * 0.1, BAY_TOP - 8, BAY_TOP)
        s = s.union(bx).cut(pilot(x, y, BAY_TOP, 7))
    return s


def bay_lid():
    lid = soft(xbox(-TUB_L / 2, XS + WALL, -TUB_W / 2, TUB_W / 2, BAY_TOP, BAY_TOP + LID_T + 1.0), "|Z", 4.0)
    lid = soft(lid, ">Z", 1.5)
    for x, y in LID_SCREWS:
        lid = lid.cut(clear_z(x, y, BAY_TOP, BAY_TOP + LID_T + 1, cb=BAY_TOP + LID_T + 1 - 1.5))
    for gx in range(5):                                                       # vents over the boost converter
        lid = lid.cut(soft(box(1.6, 12, LID_T + 4, cx=-26 + 3.2 * gx, cy=-6, z0=BAY_TOP - 1), "|Z", 0.7))
    lid = lid.union(xbox(PX - 5.9 - 11.0, PX - 5.9 + 11.0, TUB_W_IN / 2 + 0.2, TUB_W / 2 - 0.2, BAY_TOP - 0.6, BAY_TOP))   # key that closes the servo notch
    return lid


# ======================= head =======================
def head_body():
    hx = (HEAD_X0 + HEAD_X1 - FACE_T) / 2
    shell = soft(box(HEAD_L - FACE_T, HEAD_W, HEAD_H, cx=hx, z0=HEAD_Z), "|X", 6.0)
    shell = soft(shell, "<X", 2.5)
    h = shell.cut(soft(xbox(HEAD_X0 + 2, HEAD_X1, -HEAD_W / 2 + 2, HEAD_W / 2 - 2, HEAD_Z + 2, HEAD_TOP - 2), "|X", 3.0))
    # speaker grille and cup in the left cheek
    for gx in (-6, -3, 0, 3, 6):
        for gz in (-6, -3, 0, 3, 6):
            if abs(gx) + abs(gz) <= 9:
                h = h.cut(ycyl(1.6, 6, SPK_X + gx, SPK_Z + gz, HEAD_W / 2 - 4))
    h = h.union(ycyl(22.4, 1.6, SPK_X, SPK_Z, HEAD_W / 2 - 2 - 1.6).cut(ycyl(20.5, 3, SPK_X, SPK_Z, HEAD_W / 2 - 4)))
    # amplifier posts (board turned 180 degrees: its holes are at -x/+x, toward -y)
    for sx in (-6.4, 6.4):
        h = h.union(zcyl(4.0, AMP_Z - HEAD_Z - 1.9, AMP_X + sx, AMP_Y - 6.4, HEAD_Z + 1.9)).cut(pilot(AMP_X + sx, AMP_Y - 6.4, AMP_Z, 3))
    # XIAO shelf on two posts (the stack sits on it on a strip of VHB tape; the camera sleeve on the face holds the front)
    sz = CAM_Z - 8.9
    h = h.union(xbox(HEAD_X1 - 13.6, HEAD_X1 - 7.8, -10, 10, sz - 2.5, sz))
    h = h.union(xbox(HEAD_X1 - 13.6, HEAD_X1 - 8.5, 9.9, HEAD_W / 2 - 1.9, sz - 2.5, sz))           # arm to the left wall
    h = h.union(xbox(HEAD_X1 - 12.5, HEAD_X1 - 9.5, 4.0, 7.0, HEAD_Z + 1.9, sz - 2.4))             # one post, beside the amplifier's way in
    # roof bosses for the face's top screws, floor holes for its bottom screws
    for y, z in FACE_TOP_SCREWS:
        sy = 1 if y > 0 else -1
        h = h.union(xbox(HEAD_X1 - 8.0, HEAD_X1 - FACE_T, sy * 11.0, sy * 15.0, z - 2.6, HEAD_TOP - 1.9)).cut(xcyl(1.6, 8, y, z, HEAD_X1 - 9))
    for x, y in FACE_BOT_SCREWS:
        h = h.cut(clear_z(x, y, HEAD_Z, HEAD_Z + 2.0)).cut(zcyl(4.2, 1.4, x, y, HEAD_Z - 0.1))
    # right side: pads behind the screws that hold the separate right arm
    for x, z in ARM_SCREWS:
        h = h.cut(ycyl(1.6, 8, x, z, -HEAD_W / 2 - 1))
    h = h.union(xbox(HEAD_X0 + 2.0, HEAD_X0 + 7.0, -HEAD_W / 2 + 2 - 0.1, -HEAD_W / 2 + 4.6, PZ - 5.5, PZ + 5.5))
    for x, z in ARM_SCREWS:
        h = h.cut(ycyl(1.6, 8, x, z, -HEAD_W / 2 - 1))
    # left arm, screwed to the servo horn (two M2 through the horn holes)
    y0 = ARM_L_Y
    arm = ycyl(11, 3, PX, PZ, y0).union(xbox(PX, HEAD_X0 + 8, y0, y0 + 3, PZ - 5, PZ + 5))
    web = xbox(HEAD_X0 + 1, HEAD_X0 + 8, HEAD_W / 2 - 1, y0 + 3, PZ - 5, PZ + 5)
    h = h.union(arm).union(web).cut(ycyl(4.2, 5, PX, PZ, y0 - 1))
    for hx_ in (6.5, 10.5):
        h = h.cut(ycyl(1.6, 5, PX + hx_, PZ, y0 - 1))
    # back: cable entry at the bottom, vents behind the XIAO
    h = h.cut(soft(xbox(HEAD_X0 - 1, HEAD_X0 + 3, -6, 6, HEAD_Z - 1, HEAD_Z + 7), "|X", 2.0))
    for k in range(4):
        h = h.cut(soft(xbox(HEAD_X0 - 1, HEAD_X0 + 3, -7 + 4.7 * k - 0.8, -7 + 4.7 * k + 0.8, CAM_Z - 6, CAM_Z + 6), "|X", 0.7))
    return h


def head_face():
    f = soft(xbox(HEAD_X1 - FACE_T, HEAD_X1, -HEAD_W / 2, HEAD_W / 2, HEAD_Z, HEAD_TOP), "|X", 6.0)
    f = soft(f, ">X", 1.8)
    f = f.cut(soft(box(6, 23, 12, cx=HEAD_X1 - 1, cy=0.5, z0=LCD_Z - 6), "|X", 1.0))      # display window (display mounted upside down)
    f = f.cut(xcyl(8.0, 6, 0, CAM_Z, HEAD_X1 - 4))                                   # camera window
    f = f.cut(xcyl(1.5, 6, 7.75, CAM_Z, HEAD_X1 - 4))                                # microphone hole
    # camera sleeve: holds the front of the XIAO stack by the camera's square holder
    sl = xbox(HEAD_X1 - 6.4, HEAD_X1 - FACE_T + 0.1, -5.65, 5.65, CAM_Z - 5.65, CAM_Z + 5.65).cut(xbox(HEAD_X1 - 7, HEAD_X1, -4.45, 4.45, CAM_Z - 4.45, CAM_Z + 4.45))
    f = f.union(sl)
    # tab under the display, bosses for the two display clips
    f = f.union(xbox(HEAD_X1 - 9.0, HEAD_X1 - FACE_T + 0.1, -6.0, 6.0, HEAD_Z + 2.05, LCD_Z - 12.0))
    for x, y in FACE_BOT_SCREWS:
        f = f.cut(pilot(x, y, LCD_Z - 12.0 - 0.0, 2.0).translate((0, 0, 0)))
    for y, z in CLIP_SCREWS:
        sy = 1 if y > 0 else -1
        f = f.union(xbox(HEAD_X1 - 6.6, HEAD_X1 - FACE_T + 0.1, sy * 12.2 if sy > 0 else -16.9, sy * 16.9 if sy > 0 else -14.3, LCD_Z + 12.2, LCD_Z + 15.2)).cut(xcyl(1.6, 6, y, z, HEAD_X1 - 7))
    for y, z in FACE_TOP_SCREWS:
        f = f.cut(xcyl(2.3, 4, y, z, HEAD_X1 - 3)).cut(cq.Workplane("YZ").circle(2.0).workplane(offset=1.2).circle(1.15).loft().translate((HEAD_X1 - 1.2, y, z)).mirror("YZ", (HEAD_X1 - 0.0, 0, 0)))
    return f


def display_clip(sy):
    y0, y1 = (12.2, 16.9) if sy > 0 else (-16.9, -14.3)
    y = CLIP_SCREWS[0][0] if sy > 0 else CLIP_SCREWS[1][0]
    c = xbox(HEAD_X1 - 8.2, HEAD_X1 - 6.65, y0, y1, LCD_Z + 8.0, LCD_Z + 15.2)
    return soft(c, "|X", 0.5).cut(xcyl(2.3, 4, y, CLIP_SCREWS[0][1], HEAD_X1 - 9))


def head_arm_right():
    y0 = -28.6
    a = ycyl(11, 3, PX, PZ, y0).union(xbox(PX, HEAD_X0 + 8, y0, y0 + 3, PZ - 5, PZ + 5))
    a = a.union(xbox(HEAD_X0 + 1, HEAD_X0 + 8, y0, -HEAD_W / 2, PZ - 5, PZ + 5))
    a = a.cut(ycyl(3.2, 5, PX, PZ, y0 - 1))
    for x, z in ARM_SCREWS:
        a = a.cut(ycyl(2.3, 12, x, z, y0 - 1)).cut(ycyl(4.2, 1.5, x, z, y0 - 0.1))
    return soft(a, "|Y", 0.8)


# ======================= front =======================
def shovel():
    x0 = TUB_L / 2
    flange = soft(box(2, 30, 9.5, cx=x0 + 1, cy=-2, z0=7.0), "|X", 1.5)
    for y in (-5, 5):
        flange = flange.cut(xcyl(2.3, 4, y, 12, x0 - 1))
    shelf = xbox(x0 + 2, BLADE_X, -TUB_W / 2, TUB_W / 2, 7.5, 10).union(xbox(EDGE_X - 8.5, BLADE_X, -BLADE_W / 2, BLADE_W / 2, 7.5, 10))
    shelf = soft(shelf, "|Z", 1.0)
    for sy in (-1, 1):
        shelf = shelf.cut(box(12, 8, 6, cx=EDGE_X, cy=sy * EDGE_Y, z0=6))
        shelf = shelf.cut(zcyl(3.3, 6, EDGE_X, sy * (EDGE_Y - 10), 6))
    shelf = shelf.cut(box(12, 8, 6, cx=EDGE_X, cy=0, z0=6))
    for x, y in HOOD_SCREWS:
        shelf = shelf.cut(pilot(x, y, 10.0, 2.6))
    blade = (cq.Workplane("XZ").polyline([(BLADE_X, 2), (BLADE_X + 7, 1), (BLADE_X + 8, 1), (BLADE_X + 1.5, 2 + BLADE_H), (BLADE_X, 2 + BLADE_H)]).close()
             .extrude(-BLADE_W).translate((0, -BLADE_W / 2, 0)))
    return flange.union(shelf).union(soft(blade, "|X", 1.0))


def sensor_hood():
    z0, z1 = EDGE_Z + 1.6 + 0.05, EDGE_Z + 1.6 + 2.5 + PLUG_L + 4.0 + 1.6
    outer = xbox(EDGE_X - 7.3, EDGE_X + 7.0, -4.5, 4.5, z0, z1)
    h = outer.cut(xbox(EDGE_X - 5.8, EDGE_X + 5.8, -3.3, 3.3, z0 - 1, z1 - 1.2))
    h = h.cut(xbox(EDGE_X - 8, EDGE_X - 5, -3.3, 3.3, 16.0, z1 - 1.2))                   # wires leave at the back
    foot = xbox(EDGE_X - 10.8, EDGE_X - 7.2, -4.5, 4.5, 10.0, 15.0)
    h = soft(h.union(foot), "|Z", 0.6)
    for x, y in HOOD_SCREWS:
        h = h.cut(clear_z(x, y, 10.0, 15.0, cb=12.0))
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
LOC_BRAIN = HEAD_TILT * T(HEAD_X1 - 2.2, 0, CAM_Z)
LOC_AMP = HEAD_TILT * T(AMP_X, AMP_Y, AMP_Z) * R(RZ, 180)
LOC_EDGE = {"left": T(EDGE_X, EDGE_Y, EDGE_Z), "right": T(EDGE_X, -EDGE_Y, EDGE_Z) * R(RZ, 180)}

put("drive", "track_left", P.pololu_track_22t(), T(MOTORS[0][0], TRACK_Y, AXLE_Z) * R(RX, 90), "Pololu 22T track, left (driven at the rear)")
put("drive", "track_right", P.pololu_track_22t(), T(MOTORS[1][0], -TRACK_Y, AXLE_Z) * R(RZ, 180) * R(RX, 90), "Pololu 22T track, right (driven at the front)")
put("drive", "motor_left", P.motor_ga12_n20(), T(MOTORS[0][0], GEARBOX_Y, AXLE_Z), "GA12-N20 motor, left (rear)")
put("drive", "motor_right", P.motor_ga12_n20(), T(MOTORS[1][0], -GEARBOX_Y, AXLE_Z) * R(RZ, 180), "GA12-N20 motor, right (front)")
put("power", "battery", P.lipo_803040(leads=False), T(0, 0, FLOOR_TOP), "LiPo 803040, 1000 mAh")
put("power", "power_board", P.power_board(), T(BOARD_X0, BOARD_Y0, DECK_Z), "Power board (KiCad 3D)")
put("head_tilt", "servo_tilt", P.servo_sg90(horn="single", lead=26.0), T(PX, TUB_W_IN / 2 - 2.5, PZ) * R(RX, -90), "SG90 tilt servo")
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
    for j, dx in enumerate((-CAP_SCREW_DX, CAP_SCREW_DX)):
        sc(M2, 8, (mx + dx, sy * CAP_SCREW_Y, SPLIT_Z - 1.45), "-z", "screw_motor_cap_%d%d" % (i, j))
    nut("nut_idler_%d" % i, T(mx, -sy * (TUB_W_IN / 2 - 0.2), AXLE_Z) * (R(RZ, 180) if sy > 0 else L()))
sc(M3, 20, (MOTORS[1][0], TRACK_Y + TRACK_W / 2 - 1.8, AXLE_Z), "-y", "screw_idler_left")
sc(M3, 20, (MOTORS[0][0], -(TRACK_Y + TRACK_W / 2 - 1.8), AXLE_Z), "+y", "screw_idler_right")
sc(M2, 6, (HOLE_X, HOLE_Y, DECK_Z + 1.6), "-z", "screw_board")
for i, (x, y) in enumerate(STEP_SCREWS):
    sc(M2, 8, (x, y, SPLIT_Z + LID_T - 1.0), "-z", "screw_step_%d" % i)
sc(M2, 8, (REAR_TAB[0], REAR_TAB[1], SPLIT_Z + 5), "-z", "screw_rear_tab")
for i, (x, y) in enumerate(LID_SCREWS):
    sc(M2, 8, (x, y, BAY_TOP + LID_T + 1 - 1.5), "-z", "screw_lid_%d" % i)
for i, ex in enumerate((-13.75, 13.75)):
    sc(M2, 6, (PX - 5.9 + ex, TUB_W_IN / 2 - 2.5, PZ), "+y", "screw_servo_ear_%d" % i)
for i, hx in enumerate((6.5, 10.5)):
    sc(M2, 5, (PX + hx, ARM_L_Y + 3, PZ), "-y", "screw_horn_%d" % i, tilt=True)
sc(M3, 10, (PX, -28.6, PZ), "+y", "screw_head_pivot")
for i, (x, z) in enumerate(ARM_SCREWS):
    sc(M2, 12, (x, -28.6 + 1.5, z), "+y", "screw_right_arm_%d" % i, tilt=True)
for i, (y, z) in enumerate(FACE_TOP_SCREWS):
    sc(M2, 6, (HEAD_X1 - 0.2, y, z), "-x", "screw_face_top_%d" % i, tilt=True)
for i, (x, y) in enumerate(FACE_BOT_SCREWS):
    sc(M2, 5, (x, y, HEAD_Z + 1.3), "+z", "screw_face_bottom_%d" % i, tilt=True)
for i, (y, z) in enumerate(CLIP_SCREWS):
    sc(M2, 5, (HEAD_X1 - 8.2, y, z), "+x", "screw_display_clip_%d" % i, tilt=True)
for i, sx in enumerate((-6.4, 6.4)):
    sc(M2, 5, (AMP_X + sx, AMP_Y - 6.4, AMP_Z + 1.6), "-z", "screw_amp_%d" % i, tilt=True)
for i, y in enumerate((-5, 5)):
    sc(M2, 8, (TUB_L / 2 + 2, y, 12), "-x", "screw_shovel_%d" % i)
for i, sy in enumerate((-1, 1)):
    sc(M3, 8, (EDGE_X, sy * (EDGE_Y - 10), EDGE_Z + 1.6), "-z", "screw_edge_sensor_%d" % i)
    nut("nut_edge_sensor_%d" % i, T(EDGE_X, sy * (EDGE_Y - 10), 7.5) * R(RX, 90))
for i, (x, y) in enumerate(HOOD_SCREWS):
    sc(M2, 6, (x, y, 12.0), "-z", "screw_hood_%d" % i)

# ---------------- printed pieces ----------------
def tilted(fn): return lambda: fn().rotate((PX, 0, PZ), (PX, 1, PZ), -TILT)
SHELL = {
    "shell_2_1_base": (base, (0.62, 0.72, 0.74), "Base (floor and lower walls)"),
    "shell_2_1_motor_cap_left": (lambda: motor_cap(*MOTORS[0]), (0.93, 0.62, 0.25), "Motor cap, left"),
    "shell_2_1_motor_cap_right": (lambda: motor_cap(*MOTORS[1]), (0.93, 0.62, 0.25), "Motor cap, right"),
    "shell_2_1_bay_shell": (bay_shell, (0.55, 0.67, 0.71), "Bay shell, riser and step"),
    "shell_2_1_bay_lid": (bay_lid, (0.48, 0.6, 0.64), "Bay lid"),
    "shell_2_1_head_body": (tilted(head_body), (0.74, 0.84, 0.86), "Head body with left arm"),
    "shell_2_1_head_face": (tilted(head_face), (0.9, 0.92, 0.92), "Head face"),
    "shell_2_1_display_clip_left": (tilted(lambda: display_clip(1)), (0.93, 0.62, 0.25), "Display clip, left"),
    "shell_2_1_display_clip_right": (tilted(lambda: display_clip(-1)), (0.93, 0.62, 0.25), "Display clip, right"),
    "shell_2_1_head_arm_right": (tilted(head_arm_right), (0.66, 0.76, 0.78), "Head arm, right"),
    "shell_2_1_shovel": (shovel, (0.85, 0.45, 0.38), "Shovel and sensor shelf"),
    "shell_2_1_sensor_hood": (sensor_hood, (0.93, 0.62, 0.25), "Sensor plug hood"),
}
shell = Node("shell_2_1")
shell_solids = {}
for name, (fn, col, label) in SHELL.items():
    s = fn().clean()
    s = s.val() if len(s.vals()) == 1 else cq.Compound.makeCompound(s.vals())
    shell_solids[name] = s
    shell.children.append(Leaf(name, s, col))
    LABELS[name] = label

parts_root = Node("bought_parts", [groups[g] for g, _ in GROUPS])
full = Node("dimer_2_1", [shell, parts_root])

# what each piece is attached to, for the insertion check: (moving item, direction, distance, fixed items)
INSERTION = [
    ("motor_left", (0, 0, 1), 20, ["shell_2_1_base"]),
    ("motor_right", (0, 0, 1), 20, ["shell_2_1_base"]),
    ("battery", (0, 0, 1), 12, ["shell_2_1_base"]),
    ("shell_2_1_motor_cap_left", (0, 0, 1), 15, ["shell_2_1_base", "motor_left"]),
    ("shell_2_1_motor_cap_right", (0, 0, 1), 15, ["shell_2_1_base", "motor_right"]),
    ("power_board", (0, 0, 1), 30, ["shell_2_1_base", "shell_2_1_motor_cap_left", "motor_left", "battery"]),
    ("shell_2_1_bay_shell", (0, 0, 1), 40, ["shell_2_1_base", "power_board", "shell_2_1_motor_cap_left", "shell_2_1_motor_cap_right"]),
    ("servo_tilt", (0, 0, 1), 20, ["shell_2_1_bay_shell", "power_board"]),
    ("shell_2_1_bay_lid", (0, 0, 1), 20, ["shell_2_1_bay_shell", "servo_tilt"]),
    ("speaker_amplifier", (1, 0, 0), 30, ["shell_2_1_head_body", "speaker"]),
    ("brain_camera", (1, 0, 0), 20, ["shell_2_1_head_body", "speaker_amplifier"]),
    ("face_display", (-1, 0, 0), 12, ["shell_2_1_head_face"]),
    ("shell_2_1_head_face", (1, 0, 0), 25, ["shell_2_1_head_body", "brain_camera", "speaker_amplifier", "speaker"]),
    ("shell_2_1_head_arm_right", (0, -1, 0), 15, ["shell_2_1_head_body", "shell_2_1_bay_shell"]),
    ("shell_2_1_shovel", (1, 0, 0), 15, ["shell_2_1_base", "track_left", "track_right"]),
    ("edge_sensor_left", (0, 0, 1), 15, ["shell_2_1_shovel"]),
    ("edge_sensor_right", (0, 0, 1), 15, ["shell_2_1_shovel"]),
    ("shell_2_1_sensor_hood", (0, 0, 1), 15, ["shell_2_1_shovel", "edge_sensor_left", "edge_sensor_right"]),
]

if __name__ == "__main__":
    if not TILT:
        write_step(full, os.path.join(OUT, "dimer_2_1_full_assembly.step"))
        write_step(Node("dimer_2_1_parts_only", [groups[g] for g, _ in GROUPS]), os.path.join(OUT, "dimer_2_1_parts_only.step"))
        write_step(shell, os.path.join(OUT, "dimer_2_1_shell_only.step"))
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
                   ("screw_board", "power_board"), ("plug_battery", "battery_lead"), ("servo_tilt", "screw_horn_0"), ("servo_tilt", "screw_horn_1")}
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
                for k in range(2, int(dist) + 1, 2):
                    moved = bodies[item].moved(T(d[0] * k, d[1] * k, d[2] * k))
                    vol, inter = overlap(moved, fx)
                    if vol - base_vol > worst:
                        worst = vol - base_vol; bx = inter.BoundingBox()
                        hit = [f for f in fixed if overlap(moved, bodies[f])[0] > 0.3]
                        where = " at %d mm, %s, x %.1f..%.1f y %.1f..%.1f z %.1f..%.1f" % (k, "+".join(hit), bx.xmin, bx.xmax, bx.ymin, bx.ymax, bx.zmin, bx.zmax)
                ok = worst < 0.5
                blocked += 0 if ok else 1
                print("%-30s out along %-11s %3d mm: %s" % (item, d, dist, "clear" if ok else "BLOCKED (%.1f mm3%s)" % (worst, where)))
            print("insertion paths blocked:", blocked)
