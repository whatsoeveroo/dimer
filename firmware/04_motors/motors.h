// The two tracks. Speed goes from -255 (full reverse) through 0 (stop) to 255 (full forward).
// The XIAO makes the speed signal (PWM) and the expander sets the direction:
// forward = DIR 0 and PWM = speed, reverse = DIR 1 and PWM = 255 - speed.
//
// drive(l, r)       sets both speeds at once
// driveSmooth(l, r) sets where to go; motorsUpdate() (every loop) climbs there in about 0.25 s.
//                   Smooth starts stop the 5 V from dipping and resetting the XIAO.
// stopMotors()      always instant. 0.15 s later the motor driver goes to sleep, so a stopped track stays
//                   stopped even if a speed wire is loose or the XIAO restarts.
// motorsCheck()     every loop: compares the chip's real pins with what they should be, and stops all if not
#pragma once
#include "dimer_v2_pins.h"
#include "dimer_config.h"
#include "expander.h"

#define MOTOR_LEFT  0
#define MOTOR_RIGHT 1
#define MOTOR_RAMP_PER_SEC 1000   // speed units per second for driveSmooth

// Motor lock. Not used in the finished program: "Stay put" (on at every start-up) keeps Dimer from
// driving by itself. It can still be set with /api/cmd?c=driving&a=0 until the next restart.
volatile bool motorsLocked = false;

int motorSpeedNow[2] = {0, 0};
int motorTarget[2] = {0, 0};
unsigned long motorStoppedAtMs[2] = {0, 0};   // when each track last came to a stop
unsigned long motorLastRampMs = 0;
bool motorsAsleep = true;             // the motor driver is off
int motorFaults = 0;                  // how often the chip's pins were wrong since the start
unsigned long motorFaultMs = 0;
#define MOTOR_REST_MS 150             // brake this long after a stop, then sleep
#define MOTOR_MAX_FAULTS 5            // after this many: no more driving until Dimer restarts

// Returns false if anything failed; the motor driver then stays asleep.
// It can be called again later (the brain does, if the power board only answers after the start).
bool motorsBegin() {
  static bool attached = false;                    // the speed pins are set up only once
  if (!attached) {
    bool ok = ledcAttach(PIN_MOT_L_PWM, 20000, 8); // 20 kHz, so the motors do not whine; 8 bits = 0-255
    ok = ledcAttach(PIN_MOT_R_PWM, 20000, 8) && ok;
    if (!ok) return false;
    attached = true;
  }
  ledcWrite(PIN_MOT_L_PWM, 0);
  ledcWrite(PIN_MOT_R_PWM, 0);
  motorSpeedNow[0] = motorSpeedNow[1] = 0;
  motorTarget[0] = motorTarget[1] = 0;
  motorsAsleep = true;
  return expAllOff();                              // asleep; motorSet() wakes it for each drive
}

// Returns false if the direction could not be set; the track is then stopped.
bool motorSet(int side, int speed) {
  speed = motorsLocked ? 0 : constrain(speed, -255, 255);
  int pwmPin = (side == MOTOR_LEFT) ? PIN_MOT_L_PWM : PIN_MOT_R_PWM;
  int dirPin = (side == MOTOR_LEFT) ? EXP_MOT_L_DIR : EXP_MOT_R_DIR;
  bool flip  = (side == MOTOR_LEFT) ? cfg.motLFlip : cfg.motRFlip;

  bool dirNow = expGetPin(dirPin);                       // what the direction pin really is
  bool wantReverse = speed != 0 && ((speed < 0) != flip);
  int trim = (side == MOTOR_LEFT) ? cfg.motLTrim : cfg.motRTrim;   // balance a weaker motor
  int amount = min(255, abs(speed) * trim / 100);

  if (speed == 0) {                                      // stop: no need to touch the direction pin
    ledcWrite(pwmPin, dirNow ? 255 : 0);                 // DIR 1 + PWM 255 = brake, DIR 0 + PWM 0 = coast
    if (motorSpeedNow[side] != 0) motorStoppedAtMs[side] = millis();
    motorSpeedNow[side] = 0;
    return true;
  }
  if (motorsAsleep) {                                    // wake the driver (PWM and DIR are both 0 now)
    if (!expSetPin(EXP_MOT_SLEEP, true)) { expAllOff(); return false; }
    motorsAsleep = false;
  }
  if (wantReverse != dirNow) {
    // Changing direction: the track must have been stopped for 20 ms first. If not, stop it
    // now and leave the rest to a later motorsUpdate() (no waiting here).
    if (motorSpeedNow[side] != 0 || millis() - motorStoppedAtMs[side] < 20) {
      if (motorSpeedNow[side] != 0) motorStoppedAtMs[side] = millis();
      ledcWrite(pwmPin, dirNow ? 255 : 0);
      motorSpeedNow[side] = 0;
      return true;
    }
    // New direction with the motor driver asleep, then the matching "stand still" signal, then wake it.
    // Awake, the track would get full power backwards for a moment (DIR 1 with PWM still 0).
    uint8_t bits = wantReverse ? (expOutputBits | (1 << dirPin)) : (expOutputBits & ~(1 << dirPin));
    bool ok = expWriteBits(bits & ~(1 << EXP_MOT_SLEEP));
    if (ok) {
      ledcWrite(pwmPin, wantReverse ? 255 : 0);
      delayMicroseconds(100);                            // the new signal starts with the next 50 us period
      ok = expSetPin(EXP_MOT_SLEEP, true);
    }
    if (!ok) {                                           // failed: the pin may have changed anyway
      if (expAllOff()) { dirNow = false; motorsAsleep = true; }   // so switch the motor driver off at once
      ledcWrite(pwmPin, dirNow ? 255 : 0);
      motorSpeedNow[side] = 0;
      return false;
    }
    dirNow = wantReverse;
  }
  ledcWrite(pwmPin, dirNow ? 255 - amount : amount);
  motorSpeedNow[side] = speed;
  return true;
}

// If the chip stops answering while setting a direction, both tracks stop and stay stopped.
bool drive(int left, int right) {
  if (motorsLocked) left = right = 0;
  motorTarget[MOTOR_LEFT] = constrain(left, -255, 255);
  motorTarget[MOTOR_RIGHT] = constrain(right, -255, 255);
  bool ok = motorSet(MOTOR_LEFT, left) && motorSet(MOTOR_RIGHT, right);
  if (!ok) {
    motorTarget[0] = motorTarget[1] = 0;
    ledcWrite(PIN_MOT_L_PWM, expGetPin(EXP_MOT_L_DIR) ? 255 : 0);
    ledcWrite(PIN_MOT_R_PWM, expGetPin(EXP_MOT_R_DIR) ? 255 : 0);
    motorSpeedNow[0] = motorSpeedNow[1] = 0;
  }
  return ok;
}

void stopMotors() { drive(0, 0); }

void driveSmooth(int left, int right) {
  if (motorsLocked) left = right = 0;
  motorTarget[MOTOR_LEFT] = constrain(left, -255, 255);
  motorTarget[MOTOR_RIGHT] = constrain(right, -255, 255);
}

void motorsUpdate() {
  unsigned long now = millis();
  // At most 50 ms worth per step, so a pause in the program never turns into a jump to full speed.
  int step = max(1, (int)(MOTOR_RAMP_PER_SEC * min(now - motorLastRampMs, 50UL) / 1000));
  motorLastRampMs = now;
  for (int side = 0; side < 2; side++) {
    int cur = motorSpeedNow[side], tgt = motorTarget[side];
    if (cur == tgt) continue;
    if ((cur > 0 && tgt < 0) || (cur < 0 && tgt > 0)) tgt = 0;    // pass through 0 when reversing
    int next = (cur < tgt) ? min(cur + step, tgt) : max(cur - step, tgt);
    if (!motorSet(side, next)) { stopMotors(); return; }   // chip did not answer: stop both
  }
}

bool motorsMoving() { return motorSpeedNow[0] != 0 || motorSpeedNow[1] != 0; }

// Driver asleep, directions forward, speed wires 0. In this order the tracks cannot jump.
bool motorsRest() {
  if (!expAllOff()) return false;
  ledcWrite(PIN_MOT_L_PWM, 0);
  ledcWrite(PIN_MOT_R_PWM, 0);
  motorSpeedNow[0] = motorSpeedNow[1] = 0;
  motorTarget[0] = motorTarget[1] = 0;
  motorsAsleep = true;
  return true;
}

void motorsSleep() {                     // stop and switch the driver off now
  stopMotors();
  motorsRest();                          // if the chip does not answer, motorsCheck() keeps trying
}

// Returns false if something was wrong. The tracks are then switched off.
bool motorsCheck() {
  static unsigned long checkedMs = 0;
  unsigned long now = millis();
  bool stopped = !motorsMoving() && motorTarget[0] == 0 && motorTarget[1] == 0;
  if (stopped && !motorsAsleep && now - motorStoppedAtMs[0] > MOTOR_REST_MS && now - motorStoppedAtMs[1] > MOTOR_REST_MS) motorsRest();
  if (!expUnsure && now - checkedMs < 40) return true;
  checkedMs = now;
  if (expMatches()) return true;
  if (now - motorFaultMs > 250 || motorFaults == 0) motorFaults++;      // one hiccup counts once
  motorFaultMs = now;
  motorsSleep();
  if (motorFaults >= MOTOR_MAX_FAULTS) motorsLocked = true;
  Serial.printf("Motor chip pins were wrong (%d). Tracks %s\n", motorFaults, motorsAsleep && !expUnsure ? "off" : "NOT confirmed off: switch the board off");
  return false;
}

// Lock: stop and put the driver to sleep. Unlock: tracks may drive again.
void motorsSetLock(bool lock) {
  motorsSleep();
  motorsLocked = lock;
}
