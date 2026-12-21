"""Copies the pin map (dimer_v2_pins.h) and the shared files in common/ into each sketch folder.

The Arduino IDE only sees files inside a sketch's own folder, so each sketch carries
its own copy of the tabs it uses. Edit the files in common/, then run:  python3 sync_common.py
"""
import shutil
from pathlib import Path

HERE = Path(__file__).parent
CFG = ["dimer_settings.h", "dimer_config.h"]
NEEDS = {
    "02_face": ["dimer_v2_pins.h", *CFG, "face.h"],
    "03_expander_edges": ["dimer_v2_pins.h", "expander.h"],
    "04_motors": ["dimer_v2_pins.h", *CFG, "expander.h", "motors.h"],
    "05_tilt_servo": ["dimer_v2_pins.h", *CFG, "tilt.h"],
    "06_speaker": ["dimer_v2_pins.h", *CFG, "sound.h"],
    "07_microphone": [*CFG, "mic.h"],
    "09_dimer_brain": ["dimer_v2_pins.h", *CFG, "expander.h", "motors.h",
                       "tilt.h", "face.h", "sound.h", "mic.h"],
    "10_dimer_plus": ["dimer_v2_pins.h", *CFG, "expander.h", "motors.h", "tilt.h", "face.h",
                      "sound.h", "mic.h", "vision.h", "facefind.h", "facedata.h", "store.h", "friends.h", "net.h",
                      "webpage.h"],
}
# dimer_settings.h holds the numbers you tuned for your robot, so an existing copy is never
# overwritten. New settings get their default from dimer_config.h, so an old file keeps working.
KEEP_IF_PRESENT = {"dimer_settings.h"}
for sketch, files in NEEDS.items():
    (HERE / sketch).mkdir(exist_ok=True)
    for f in files:
        if f in KEEP_IF_PRESENT and (HERE / sketch / f).exists():
            continue
        src = HERE / f if f == "dimer_v2_pins.h" else HERE / "common" / f
        shutil.copy(src, HERE / sketch / f)
    print(sketch, "<-", ", ".join(files))
