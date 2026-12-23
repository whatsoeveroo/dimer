// Dimer's settings as one bundle ("cfg") that the program can read and change while it runs.
// Starting values come from dimer_settings.h. Any value missing there gets the default below,
// so an older dimer_settings.h keeps working when new settings are added.
// The 10_dimer_plus sketch also saves cfg in the robot's memory and lets you edit it from your phone.
#pragma once
#include "dimer_settings.h"

#ifndef FACE_ROTATION
#define FACE_ROTATION 3
#endif
#ifndef FACE_IPS_PLUGIN
#define FACE_IPS_PLUGIN 1
#endif
#ifndef FACE_INVERT
#define FACE_INVERT 0       // 1 = turn on the screen's colour inversion. If the background shows white, change this
#endif
#ifndef FACE_SWAP_RB
#define FACE_SWAP_RB 0      // 1 = swap red and blue. If the eyes show yellow instead of cyan, change this
#endif
#ifndef FACE_EYE_R
#define FACE_EYE_R 40
#endif
#ifndef FACE_EYE_G
#define FACE_EYE_G 220
#endif
#ifndef FACE_EYE_B
#define FACE_EYE_B 255
#endif
#ifndef MOT_L_FLIP
#define MOT_L_FLIP 0
#endif
#ifndef MOT_R_FLIP
#define MOT_R_FLIP 0
#endif
#ifndef MOT_L_TRIM
#define MOT_L_TRIM 100
#endif
#ifndef MOT_R_TRIM
#define MOT_R_TRIM 100
#endif
#ifndef DRIVE_SPEED
#define DRIVE_SPEED 150
#endif
#ifndef TURN_SPEED
#define TURN_SPEED 150
#endif
#ifndef TILT_ENABLED
#define TILT_ENABLED 1
#endif
#ifndef TILT_ZERO_US
#define TILT_ZERO_US 1214
#endif
#ifndef TILT_DIRECTION
#define TILT_DIRECTION 1
#endif
#ifndef TILT_US_PER_DEG
#define TILT_US_PER_DEG 11.0
#endif
#ifndef SOUND_VOLUME
#define SOUND_VOLUME 5000
#endif
#ifndef CLAP_LEVEL
#define CLAP_LEVEL 6000
#endif
#ifndef CAM_FLIP
#define CAM_FLIP 0          // 1 if the camera picture is upside down
#endif
#ifndef CAM_MIRROR
#define CAM_MIRROR 0        // 1 if left and right are swapped (Dimer turns away from movement)
#endif
#ifndef BALL_HUE
#define BALL_HUE 20         // colour of the ball Dimer chases, 0-359: 0 red, 20 orange, 60 yellow, 120 green, 220 blue, 300 pink
#endif
#ifndef DARK_LEVEL
#define DARK_LEVEL 25       // room brightness (0-255) below which Dimer gets sleepy
#endif
#ifndef ROBOT_NAME
#define ROBOT_NAME "Theodor"
#endif
#ifndef WIFI_NAME
#define WIFI_NAME ""        // your home Wi-Fi (2.4 GHz). Leave empty: Dimer makes its own Wi-Fi instead
#endif
#ifndef WIFI_PASSWORD
#define WIFI_PASSWORD ""
#endif

struct DimerConfig {
  int faceRotation;
  int faceIpsPlugin;
  int faceInvert;
  int faceSwapRB;
  int eyeR, eyeG, eyeB;
  int motLFlip, motRFlip;
  int motLTrim, motRTrim;      // percent of the asked speed each track gets (balances the two motors)
  int driveSpeed, turnSpeed;
  int tiltZeroUs, tiltDirection;
  float tiltUsPerDeg;
  int soundVolume;
  int clapLevel;
  int camFlip, camMirror;
  int ballHue;
  int darkLevel;
  char name[16];
  char wifiName[33];
  char wifiPassword[65];
};

DimerConfig cfg = {
  FACE_ROTATION, FACE_IPS_PLUGIN, FACE_INVERT, FACE_SWAP_RB, FACE_EYE_R, FACE_EYE_G, FACE_EYE_B,
  MOT_L_FLIP, MOT_R_FLIP, MOT_L_TRIM, MOT_R_TRIM, DRIVE_SPEED, TURN_SPEED,
  TILT_ZERO_US, TILT_DIRECTION, TILT_US_PER_DEG,
  SOUND_VOLUME, CLAP_LEVEL, CAM_FLIP, CAM_MIRROR, BALL_HUE, DARK_LEVEL,
  ROBOT_NAME, WIFI_NAME, WIFI_PASSWORD
};
