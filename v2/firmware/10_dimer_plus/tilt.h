// Head tilt servo (SG90). Angles are in degrees: 0 = resting (tilted up), TILT_MAX_DEG = the bottom of a nod.
// The head moves smoothly to the target; call tiltUpdate() often (every loop).
#pragma once
#include "dimer_v2_pins.h"
#include "dimer_config.h"

float tiltNowDeg = 0;
float tiltTargetDeg = 0;
float tiltSpeedDegPerSec = 60;
unsigned long tiltLastMs = 0;
unsigned long tiltStillSinceMs = 0;   // when the head last stopped moving
bool tiltLimp = false;                 // true = no pulses, the servo is relaxed and quiet

void tiltWriteMicros(int us) {           // raw pulse length; 20 ms between pulses
  if (!TILT_ENABLED) return;             // servo switched off in dimer_settings.h: never send a pulse
  // Never outside the safe range (TILT_SAFE_UP_US .. TILT_SAFE_REST_US), whatever a setting or test asks for.
  us = constrain(us, min(TILT_SAFE_UP_US, TILT_SAFE_REST_US), max(TILT_SAFE_UP_US, TILT_SAFE_REST_US));
  ledcWrite(PIN_SERVO_TILT, (uint32_t)(us * 16383.0 / 20000.0));
  tiltLimp = false;
}

// Stop the pulses: the servo goes limp and the head stays where it is (no holding buzz, no heat).
void tiltRelax() {
  if (!TILT_ENABLED) return;
  ledcWrite(PIN_SERVO_TILT, 0);
  tiltLimp = true;
}

void tiltWriteDeg(float deg) {
  deg = constrain(deg, TILT_MIN_DEG, TILT_MAX_DEG);   // never past the stops
  tiltWriteMicros((int)(cfg.tiltZeroUs + cfg.tiltDirection * deg * cfg.tiltUsPerDeg));
}

void tiltBegin() {
  if (!TILT_ENABLED) {                   // keep the signal wire quiet so the servo stays limp
#if defined(FACE_RES_PIN)
    if (FACE_RES_PIN == PIN_SERVO_TILT) return;   // D2 is the screen's RES wire now: leave it alone
#endif
    pinMode(PIN_SERVO_TILT, OUTPUT);
    digitalWrite(PIN_SERVO_TILT, LOW);
    return;
  }
  ledcAttach(PIN_SERVO_TILT, 50, 14);    // 50 pulses a second, 14-bit detail
  tiltNowDeg = tiltTargetDeg = 0;
  tiltWriteDeg(0);
  tiltLastMs = tiltStillSinceMs = millis();
}

void tiltTo(float deg, float degPerSec = 60) {
  tiltTargetDeg = constrain(deg, TILT_MIN_DEG, TILT_MAX_DEG);
  tiltSpeedDegPerSec = min(degPerSec, (float)TILT_MAX_SPEED_DPS);   // never faster than the gentle limit
}

// Jump the remembered position (used after testing raw pulses, so the next move starts from here).
void tiltResetTo(float deg) {
  tiltNowDeg = tiltTargetDeg = constrain(deg, TILT_MIN_DEG, TILT_MAX_DEG);
  tiltLastMs = millis();
}

bool tiltMoving() { return tiltNowDeg != tiltTargetDeg; }

void tiltUpdate() {
  unsigned long now = millis();
  float step = tiltSpeedDegPerSec * (now - tiltLastMs) / 1000.0;
  tiltLastMs = now;
  if (tiltNowDeg < tiltTargetDeg) tiltNowDeg = min(tiltNowDeg + step, tiltTargetDeg);
  else if (tiltNowDeg > tiltTargetDeg) tiltNowDeg = max(tiltNowDeg - step, tiltTargetDeg);
  if (tiltMoving()) {
    tiltWriteDeg(tiltNowDeg);
    tiltStillSinceMs = now;
  } else if (!tiltLimp) {
    if (now - tiltStillSinceMs < TILT_RELAX_MS) tiltWriteDeg(tiltNowDeg);   // settle, then let go
    else tiltRelax();
  }
}
