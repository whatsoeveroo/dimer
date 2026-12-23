# Face finder: tools and tests

Dimer finds faces with `common/facefind.h` (the code) and `common/facedata.h` (the data). The data is the
frontal-face "LBP cascade" from the OpenCV project (`data/lbpcascades/lbpcascade_frontalface.xml`,
3-clause BSD licence), turned into C tables by `conv.py`.

`facefind.h` uses nothing from Arduino, so it can be tested on a PC:

| File | What it does |
|---|---|
| `conv.py` | `python3 conv.py lbpcascade_frontalface.xml facedata.h` makes the data file again |
| `host.cpp` | `g++ -O2 -o host host.cpp`, then `./host -m 36 picture.pgm` prints the faces in grey PGM pictures |
| `cmp.py` | compares our finder with OpenCV's own on a folder of photos (`img/`), shrunk to robot size |
| `rot_test.cpp` | checks the "turn the sideways camera picture upright" step |
| `pipeline_test.py` | the robot's whole path: sideways colour picture (RGB565) -> grey upright -> face search |

Results on 26 test photos (240 x 320, faces from 24 pixels): the same number of faces as OpenCV's own finder in 22
photos, one more in 2 (one of them a real face OpenCV missed), one small face fewer in 2, and no false alarm in
the 14 pictures without people.

On the robot the search looks for faces of 36 pixels and more in the 240 x 320 picture, which is a face up to
about 1.5 m away. Type `v` in the serial monitor to see how long one search takes and whether a face is seen.
