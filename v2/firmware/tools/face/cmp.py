# Compares our detector (host) with OpenCV's on pictures shrunk to robot size (240 x 320, upright).
import cv2, glob, subprocess, os, sys
cas = cv2.CascadeClassifier(cv2.data.lbpcascades + 'lbpcascade_frontalface.xml') if hasattr(cv2.data, 'lbpcascades') else cv2.CascadeClassifier('lbpcascade_frontalface.xml')
os.makedirs('pgm', exist_ok=True)
tot = agree = 0
minFace = int(sys.argv[1]) if len(sys.argv) > 1 else 24
step = float(sys.argv[2]) if len(sys.argv) > 2 else 1.1     # must match FACE_SCALE_STEP in facefind.h
for p in sorted(glob.glob('img/*')):
    im = cv2.imread(p, cv2.IMREAD_GRAYSCALE)
    if im is None: continue
    h, w = im.shape
    # centre crop to 3:4, then 240 x 320
    if w * 4 > h * 3:
        nw = h * 3 // 4; im = im[:, (w - nw) // 2:(w - nw) // 2 + nw]
    else:
        nh = w * 4 // 3; im = im[(h - nh) // 2:(h - nh) // 2 + nh, :]
    im = cv2.resize(im, (240, 320), interpolation=cv2.INTER_AREA)
    name = 'pgm/' + os.path.basename(p).rsplit('.', 1)[0] + '.pgm'
    cv2.imwrite(name, im)
    ref = cas.detectMultiScale(im, scaleFactor=step, minNeighbors=3, minSize=(minFace, minFace))
    out = subprocess.run(['./host', '-m', str(minFace), name], capture_output=True, text=True).stdout.strip()
    n = int(out.split('faces=')[1].split()[0])
    tot += 1; agree += (n == len(ref))
    print(f'{os.path.basename(p):28s} cv2={len(ref)} {[tuple(int(v) for v in r) for r in ref]}\n   ours: {out.split(" ",2)[2]}')
print('same count:', agree, '/', tot)
