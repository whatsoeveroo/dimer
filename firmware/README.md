# Theodor firmware

Arduino sketches for the XIAO ESP32S3 Sense. "Dimer" in the names and comments is Theodor's working name.

**Before you upload `10_dimer_plus`: choose your own password.** Change `AP_PASSWORD` in `common/net.h` (at least 8
characters) and run `python3 sync_common.py`. Anyone near the robot who knows this password can see its camera, drive it
and replace its program. The one in this repository is public.

Work through the sketches in order. Each one tests one part.

| Sketch | Tests | Needs |
|---|---|---|
| `01_blink` | First upload, Serial Monitor | XIAO only |
| `02_face` | ST7735 screen, eyes and moods | XIAO + screen |
| `03_expander_edges` | PCA9534 expander at 0x20, TCRT5000 edge sensors | Power board |
| `04_motors` | Both tracks (hold the robot up) | Power board + motors |
| `05_tilt_servo` | Head tilt servo, finding its zero | Power board + servo |
| `06_speaker` | MAX98357A amplifier, robot chirps | Power board + amplifier |
| `07_microphone` | Sense board microphone, clap level | XIAO Sense only |
| `08_camera` | Sense camera, live picture over Wi-Fi | XIAO Sense only |
| `09_dimer_brain` | The simple robot: wander, avoid edges, react to lifting and claps, sleep | Everything |
| `10_dimer_plus` | The full robot: camera vision on the second core, ball chasing, follows movement, finds faces and turns to follow a person ("Follow me" on the page), clap commands, energy and sleep, phone control page over Wi-Fi, settings saved on the robot, wireless upload, greets a second robot | Everything |

Arduino IDE 2, board **esp32 > XIAO_ESP32S3** (esp32 core 3.x by Espressif), Tools > PSRAM > **OPI PSRAM**.
Library: **Adafruit ST7735 and ST7789 Library** (with its dependencies). Everything else is in the esp32 core.

## Shared code

The pin map is `dimer_v2_pins.h` here. `common/` holds the tunable numbers (`dimer_settings.h`) and one tab per part
(`expander.h`, `motors.h`, `tilt.h`, `face.h`, `sound.h`, `mic.h`, and for 10: `vision.h`, `net.h`, `webpage.h`, `store.h`, `friends.h`). The Arduino IDE only sees files inside a sketch's
own folder, so each sketch carries copies. Edit the pin map or `common/`, then run `python3 sync_common.py`.
The script never overwrites a sketch's existing `dimer_settings.h`, so your tuned numbers are safe; new settings
get defaults from `dimer_config.h`.

The tuned numbers for your robot go in the `dimer_settings.h` of the sketch you use (`09_dimer_brain` or `10_dimer_plus`).

## Using the robot

1. Switch it on and join its Wi-Fi, `Theodor-XXXX`, with your phone.
2. Open http://192.168.4.1 for the camera, joystick and settings.
3. You can type your home Wi-Fi in the settings page. It is saved on the robot only, so never write it into a file you share.

