// Lesson 9: Dimer's brain - the real robot program (simple version, no camera or Wi-Fi).
// For the full version with camera, phone control and more, see 10_dimer_plus.
//
// Dimer is always in one "state" (a mode). Each state knows what to do and when to move on:
//
//   IDLE    sits still, looks around, blinks. After a while -> WANDER (or SLEEP if bored)
//   WANDER  drives forward on a gentle curve for a few seconds -> IDLE
//   EDGE    an edge sensor saw no table: stop, back up until both sensors see table, turn away -> IDLE
//   STUCK   kept finding edges (or could not back away): stays still until picked up
//   LIFTED  both sensors see no table for a moment = someone picked it up: tracks stop -> IDLE when put down
//   NOTICE  heard a clap: looks up at you, chirps -> IDLE
//   SLEEP   nothing happened for 2 minutes: eyes half shut, head down. A clap wakes it.
//
// The loop() below runs about 100 times a second. Every time it:
//   1) reads the edge sensors (safety first),
//   2) does a small step of the current state,
//   3) updates the tracks (they speed up gently but always stop instantly), the face and the head.
// Nothing in the loop waits long (no long delay()), so the edge sensors are always being watched.
// The microphone and the speaker work in the background.
//
// All the numbers you tuned in lessons 2-7 are in the dimer_settings.h tab.

#include "dimer_config.h"
#include "expander.h"
#include "motors.h"
#include "tilt.h"
#include "face.h"
#include "sound.h"
#include "mic.h"

enum State { IDLE, WANDER, EDGE_BACK, EDGE_TURN, STUCK, LIFTED, NOTICE, SLEEP, BROKEN };
const char *stateNames[] = { "IDLE", "WANDER", "EDGE_BACK", "EDGE_TURN", "STUCK", "LIFTED", "NOTICE", "SLEEP", "BROKEN" };

State state = IDLE;
unsigned long stateStartMs = 0;    // when we entered the state
unsigned long stateLengthMs = 0;   // how long we plan to stay
unsigned long lastFunMs = 0;       // last time something happened (for falling asleep)
unsigned long bothEdgesSinceMs = 0, clearSinceMs = 0, nextGlanceMs = 0;
int turnDirection = 1;             // 1 = turn right, -1 = turn left
int edgeCountL = 0, edgeCountR = 0;      // readings in a row that saw no table
unsigned long edgeTimes[4] = {0, 0, 0, 0};  // when the last 4 edges happened (to notice being stuck)
bool micOk = false;

const unsigned long BORED_AFTER_MS = 120000;   // 2 minutes

void goTo(State s, unsigned long lengthMs) {
  state = s;
  stateStartMs = millis();
  stateLengthMs = lengthMs;
  clearSinceMs = 0;
  Serial.print("-> ");
  Serial.println(stateNames[s]);
}

bool stateTimeUp() { return millis() - stateStartMs >= stateLengthMs; }

// ---------- entering each state ----------

void startIdle() {
  stopMotors();
  faceMood(MOOD_NORMAL);
  faceLook(0, 0);
  tiltTo(0);
  goTo(IDLE, random(1500, 5000));
}

void startWander() {
  int curve = random(-30, 31);                  // a little left or right
  faceMood(MOOD_NORMAL);
  faceLook(curve / 40.0, 0.2);                  // look where we are heading
  driveSmooth(cfg.driveSpeed + curve, cfg.driveSpeed - curve);
  goTo(WANDER, random(2000, 6000));
}

void startStuck() {
  stopMotors();
  say(SND_SCARED);
  faceMood(MOOD_SCARED);
  goTo(STUCK, 0);
}

void startEdge(bool left, bool right) {
  stopMotors();
  lastFunMs = millis();
  // Four edges within 6 seconds: we are in a corner or on a tiny table. Stop and wait for help.
  for (int i = 3; i > 0; i--) edgeTimes[i] = edgeTimes[i - 1];
  edgeTimes[0] = millis();
  if (edgeTimes[3] != 0 && edgeTimes[0] - edgeTimes[3] < 6000) { startStuck(); return; }

  say(SND_SCARED);
  faceMood(MOOD_SCARED);
  faceLook(0, 1);                               // look down at the edge
  if (left && !right) turnDirection = 1;        // edge on the left -> turn right
  else if (right && !left) turnDirection = -1;
  else turnDirection = random(2) ? 1 : -1;
  goTo(EDGE_BACK, 1500);                        // back up for at most 1.5 s
}

void startLifted() {
  stopMotors();
  say(SND_WHEE);
  faceMood(MOOD_SURPRISED);
  faceLook(0, -1);
  tiltTo(TILT_MAX_DEG, 90);
  lastFunMs = millis();
  goTo(LIFTED, 0);
}

void startNotice() {
  stopMotors();
  say(SND_QUESTION);
  faceMood(MOOD_SURPRISED);
  faceLook(0, -1);                              // look up at you
  tiltTo(TILT_MAX_DEG, 80);
  lastFunMs = millis();
  goTo(NOTICE, 2500);
}

void startSleep() {
  stopMotors();
  say(SND_SLEEPY);
  faceMood(MOOD_SLEEPY);
  faceLook(0, 0.5);
  tiltTo(0, 15);
  goTo(SLEEP, 0);
}

// ---------- setup and loop ----------

void setup() {
  Serial.begin(115200);
  randomSeed(esp_random());
  // The expander first: if only the XIAO restarted, its pins may still say "drive".
  // This sets them all low (motor driver asleep) before anything slow happens.
  bool expOk = expanderBegin();

  faceBegin();
  faceMood(MOOD_SLEEPY);
  faceUpdate();
  micMuteCheck = []() { return soundRecentlyPlayed(); };   // never hear Dimer's own voice as a clap
  micOk = micBegin();           // the microphone first: it needs I2S unit 0
  if (!soundBegin()) Serial.println("Speaker did not start; Dimer will be silent.");
  tiltBegin();

  if (!expOk) {                 // without the expander we cannot see edges, so never drive
    Serial.println("Expander not found. Dimer will not drive. Check the HEAD wires and the switch.");
    faceMood(MOOD_DIZZY);
    say(SND_SCARED);
    goTo(BROKEN, 0);
    return;
  }
  motorsBegin();

  say(SND_HELLO);
  faceMood(MOOD_HAPPY);
  tiltTo(15, 40);               // a little nod hello
  lastFunMs = millis();
  goTo(NOTICE, 1500);
}

void loop() {
  unsigned long now = millis();

  if (state == BROKEN) { faceUpdate(); tiltUpdate(); delay(10); return; }

  // 1) Safety: the edge sensors. An edge only counts when two readings in a row agree
  //    (about 10 ms apart), so one flicker does not make Dimer panic. Losing the chip counts at once.
  bool rawL, rawR;
  bool chipOk = edgesRead(rawL, rawR);
  edgeCountL = rawL ? edgeCountL + 1 : 0;
  edgeCountR = rawR ? edgeCountR + 1 : 0;
  bool edgeL = edgeCountL >= 2 || !chipOk;
  bool edgeR = edgeCountR >= 2 || !chipOk;

  // Lost the chip: we cannot see the table any more. Stop and wait (never back up blind)
  // until it answers again and shows table under both sensors for a second.
  if (!chipOk && state != STUCK && state != LIFTED) startStuck();

  // Picked up = both sensors see no table for 0.3 s. Not while backing away from an edge:
  // then both sensors may still hang over it for a moment.
  if (edgeL && edgeR) {
    if (bothEdgesSinceMs == 0) bothEdgesSinceMs = now;
    if (now - bothEdgesSinceMs > 300 && state != LIFTED && state != EDGE_BACK) startLifted();
  } else {
    bothEdgesSinceMs = 0;
  }

  // Any edge while driving forward or turning: stop and back away.
  if ((state == WANDER || state == EDGE_TURN) && (edgeL || edgeR)) startEdge(edgeL, edgeR);

  // 2) Claps (the microphone counts them in the background). Ignore Dimer's own sounds.
  micMuted = soundRecentlyPlayed();
  int claps = micOk ? micTakeClaps() : 0;
  if (claps > 0 && (state == IDLE || state == SLEEP)) {
    if (state == SLEEP) { faceMood(MOOD_HAPPY); say(SND_HAPPY); }
    startNotice();
  }

  // 3) A small step of the current state.
  now = millis();                // fresh time: the steps above may have just changed state
  switch (state) {
    case IDLE:
      if ((long)(now - nextGlanceMs) > 0) {                       // glance around now and then
        faceLook(random(-10, 11) / 10.0, random(-5, 6) / 10.0);
        if (random(5) == 0) tiltTo(random(0, 15), 30);
        nextGlanceMs = now + random(800, 2500);
      }
      if (now - lastFunMs > BORED_AFTER_MS) startSleep();
      else if (stateTimeUp()) {
        if (random(10) < 7) startWander();
        else { say(random(2) ? SND_BEEP : SND_QUESTION); startIdle(); }
      }
      break;

    case WANDER:
      if (stateTimeUp()) startIdle();
      break;

    case EDGE_BACK:
      if (now - stateStartMs > 150) driveSmooth(-cfg.driveSpeed, -cfg.driveSpeed);  // a moment's pause, then back up
      // Done when both sensors have seen table for 0.2 s (and we backed at least 0.4 s).
      if (!edgeL && !edgeR) { if (clearSinceMs == 0) clearSinceMs = now; }
      else clearSinceMs = 0;
      if (clearSinceMs != 0 && now - clearSinceMs > 200 && now - stateStartMs > 400) {
        driveSmooth(turnDirection * cfg.turnSpeed, -turnDirection * cfg.turnSpeed);
        faceLook(turnDirection, 0);
        goTo(EDGE_TURN, random(400, 900));
      } else if (stateTimeUp()) {
        startStuck();                                 // backed up 1.5 s and still over an edge
      }
      break;

    case EDGE_TURN:
      if (stateTimeUp()) startIdle();
      break;

    case STUCK:
    case LIFTED:
      if (!edgeL && !edgeR) {                         // on the table, both sensors happy?
        if (clearSinceMs == 0) clearSinceMs = now;
        if (now - clearSinceMs > 1000 && (state == LIFTED || now - stateStartMs > 3000)) {
          say(SND_HAPPY);
          faceMood(MOOD_HAPPY);
          goTo(NOTICE, 1500);
        }
      } else {
        clearSinceMs = 0;
      }
      break;

    case NOTICE:
      if (now - stateStartMs > 1200) faceMood(MOOD_HAPPY);
      if (stateTimeUp()) startIdle();
      break;

    case SLEEP:
    case BROKEN:
      break;
  }

  // 4) Tracks, face and head.
  // Last safety check, after every decision: with an edge under either sensor, the only
  // movement allowed is backing straight away from it.
  if (edgeL || edgeR) {
    bool backingAway = state == EDGE_BACK && motorTarget[0] <= 0 && motorTarget[1] <= 0;
    if (!backingAway && (motorsMoving() || motorTarget[0] != 0 || motorTarget[1] != 0)) stopMotors();
  }
  motorsCheck();     // switches the tracks off if the chip's pins are not what they should be
  motorsUpdate();
  faceUpdate();
  tiltUpdate();
  delay(5);
}
