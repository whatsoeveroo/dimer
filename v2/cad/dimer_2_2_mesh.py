"""Mesh of Dimer 2.2 for the web viewer: python v2/cad/dimer_2_2_mesh.py out.json"""
import json, os, sys
os.environ["DIMER_NO_CHECK"] = "1"
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import dimer_2_2 as D
from cadtree import Node, flatten

TOL, ANG = float(os.environ.get("MESH_TOL", "0.06")), 0.35
# exploded view: how far each item moves out of the assembly, along the way it goes in (mm)
EXPLODE = {
    "shell_2_2_motor_bar": (0, 0, 22), "shell_2_2_bay_shell": (0, 0, 62), "shell_2_2_bay_lid": (0, 0, 98), "servo_tilt": (0, 0, 62), "servo_horn": (0, 22, 74),
    "shell_2_2_head_body": (0, 0, 74), "shell_2_2_head_face": (34, 0, 74), "shell_2_2_display_bracket": (14, 0, 74), "face_display": (22, 0, 74),
    "plug_display": (22, 0, 74), "brain_camera": (10, 0, 74), "plug_xiao": (10, 0, 74), "speaker": (0, 0, 74), "speaker_amplifier": (0, 0, 74), "plug_amp": (0, 0, 74),
    "shell_2_2_head_arm_left": (0, 22, 74), "shell_2_2_head_arm_right": (0, -22, 74), "shell_2_2_shovel": (26, 0, 0), "edge_sensor": (26, 0, 14), "plug_edge": (26, 0, 14),
    "shell_2_2_sensor_hood": (26, 0, 36), "power_board": (0, 0, 32), "plug_J": (0, 0, 32), "plug_battery": (0, 0, 32), "battery": (0, 0, 8),
    "track_left": (0, 22, 0), "track_right": (0, -22, 0), "motor_": (0, 0, 10),
    "screw_motor_bar": (0, 0, 30), "screw_board": (0, 0, 40), "screw_step": (0, 0, 72), "screw_rear_tab": (0, 0, 72), "screw_lid": (0, 0, 108),
    "screw_servo_ear": (0, 0, 62), "screw_horn": (0, 30, 74), "screw_head_pivot": (0, -30, 74), "washer_head_pivot": (0, -30, 74), "screw_arm_left": (0, 30, 74), "screw_arm_right": (0, -30, 74),
    "screw_face_top": (44, 0, 74), "screw_display_bracket": (14, 0, 74), "screw_amp": (0, 0, 74), "screw_shovel": (36, 0, 0),
    "screw_edge_sensor": (26, 0, 22), "nut_edge_sensor": (26, 0, -6), "screw_hood": (26, 0, 44), "screw_idler_left": (0, 34, 0), "screw_idler_right": (0, -34, 0),
}
def explode(name):
    best = ""
    for k in EXPLODE:
        if name.startswith(k) and len(k) > len(best): best = k
    return list(EXPLODE.get(best, (0, 0, 0)))

items = []
def add(name, node, kind, group, label):
    cols = {}
    for _, shape, rgb, faces in flatten(node):
        for i, f in enumerate(shape.Faces()):
            c = tuple(round(x, 3) for x in (faces[i] if faces else rgb))
            try:
                v, t = f.tessellate(TOL, ANG)
            except Exception:
                continue
            if not t:
                continue
            V, I = cols.setdefault(c, ([], []))
            base = len(V) // 3
            V.extend(round(x, 2) for vv in v for x in vv.toTuple())
            I.extend(base + k for tri in t for k in tri)
    bb = None
    for _, shape, _, _ in flatten(node):
        b = shape.BoundingBox()
        bb = [b.xmin, b.ymin, b.zmin, b.xmax, b.ymax, b.zmax] if bb is None else [min(bb[0], b.xmin), min(bb[1], b.ymin), min(bb[2], b.zmin), max(bb[3], b.xmax), max(bb[4], b.ymax), max(bb[5], b.zmax)]
    nsol = sum(1 for _ in flatten(node)); nf = sum(len(s.Faces()) for _, s, _, _ in flatten(node))
    items.append({"name": name, "label": label, "kind": kind, "group": group, "solids": nsol, "faces": nf,
                  "ex": explode(name), "min": [round(x, 1) for x in bb[:3]], "max": [round(x, 1) for x in bb[3:]],
                  "geo": [{"c": list(c), "v": V, "t": I} for c, (V, I) in cols.items()]})

for leaf in D.shell.children:
    add(leaf.name, Node(leaf.name, [leaf]), "shell", "Printed pieces", D.LABELS[leaf.name])
for g, glabel in D.GROUPS:
    for ch in D.groups[g].children:
        add(ch.name, Node("x", [ch]), "part", glabel, D.LABELS.get(ch.name, ch.name))
json.dump({"items": items}, open(sys.argv[1], "w"), separators=(",", ":"))
print(len(items), "items", os.path.getsize(sys.argv[1]) // 1024, "kB")
