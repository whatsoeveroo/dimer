// Dimer V2 settings: the numbers you tune once the robot is built.
// The test sketches help you find each value. When a test tells you to change one,
// change it here in the 09_dimer_brain sketch too, because that is the one that runs the robot.
#pragma once

// ---------- Face (lesson 2) ----------
// Turn the picture: 1 or 3. If the face is upside down, swap.
#define FACE_ROTATION     3
// Most 0.96" IPS screens need the "PLUGIN" setting (1). If there is a noisy stripe
// along one edge, try 0.
#define FACE_IPS_PLUGIN   1
// If the background shows white instead of black, change FACE_INVERT (0 <-> 1).
#define FACE_INVERT       0
// If the eyes show yellow instead of cyan, change FACE_SWAP_RB (0 <-> 1).
#define FACE_SWAP_RB      0
// The screen's RES wire on XIAO pin D2 (free while only the head is built), so the program
// resets the screen at every start. Lesson 9 and 10 use D2 for the head servo instead.
// #define FACE_RES_PIN   D2   // only when the screen RES wire goes to D2 (head-only setup); D2 is the servo now
// Eye colour as red, green, blue (0-255 each).
#define FACE_EYE_R        40
#define FACE_EYE_G        220
#define FACE_EYE_B        255

// ---------- Tracks (lesson 4) ----------
// If a track runs backwards when it should go forwards, change its 0 to 1.
#define MOT_L_FLIP        0
#define MOT_R_FLIP        1
// Track strength in percent (100 = normal). If the robot curves to one side, raise the
// weaker track a little, e.g. 110.
#define MOT_L_TRIM        100
#define MOT_R_TRIM        100
// Cruising speed, 0-255. Start slow.
#define DRIVE_SPEED       150
#define TURN_SPEED        150

// ---------- Head tilt (lesson 5) ----------
// 1 = the head servo is used. 0 = it is never powered and the head stays still at rest
// (set to 0 after the servo buzzed at every angle inside the closed head).
#define TILT_ENABLED      0
// Servo pulse (in microseconds) for the resting position: the head tilted about 26 degrees up.
// A nod dips 1 degree down from here to 1225 us, the lowest the head may ever go
// (see TILT_SAFE_REST_US in dimer_v2_pins.h).
#define TILT_ZERO_US      1214
// 1 = a bigger angle gives a longer pulse. On this robot a longer pulse moves the head DOWN,
// so angles count downward from the resting position (a nod dips down, then comes back).
#define TILT_DIRECTION    1
// About 11 microseconds per degree for an SG90.
#define TILT_US_PER_DEG   11.0

// ---------- Voice (lesson 6) ----------
// Loudness, 0-10000. 3000 is quiet, 5000 is normal, 8000 is loud.
#define SOUND_VOLUME      5000

// ---------- Ears (lesson 7) ----------
// How loud a clap must be (see the number lesson 7 prints when you clap).
#define CLAP_LEVEL        6000
