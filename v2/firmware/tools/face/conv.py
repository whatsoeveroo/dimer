# Converts OpenCV's lbpcascade_frontalface.xml into a small C header (facedata.h).
import re, sys, xml.etree.ElementTree as ET
t = ET.parse(sys.argv[1]).getroot().find('cascade')
W = int(t.find('width').text); H = int(t.find('height').text)
feats = [[int(v) for v in f.find('rect').text.split()] for f in t.find('features')]
stages = []
for st in t.find('stages'):
    thr = float(st.find('stageThreshold').text)
    weak = []
    for wc in st.find('weakClassifiers'):
        n = wc.find('internalNodes').text.split()
        assert n[0] == '0' and n[1] == '-1'
        fi = int(n[2]); subset = [int(v) for v in n[3:11]]
        lv = [float(v) for v in wc.find('leafValues').text.split()]
        weak.append((fi, subset, lv))
    stages.append((thr, weak))
out = []
out.append('// Face-finding data: the "LBP cascade" for frontal faces from the OpenCV project')
out.append('// (opencv/data/lbpcascades/lbpcascade_frontalface.xml), turned into C tables by tools/face/conv.py.')
out.append('// Licence of the data: OpenCV, 3-clause BSD. Copyright (C) 2000-2008 Intel Corporation,')
out.append('// (C) 2009 Willow Garage Inc., all rights reserved. Redistribution and use in source and binary forms,')
out.append('// with or without modification, are permitted provided that redistributions retain this notice.')
out.append('// The software is provided "as is", without warranty of any kind.')
out.append('#pragma once')
out.append('#include <stdint.h>')
out.append(f'#define FACE_WIN {W}')
assert W == H
out.append(f'#define FACE_FEATURES {len(feats)}')
out.append(f'#define FACE_STAGES {len(stages)}')
nweak = sum(len(s[1]) for s in stages)
out.append(f'#define FACE_WEAKS {nweak}')
out.append('// x, y, width, height of the top-left cell of each feature\'s 3 x 3 grid of cells')
out.append('static const uint8_t FACE_RECTS[FACE_FEATURES][4] = {')
out.append(','.join('{%d,%d,%d,%d}' % tuple(f) for f in feats) + '};')
out.append('struct FaceWeak { uint8_t feature; int32_t subset[8]; float yes, no; };')
out.append('static const FaceWeak FACE_WEAK[FACE_WEAKS] = {')
rows = []
for thr, weak in stages:
    for fi, subset, lv in weak:
        rows.append('{%d,{%s},%.9gf,%.9gf}' % (fi, ','.join(str(s) for s in subset), lv[0], lv[1]))
out.append(',\n'.join(rows) + '};')
out.append('static const uint8_t FACE_STAGE_WEAKS[FACE_STAGES] = {' + ','.join(str(len(s[1])) for s in stages) + '};')
out.append('static const float FACE_STAGE_THRESHOLD[FACE_STAGES] = {' + ','.join('%.9gf' % s[0] for s in stages) + '};')
open(sys.argv[2], 'w').write('\n'.join(out) + '\n')
print(W, H, len(feats), len(stages), nweak, max(max(f[0]+3*f[2], f[1]+3*f[3]) for f in feats))
