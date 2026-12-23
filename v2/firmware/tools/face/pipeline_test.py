# Checks the whole path the robot uses: a camera picture lying on its side (RGB565, 320 x 240)
# -> faceGrayUpright -> faceFind. Needs: pip install opencv-python-headless numpy
# Use: python3 pipeline_test.py face1.jpg face2.jpg ...   (any photos with one clear face)
import cv2, numpy as np, subprocess, sys, os, tempfile
here = os.path.dirname(os.path.abspath(__file__))
exe = os.path.join(tempfile.gettempdir(), 'dimer_face_rgb')
subprocess.check_call(['g++', '-O2', '-DRGB_MODE', '-o', exe, os.path.join(here, 'host.cpp')])
ok = 0
for p in sys.argv[1:]:
    im = cv2.imread(p)
    h, w = im.shape[:2]
    if w * 4 > h * 3: nw = h * 3 // 4; im = im[:, (w - nw) // 2:(w - nw) // 2 + nw]
    else: nh = w * 4 // 3; im = im[(h - nh) // 2:(h - nh) // 2 + nh, :]
    up = cv2.resize(im, (240, 320), interpolation=cv2.INTER_AREA)       # upright, as a person sees it
    res = []
    for turn in (0, 90, 180, 270):
        # the raw camera picture is the upright one turned back (anticlockwise) by "turn"
        raw = np.rot90(up, k=turn // 90) if turn else up
        raw = cv2.resize(raw, (320, 240)) if turn in (0, 180) else raw   # 0/180: a wide picture
        b, g, r = raw[..., 0].astype(np.uint16), raw[..., 1].astype(np.uint16), raw[..., 2].astype(np.uint16)
        v = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
        buf = np.stack([(v >> 8).astype(np.uint8), (v & 255).astype(np.uint8)], axis=-1).tobytes()
        f = os.path.join(tempfile.gettempdir(), 'dimer_raw.bin'); open(f, 'wb').write(buf)
        out = subprocess.run([exe, f, str(raw.shape[1]), str(raw.shape[0]), str(turn)], capture_output=True, text=True).stdout.strip()
        res.append(out)
    print(os.path.basename(p)); [print('  ', r) for r in res]
