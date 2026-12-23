// Lesson 10: Dimer Plus - the full robot, using everything the XIAO ESP32S3 Sense can do.
//
// The XIAO has two processor cores. They split the work:
//   core 1 (this file's loop, ~100 times a second): safety, decisions, tracks, face, head
//   core 0 (background tasks): camera vision, microphone, sound, Wi-Fi web page, talking to the other Dimer
//
// What Dimer does:
//   - Wanders the table and never drives off it (edge sensors), backs away and turns from edges
//   - Notices movement with the camera: its eyes follow you, and it turns to look
//   - Chases a coloured ball (teach it the colour from the phone page), and is delighted when it gets there
//   - Sees faces: its eyes find you and it says hello. With "Follow me" on, it turns on the spot to keep facing you
//   - Hears claps: 1 clap = "yes?", 2 claps = dance, 3 claps = good night
//   - Gets tired over time (energy), and sleeps when tired or when the room goes dark
//   - Squeaks when picked up, and is happy when put back down
//   - Greets the other Dimer when it comes near, and they dance together
//   - Phone control: join its Wi-Fi, open http://192.168.4.1 for camera, joystick, buttons and settings
//   - Wireless uploads: Tools > Port shows it as a network port (password theodor-change-me)
//
// Before uploading: Tools > PSRAM > "OPI PSRAM" (the camera needs it).
// Your tuned numbers from lessons 2-7 go in the dimer_settings.h tab, or tune them from the phone.

#include "dimer_config.h"
#include "build_label.h"
#include "esp_ota_ops.h"
#include "esp_sleep.h"
#include "mbedtls/base64.h"
#include "store.h"
#include "expander.h"
#include "motors.h"
#include "tilt.h"
#include "face.h"
static_assert(FACE_RES_PIN == -1, "the servo is still on D2 in this build: the screen must not use it");
#include "sound.h"
#include "mic.h"
#include "vision.h"
#include "net.h"
#include "friends.h"

enum State { IDLE, WANDER, EDGE_BACK, EDGE_TURN, STUCK, LIFTED, NOTICE, SLEEP, CURIOUS, CHASE, SEARCH,
             CAUGHT, DANCE, FRIEND, REMOTE, TEST, BROKEN, FOLLOW };
const char *stateNames[] = { "idle", "wander", "edge: backing up", "edge: turning", "stuck", "lifted", "notice",
                             "sleep", "curious", "chase", "search", "caught ball", "dance", "friend", "remote",
                             "test", "broken", "following you" };

State state = IDLE;
unsigned long stateStartMs = 0, stateLengthMs = 0;
unsigned long clearSinceMs = 0, bothEdgesSinceMs = 0, nextGlanceMs = 0, stillSinceMs = 0;
unsigned long lastBallMs = 0, chaseCooldownUntil = 0, manualTiltUntil = 0, remoteLastMs = 0;
unsigned long darkSinceMs = 0, lightSinceMs = 0, lastBeaconMs = 0, lastStatusMs = 0, lastEnergyMs = 0;
unsigned long friendGreetedMs = 0, edgeTimes[4] = {0, 0, 0, 0};
unsigned long phaseEndMs = 0;     // used by states that have steps (curious turns, dance moves)
int phase = 0;
int turnDirection = 1;            // 1 = right, -1 = left
int edgeCountL = 0, edgeCountR = 0;
float energy = 80;                // 0-100: tired below 10, sleeps it off
bool chaseOn = true, stayOn = true, micOk = false, soundOk = false, friendInvited = false;
float remoteX = 0, remoteY = 0, lastBallX = 0;
bool driveBlocked = false;        // after Stop: ignore the joystick until it has been let go
unsigned long stopMs = 0;
bool edgeL = false, edgeR = false;
int lastLoud = 0;
// Faces. A "person" counts once two face searches in a row found a face (one alone may be a mistake).
bool followOn = false;            // "Follow me" on the page: turn on the spot to keep facing the person
unsigned long lastFaceSeq = 0, personMs = 0, greetMs = 0, clapsOffUntilMs = 0, lastBrokenTryMs = 0;
int faceStreak = 0;
float personX = 0, personY = 0;   // where the person's face is in the picture, -1..1
bool personNew = false, greeted = false;
float followGain = 1.0, followLastX = 0;   // how long a push the tracks need for a turn; learned while following
float followDeadMs = 25, followLiveMs = 0; // start-up time of a push before anything moves (learned), and the turning part of the last push
float followSeenX = 0;                     // where the person was at the last sighting (-1 left edge .. 1 right edge)
int followSearches = 0;                    // search pushes since then
unsigned long followStoppedMs = 0;         // when the last push ended

// ---------- small helpers ----------

// Looks towards something on Dimer's own left or right (x > 0 = Dimer's right, as the camera and the
// tracks count it). faceLook() counts as you see the screen from the front, and Dimer's right is your
// left, so the sign is turned round here, in one place.
void lookAt(float x, float y) { faceLook(-x, y); }

void goTo(State s, unsigned long lengthMs = 0) {
  state = s;
  stateStartMs = millis();
  stateLengthMs = lengthMs;
  clearSinceMs = 0;
  phase = 0;
  phaseEndMs = 0;
  Serial.printf("-> %s\n", stateNames[s]);
}
// true once the time t has passed. Written this way it still works when millis() wraps
// back to 0 after 49 days.
bool timePassed(unsigned long now, unsigned long t) { return (long)(now - t) > 0; }
bool stateTimeUp() { return millis() - stateStartMs >= stateLengthMs; }
void addEnergy(float e) { energy = constrain(energy + e, 0, 100); }
bool awake() { return state != SLEEP && state != BROKEN; }
bool busySafety() { return state == EDGE_BACK || state == EDGE_TURN || state == STUCK || state == LIFTED; }

// ---------- entering each state ----------

void wanderStep(unsigned long now);

bool roaming() { return !stayOn; }      // free mode: "Stay put" is off

bool personHere() { return personMs != 0 && millis() - personMs < 1500; }

void startIdle() {
  stopMotors();
  if (personHere()) faceMood(MOOD_HAPPY);          // somebody is there: keep looking at them
  else { faceMood(MOOD_NORMAL); faceLook(0, 0); }
  if (timePassed(millis(), manualTiltUntil)) tiltTo(0);
  if (roaming()) goTo(IDLE, followOn ? random(1500, 2500) : random(500, 1600));    // free mode: only a short look around
  else goTo(IDLE, random(1500, 5000));
}

void startWander() {
  static const Mood moods[] = { MOOD_NORMAL, MOOD_HAPPY, MOOD_FOCUSED, MOOD_GLEE };
  faceMood(moods[random(4)]);
  if (random(5) == 0) say(random(2) ? SND_BEEP : SND_HAPPY);
  goTo(WANDER, random(4000, 10000));
  wanderStep(millis());
}

// One stretch of a walk: mostly a curve, now and then a quick turn on the spot.
void wanderStep(unsigned long now) {
  int speed = cfg.driveSpeed * (0.85 + 0.15 * energy / 100);   // tired = a little slower
  if (cfg.driveSpeed == 0) {                                   // drive speed 0 means: do not walk at all
    stopMotors();
    phaseEndMs = now + 1000;
  } else if (phase > 0 && random(5) == 0) {
    int way = random(2) ? 1 : -1;
    driveSmooth(way * cfg.turnSpeed, -way * cfg.turnSpeed);
    lookAt(way, 0);
    phaseEndMs = now + random(250, 700);
  } else {
    int curve = random(-50, 51) * min(speed, 150) / 150;        // a slow walk gets a gentle curve
    driveSmooth(speed + curve, speed - curve);
    lookAt(constrain(curve / 50.0, -1.0, 1.0), 0.2);
    phaseEndMs = now + random(900, 2500);
  }
  phase++;
}

void startStuck() {
  stopMotors();
  say(SND_SCARED);
  faceMood(MOOD_SCARED);
  goTo(STUCK);
}

void startEdge(bool left, bool right) {
  stopMotors();
  chaseCooldownUntil = millis() + 5000;         // the ball may be past the edge: leave it for a while
  for (int i = 3; i > 0; i--) edgeTimes[i] = edgeTimes[i - 1];
  edgeTimes[0] = millis();
  if (edgeTimes[3] != 0 && edgeTimes[0] - edgeTimes[3] < 6000) { startStuck(); return; }
  say(SND_SCARED);
  faceMood(MOOD_SCARED);
  faceLook(0, 1);
  if (left && !right) turnDirection = 1;
  else if (right && !left) turnDirection = -1;
  else turnDirection = random(2) ? 1 : -1;
  friendsSend(FE_SCARED, MOOD_SCARED, EDGE_BACK);
  goTo(EDGE_BACK, 1500);
}

void startLifted() {
  stopMotors();
  say(SND_WHEE);
  faceMood(MOOD_SURPRISED);
  faceLook(0, -1);
  tiltTo(TILT_MAX_DEG, 90);
  addEnergy(10);
  goTo(LIFTED);
}

void startNotice(Sound s = SND_QUESTION) {
  stopMotors();
  say(s);
  faceMood(MOOD_SURPRISED);
  faceLook(0, -1);
  tiltTo(TILT_MAX_DEG, 80);
  goTo(NOTICE, 2500);
}

void startSleep(bool dark) {
  stopMotors();
  say(SND_SLEEPY);
  faceMood(dark ? MOOD_ASLEEP : MOOD_SLEEPY);
  faceLook(0, 0.5);
  tiltTo(0, 15);
  goTo(SLEEP);
}

void wakeUp() {
  say(SND_HAPPY);
  faceMood(MOOD_HAPPY);
  addEnergy(20);
  darkSinceMs = 0;
  goTo(NOTICE, 1500);
}

void startChase() {
  say(SND_FOUND);
  faceMood(MOOD_FOCUSED);
  addEnergy(10);
  lastBallMs = millis();
  goTo(CHASE);
}

void startDance(bool tellFriend) {
  stopMotors();
  say(SND_DANCE);
  faceMood(MOOD_HAPPY);
  addEnergy(10);
  if (tellFriend) friendsSend(FE_DANCE, MOOD_HAPPY, DANCE);
  goTo(DANCE, 4000);
}

void startFriend() {
  stopMotors();
  say(SND_FRIEND);
  faceMood(MOOD_LOVE);
  tiltTo(15, 60);
  addEnergy(15);
  friendGreetedMs = millis();
  friendsSend(FE_HELLO, MOOD_LOVE, FRIEND);
  goTo(FRIEND, 3000);
}

void startFollow() {
  stopMotors();
  faceMood(MOOD_HAPPY);
  if (greetMs == 0 || millis() - greetMs > 20000) { say(SND_HELLO); greetMs = millis(); }
  addEnergy(5);
  followLastX = 0;
  followSeenX = personX;
  followSearches = 0;
  followStoppedMs = millis();
  goTo(FOLLOW);
}

void startRemote() {
  if (state != REMOTE) { faceMood(MOOD_FOCUSED); goTo(REMOTE); }
}

// ---------- commands from the phone page ----------

void handleCommand(const NetCommand &c) {
  String n = c.name;
  if (n == "drive") {
    if (millis() - c.atMs > 500) return;        // waited too long in the queue: do not act on it
    bool letGo = c.a == 0 && c.b == 0;
    if (driveBlocked && letGo && millis() - stopMs > 200) driveBlocked = false;
    if (driveBlocked && !letGo) return;
    remoteX = constrain(c.a, -1, 1);
    remoteY = constrain(c.b, -1, 1);
    remoteLastMs = millis();
    if ((remoteX != 0 || remoteY != 0) && state != BROKEN && !busySafety()) startRemote();
  } else if (n == "driving") {                  // motor lock; after unlocking it still stays put
    motorsSetLock(c.a == 0);
    stayOn = true;
    Serial.printf("Driving is %s\n", motorsLocked ? "LOCKED" : "ON");
    if (state != BROKEN && !busySafety()) startIdle();
  }
  else if (n == "say") { if (c.a >= 0 && (int)c.a < (int)SND_COUNT) say((Sound)(int)c.a, true); }
  else if (n == "mood") { if (c.a >= 0 && (int)c.a < (int)MOOD_COUNT) faceMood((Mood)(int)c.a); }
  else if (n == "hello") { if (awake() && !busySafety()) startNotice(SND_HELLO); }
  else if (n == "dance") { if (state != BROKEN && !busySafety()) startDance(true); }
  else if (n == "sleep") { if (state != BROKEN && !busySafety()) startSleep(false); }
  else if (n == "wake") { if (state == SLEEP) wakeUp(); }
  else if (n == "chase") { chaseOn = c.a != 0; }
  else if (n == "stay") { stayOn = c.a != 0; if (state != BROKEN && !busySafety() && (stayOn || state == IDLE)) startIdle(); }
  else if (n == "follow") { followOn = c.a != 0; if (!followOn && state == FOLLOW) startIdle(); }
  else if (n == "stop") { driveBlocked = true; stopMs = millis(); motorsSleep(); soundHush(); remoteX = remoteY = 0; stayOn = true; followOn = false; if (state != BROKEN) startIdle(); }   // stays put until "stay" is switched off
  else if (n == "fixscreen") { if (state != BROKEN) startIdle(); motorsSleep(); faceShiftAndRestart(); }
  else if (n == "camturn") { visionSetTurn(visionTurn + 90); }
  else if (n == "learnball") { visionLearnedHue = -1; visionLearnBall = true; }
  else if (n == "save") { storeSave(); say(SND_BEEP); faceShowText("Settings saved", "", 1500); }
  else if (n == "reset") { motorsSleep(); storeReset(); delay(200); ESP.restart(); }
  else if (n == "restart") { motorsSleep(); delay(200); ESP.restart(); }
  else if (n == "testL" || n == "testR") {
    if (state == BROKEN || busySafety() || edgeL || edgeR) return;   // never test-drive at an edge
    int sp = (c.a < 0 ? -1 : 1) * cfg.turnSpeed;
    if (n == "testL") driveSmooth(sp, 0); else driveSmooth(0, sp);
    faceMood(MOOD_FOCUSED);
    goTo(TEST, 1200);
  }
  else if (n == "setting") {
    int i = (int)c.a;
    if (i < 0 || i >= NET_SETTING_COUNT) return;
    // Never change a track's direction or strength while backing away from an edge: it could drive forward.
    if (!strncmp(netSettings[i].key, "mot", 3)) {
      if (busySafety()) return;
      motorsSleep();
    }
    if (!netApplySetting(i, c.b)) return;
    if (!strncmp(netSettings[i].key, "mot", 3) || !strcmp(netSettings[i].key, "driveSpeed") ||
        !strcmp(netSettings[i].key, "turnSpeed")) {                   // motor settings: stop first
      stopMotors();
      if (state != BROKEN && !busySafety()) startIdle();
    }
    const char *k = netSettings[i].key;
    if (!strcmp(k, "faceRotation")) { tft.setRotation(cfg.faceRotation); faceSendAll = true; }
    if (!strncmp(k, "eye", 3)) faceSetColor(cfg.eyeR, cfg.eyeG, cfg.eyeB);
    if (!strncmp(k, "cam", 3)) visionApplyOrientation();
  }
}

// Type j in the serial monitor: sends one camera picture as text (temp copy only, for checking
// the camera over USB). Only while the motors are locked, because it holds up the loop.
void serialSnapshot() {
  if (!stayOn || motorsMoving() || !visionOk) { Serial.println("No picture: camera off, or Stay put is off"); return; }
  unsigned long askedMs = millis();
  visionStreamClients++;
  while ((long)(visionJpegMs - askedMs) <= 0 && millis() - askedMs < 2000) delay(20);   // wait for a fresh one
  bool fresh = (long)(visionJpegMs - askedMs) > 0;
  unsigned char *b64 = NULL;
  size_t n = 0;
  xSemaphoreTake(visionJpegMutex, portMAX_DELAY);
  if (fresh && visionJpeg && visionJpegLen) {
    size_t cap = ((visionJpegLen + 2) / 3) * 4 + 1;
    b64 = (unsigned char *)ps_malloc(cap);
    if (b64 && mbedtls_base64_encode(b64, cap, &n, visionJpeg, visionJpegLen) != 0) n = 0;
  }
  xSemaphoreGive(visionJpegMutex);
  visionStreamClients--;
  if (!n) Serial.println("No picture: the camera sent nothing");
  else {
    Serial.println("JPEG_BEGIN");
    for (size_t i = 0; i < n; i += 76) { Serial.write(b64 + i, min((size_t)76, n - i)); Serial.println(); delay(1); }
    Serial.println("JPEG_END");
  }
  free(b64);
}


// Type g: sends the grey, upright picture that the face search looks at, as text. For testing the face
// search on a PC with real pictures (tools/face). Only while Dimer stands still, because it holds up the loop.
void serialGray() {
  if (!visionFaceOk || motorsMoving() || followOn) { Serial.println("No grey picture: camera or face search off, or Dimer is moving or following"); return; }
  visionGrayDump = 1;
  for (int i = 0; i < 100 && visionGrayDump != 2; i++) delay(20);
  if (visionGrayDump != 2) { visionGrayDump = 0; Serial.println("No grey picture: the camera sent nothing"); return; }
  int w = visionGrayW, h = visionGrayH;
  Serial.printf("GRAY_BEGIN %d %d\n", w, h);
  unsigned char line[80];
  size_t n = 0;
  for (int i = 0; i < w * h; i += 57) {                    // 57 bytes make one line of 76 letters
    if (mbedtls_base64_encode(line, sizeof(line), &n, visionGray + i, min(57, w * h - i)) != 0) break;
    Serial.write(line, n);
    Serial.println();
    if ((i / 57) % 16 == 15) delay(1);
  }
  Serial.println("GRAY_END");
  visionGrayDump = 0;
}

// ---------- setup ----------

const char *resetReasonName() {           // why Dimer last started; "brownout" = the power dipped
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "power on";
    case ESP_RST_BROWNOUT: return "brownout";
    case ESP_RST_PANIC: return "crash";
    case ESP_RST_TASK_WDT: case ESP_RST_INT_WDT: case ESP_RST_WDT: return "program hung";
    case ESP_RST_SW: return "restart command or update";
    case ESP_RST_USB: return "usb";
    default: return "other";
  }
}
bool loopWatched = false;
RTC_NOINIT_ATTR uint32_t dipMagic;        // these two keep their value over a restart (not over switching off)
RTC_NOINIT_ATTR uint32_t dipCount;

void setup() {
  // First of all, before anything slow: every output of the expander off, motor driver asleep. After a
  // restart in the middle of a drive, the chip would otherwise keep the old direction.
  bool expOk = expanderBegin() && expAllOff();
  tiltBegin();                  // first of all: keep the servo wire quiet
  Serial.begin(115200);
  randomSeed(esp_random());
  // Count starts that came from a power dip ("brownout"). The count lives in a corner of memory that
  // survives a restart, but not switching off.
  if (dipMagic != 0xD1AE2026 || esp_reset_reason() == ESP_RST_POWERON) { dipMagic = 0xD1AE2026; dipCount = 0; }
  if (esp_reset_reason() == ESP_RST_BROWNOUT) dipCount++;
  storeLoad();                  // settings saved from the phone, if any
  netCheckLoadedSettings();     // ...and none of them out of range
  // The expander first: if only the XIAO restarted, its pins may still say "drive". This sets
  // them all low (motor driver asleep) before anything slow happens.
  if (!expOk) expOk = expanderBegin() && expAllOff();   // a second try
  netOnOtaStart = []() { motorsSleep(); if (loopWatched) { disableLoopWDT(); loopWatched = false; } };   // a wireless upload stops the tracks straight away

  faceBegin();
  // The power dipped at 3 starts in a row (each within half a minute): most likely an empty battery. Starting
  // again and again only makes it worse, so say so and sleep until Dimer is switched off and on.
  if (dipCount >= 3) {
    dipCount = 0;
    Serial.println("Power dipped at 3 starts in a row: battery empty? Sleeping until switched off and on.");
    faceShowText("Battery empty?", "Charge me, then off/on", 600000);
    faceUpdate();
    delay(200);
    esp_deep_sleep_start();
  }
  char waking[28];
  snprintf(waking, sizeof(waking), "%s waking up...", cfg.name);
  faceShowText(waking, "", 20000);
  faceUpdate();
  micMuteCheck = []() { return soundRecentlyPlayed(); };   // never hear Dimer's own voice as a clap
  micOk = micBegin();           // microphone first: it needs I2S unit 0
  soundOk = soundBegin();
  if (expOk) expOk = motorsBegin();
  bool camOk = visionBegin();
  if (camOk && !visionFaceOk) Serial.println("Face search off: not enough memory for it");
  if (!camOk) Serial.println("Camera off: check Tools > PSRAM > OPI PSRAM and the camera board.");
  netBegin();
  friendsBegin();

  char line2[28];
  snprintf(line2, sizeof(line2), "http://%s", netIp().c_str());
  faceShowText(netApName, line2, 6000);
  Serial.printf("Wi-Fi: %s (password %s), page: %s\n", netApName, AP_PASSWORD, line2);

  Serial.printf("Build: %s (%s %s), running from %s\n", BUILD_LABEL, __DATE__, __TIME__,
                esp_ota_get_running_partition()->label);
  Serial.printf("Expander %s, sound %s, microphone %s, camera %s, face started\n", expOk ? "OK" : "NOT FOUND",
                soundOk ? "OK" : "FAILED", micOk ? "OK" : "FAILED", camOk ? "OK" : "OFF");
  if (!strlen(cfg.wifiName)) Serial.println("Home Wi-Fi: not set");
  else if (WiFi.status() == WL_CONNECTED) Serial.printf("Home Wi-Fi: connected, %s\n", WiFi.localIP().toString().c_str());
  else Serial.println("Home Wi-Fi: set, but not connected yet");
  Serial.printf("Wireless upload ready as %s.local\n", netHostname);
  Serial.println("Still head: the servo stays plugged in, but its signal is held off");
  Serial.printf("Last start because of: %s\n", resetReasonName());
  Serial.println("Stay put is ON: Dimer does not drive by itself until it is switched off on the page");
  Serial.println("Keys over USB: j = camera picture, g = grey picture for the face search, v = what the camera sees, F = Follow me on/off, f = fix screen");

  if (!expOk) {                 // without the expander we cannot see edges, so never drive
    Serial.println("Expander not found. Dimer will not drive. Check the HEAD wires and the switch. Looking again every 2 s.");
    faceMood(MOOD_DIZZY);
    say(SND_SCARED);
    goTo(BROKEN);
    return;
  }
  say(SND_HELLO);
  faceMood(MOOD_HAPPY);
  tiltTo(15, 40);
  goTo(NOTICE, 1500);
}

// ---------- loop ----------

void loop() {
  unsigned long now = millis();
  netUpdate();
  if (!netOtaActive && !loopWatched) { enableLoopWDT(); loopWatched = true; }   // program hangs for 5 s: restart, tracks off
  if (state != BROKEN && !motorsCheck() && state != STUCK && state != LIFTED) startStuck();
  if (netOtaActive) {                               // a wireless upload is running: hold still
    stopMotors();
    faceShowText("Updating...", "do not switch off", 2000);
    faceUpdate();
    delay(20);
    return;
  }

  if (Serial.available()) {                         // USB key j = one camera picture
    int key = Serial.read();
    if (key == 'j') serialSnapshot();
    if (key == 'f') { motorsSleep(); faceShiftAndRestart(); Serial.println("Screen: one extra clock pulse and a restart"); }   // same as Fix screen
    if (key == 'v') {                                                   // what the camera sees right now
      VisionResult v = visionOk ? visionGet() : VisionResult{};
      bool old = visionFaceMode == 0 || millis() - v.faceMs > 1500;      // no search running: the answer is an old one
      Serial.printf("Vision: camera %s, %d fps, light %d, motion %.3f, ball %d | face search %s, mode %d, %lu done, %d ms each, face %s",
                    visionFresh() ? "OK" : "OFF", v.fps, v.brightness, v.motion, v.ballSeen, visionFaceOk ? "ready" : "off",
                    (int)visionFaceMode, v.faceSeq, v.faceTookMs, old ? "(not looking)" : v.faceSeen ? "SEEN" : "not seen");
      if (v.faceSeen && !old) Serial.printf(" at x %.2f y %.2f, width %.0f %%", v.faceX, v.faceY, v.faceW * 100);
      Serial.printf(" | person %s, follow %s (push x%.2f + %.0f ms), state %s, tracks L %d R %d, edges %d %d\n", personHere() ? "here" : "no",
                    followOn ? "on" : "off", followGain, followDeadMs, stateNames[state], motorSpeedNow[0], motorSpeedNow[1], edgeL, edgeR);
    }
    if (key == 'g') serialGray();                                       // the grey picture the face search uses
    if (key == 'F') { followOn = !followOn; if (!followOn && state == FOLLOW) startIdle(); Serial.printf("Follow me is %s\n", followOn ? "ON" : "off"); }
  }

  NetCommand cmdIn;
  while (netGetCommand(cmdIn)) handleCommand(cmdIn);
  if (__atomic_exchange_n(&netStopAsked, false, __ATOMIC_SEQ_CST)) {   // last, so nothing above undoes it
    NetCommand stopNow = {};
    strlcpy(stopNow.name, "stop", sizeof(stopNow.name));
    handleCommand(stopNow);
  }

  VisionResult vis = visionOk ? visionGet() : VisionResult{};
  if (vis.frameMs && millis() - vis.frameMs > 400) {      // old picture (camera stalled): trust nothing in it
    vis.ballSeen = false;
    vis.motion = 0;
  }
  if (motorsMoving()) stillSinceMs = now;
  bool visionSteady = vis.frameMs > stillSinceMs + 300;   // picture taken while Dimer was still
  if (dipCount && now > 30000) dipCount = 0;              // half a minute without a power dip: all is well

  // Faces. Only pictures taken while Dimer stood still count (a moving picture is blurred).
  bool lookForFace = visionOk && (state == IDLE || state == FOLLOW || state == NOTICE || state == BROKEN);
  visionFaceMode = !lookForFace ? 0 : (followOn || state == FOLLOW) ? 2 : 1;
  personNew = false;
  if (vis.faceSeq != lastFaceSeq) {
    lastFaceSeq = vis.faceSeq;
    bool fresh = millis() - vis.faceMs < 1500;
    if (!vis.faceSeen || !fresh) faceStreak = 0;
    else if ((long)(vis.faceMs - stillSinceMs) > 150) {
      faceStreak++;
      // The first sighting needs two searches in a row. Someone seen a moment ago is trusted at once,
      // and so is anyone while following (Dimer is then looking for the person it just lost).
      if (faceStreak >= 2 || state == FOLLOW || (personMs != 0 && now - personMs < 3000)) {
        personMs = now; personX = vis.faceX; personY = vis.faceY; personNew = true;
      }
    }
  }

  // 1) Safety: edge sensors (two readings in a row; losing the chip counts at once).
  if (state != BROKEN) {
    bool rawL, rawR;
    bool chipOk = edgesRead(rawL, rawR);
    edgeCountL = rawL ? edgeCountL + 1 : 0;
    edgeCountR = rawR ? edgeCountR + 1 : 0;
    edgeL = edgeCountL >= 2 || !chipOk;
    edgeR = edgeCountR >= 2 || !chipOk;

    // Lost the chip: we cannot see the table any more. Stop and wait (never back up blind)
    // until it answers again and shows table under both sensors for a second.
    if (!chipOk && state != STUCK && state != LIFTED) startStuck();

    // The chip was silent for a while and answers again: the power board was switched off and on with
    // the USB cable in. The screen lost its power too, so it must be started again or it stays dark.
    static unsigned long chipLostMs = 0;
    if (!chipOk) { if (chipLostMs == 0) chipLostMs = now; }
    else if (chipLostMs != 0) {
      if (now - chipLostMs > 500) { motorsSleep(); faceRestart(); Serial.println("Power board is back: screen started again"); }
      chipLostMs = 0;
    }

    // Only real sensor readings count as "lifted". Without the chip (board switched off, USB still in) it
    // stays STUCK: otherwise "scared" and "whee" set each other off without end.
    if (chipOk && edgeL && edgeR) {
      if (bothEdgesSinceMs == 0) bothEdgesSinceMs = now;
      if (now - bothEdgesSinceMs > 300 && state != LIFTED && state != TEST &&
          (state != EDGE_BACK || now - bothEdgesSinceMs > 900)) startLifted();   // picked up while backing away, too
    } else bothEdgesSinceMs = 0;

    bool movingForward = state == WANDER || state == EDGE_TURN || state == CHASE || state == SEARCH ||
                         state == CURIOUS || (state == DANCE && !stayOn) || state == FRIEND ||
                         (state == FOLLOW && phase == 1);       // following: only while it is turning
    if (movingForward && (edgeL || edgeR)) startEdge(edgeL, edgeR);
  }

  // 2) Ears: claps, and ignore Dimer's own voice.
  micMuted = soundRecentlyPlayed();
  lastLoud = max((int)(lastLoud * 0.8), micOk ? micLoudness() : 0);
  int claps = micOk ? micTakeClaps() : 0;
  if (claps == 1 && motorsMoving()) claps = 0;      // a bump or motor noise: only 2 or 3 claps count while driving
  // Steady noise looks like clapping. At most one reaction in 4 s, and after 6 in a minute no more
  // clap reactions for a minute.
  static unsigned long clapTimes[6] = {0}, lastClapMs = 0;
  static int clapAt = 0;
  bool clapsOff = clapsOffUntilMs != 0 && !timePassed(now, clapsOffUntilMs);
  if (!clapsOff) clapsOffUntilMs = 0;
  if (clapsOff || (lastClapMs != 0 && now - lastClapMs < 4000)) claps = 0;
  if (claps > 0) {
    if (clapTimes[clapAt] != 0 && now - clapTimes[clapAt] < 60000) {
      clapsOffUntilMs = now + 60000;
      if (clapsOffUntilMs == 0) clapsOffUntilMs = 1;
      memset(clapTimes, 0, sizeof(clapTimes));
      claps = 0;
      Serial.println("Too noisy: claps are ignored for a minute");
    } else { clapTimes[clapAt] = lastClapMs = now; clapAt = (clapAt + 1) % 6; }
  }
  if (claps > 0 && state != BROKEN && !busySafety()) {
    addEnergy(15);
    if (claps >= 3) startSleep(false);
    else if (state == SLEEP) wakeUp();
    else if (claps == 2) startDance(true);
    else startNotice();
  }

  // 3) Friend (the other Dimer).
  if (now - lastBeaconMs > 2000) { friendsSend(FE_BEACON, faceMoodNow, state); lastBeaconMs = now; }
  int fe = __atomic_exchange_n(&friendEventIn, -1, __ATOMIC_SEQ_CST);   // take and clear in one step
  if (fe == FE_DANCE && awake() && !busySafety() && state != REMOTE) startDance(false);
  bool canGreet = (state == IDLE || state == WANDER || state == CURIOUS) && !stayOn;
  if (friendNearby() && canGreet && (friendGreetedMs == 0 || now - friendGreetedMs > 60000)) startFriend();

  // 4) Energy, and the room light.
  if (now - lastEnergyMs > 1000) {
    lastEnergyMs = now;
    if (state == SLEEP) addEnergy(roaming() ? 1.5 : 0.5);
    else if (state != BROKEN) addEnergy(-0.06);       // about 25 minutes from full to empty
  }
  if (!vis.frameMs || millis() - vis.frameMs > 1000) darkSinceMs = lightSinceMs = 0;   // no fresh picture: do not guess
  else if (visionOk) {
    bool dark = vis.brightness < cfg.darkLevel;
    bool light = vis.brightness > cfg.darkLevel + 15;
    darkSinceMs = dark ? (darkSinceMs ? darkSinceMs : now) : 0;
    lightSinceMs = light ? (lightSinceMs ? lightSinceMs : now) : 0;
  }

  // 5) Learned ball colour arrived?
  if (visionLearnedHue != -1) {
    char l2[28];
    if (visionLearnedHue >= 0) {
      cfg.ballHue = visionLearnedHue;
      snprintf(l2, sizeof(l2), "colour %d. Save to keep.", cfg.ballHue);
      faceShowText("Got the ball colour!", l2, 2500);
      say(SND_FOUND);
    } else {
      faceShowText("No colour seen.", "Hold it closer.", 2500);
      say(SND_QUESTION);
    }
    visionLearnedHue = -1;
  }

  // 6) A small step of the current state.
  now = millis();                // fresh time: the steps above may have just changed state
  switch (state) {
    case IDLE: {
      bool canMove = !stayOn;
      if (chaseOn && canMove && vis.ballSeen && timePassed(now, chaseCooldownUntil)) { startChase(); break; }
      if (personHere()) {                                       // a face: look at it, and say hello
        lookAt(personX, personY * 0.7);
        nextGlanceMs = now + 1200;
        if (followOn) { startFollow(); break; }
        if (!greeted) {
          greeted = true;
          faceMood(MOOD_HAPPY);
          if (greetMs == 0 || now - greetMs > 30000) { say(SND_HELLO); greetMs = now; }
        }
      } else if (visionSteady && vis.motion > 0.015) {          // something moved: look at it
        lookAt(vis.motionX, vis.motionY * 0.7);
        nextGlanceMs = now + 1500;
        if (vis.motionY < -0.4 && timePassed(now, manualTiltUntil)) tiltTo(18, 40);   // movement up high: a person?
        if (canMove && vis.motion > 0.05 && fabs(vis.motionX) > 0.4) {
          turnDirection = vis.motionX > 0 ? 1 : -1;
          faceMood(MOOD_SURPRISED);
          goTo(CURIOUS, 6000);
          break;
        }
      } else if (timePassed(now, nextGlanceMs)) {
        faceLook(random(-10, 11) / 10.0, random(-5, 6) / 10.0);
        if (random(5) == 0 && timePassed(now, manualTiltUntil)) tiltTo(random(0, 15), 30);
        nextGlanceMs = now + random(800, 2500);
      }
      if (greeted && !personHere() && now - personMs > 4000) { greeted = false; faceMood(MOOD_NORMAL); }   // they left
      if (energy < 10) { startSleep(false); break; }
      if (darkSinceMs && now - darkSinceMs > 5000) { startSleep(true); break; }
      if (stateTimeUp()) {
        if (canMove && random(100) < 92) startWander();
        else { if (random(3) == 0) say(random(2) ? SND_BEEP : SND_QUESTION); startIdle(); }
      }
      break;
    }

    case WANDER:
      if (chaseOn && vis.ballSeen && timePassed(now, chaseCooldownUntil)) startChase();
      else if (stateTimeUp()) startIdle();
      else if (timePassed(now, phaseEndMs)) wanderStep(now);
      break;

    case CURIOUS:
      // Turn a little towards the movement, stop and look again. Up to 4 times.
      if (phase % 2 == 0) {                                    // turning
        if (phaseEndMs == 0) {
          phaseEndMs = now + 150 + (unsigned long)(fabs(vis.motionX) * 300);
          driveSmooth(turnDirection * cfg.turnSpeed, -turnDirection * cfg.turnSpeed);
        } else if (timePassed(now, phaseEndMs)) { stopMotors(); phase++; phaseEndMs = now + 900; }
      } else {                                                 // looking
        if (visionSteady && vis.motion > 0.015) lookAt(vis.motionX, vis.motionY * 0.7);
        if (timePassed(now, phaseEndMs)) {
          if (phase < 7 && visionSteady && vis.motion > 0.03 && fabs(vis.motionX) > 0.35) {
            turnDirection = vis.motionX > 0 ? 1 : -1;
            phase++; phaseEndMs = 0;
          } else startIdle();
        }
      }
      if (chaseOn && vis.ballSeen && timePassed(now, chaseCooldownUntil)) startChase();
      else if (stateTimeUp()) startIdle();
      break;

    case CHASE:
      if (stayOn || !chaseOn) { startIdle(); break; }
      if (vis.ballSeen) {
        lastBallMs = now;
        lastBallX = vis.ballX;
        lookAt(vis.ballX, vis.ballY * 0.7);
        if (timePassed(now, manualTiltUntil)) tiltTo(vis.ballY < -0.5 ? 15 : 0, 30);
        if (vis.ballSize > 0.10) {                              // close enough: got it!
          stopMotors();
          say(SND_LOVE);
          faceMood(MOOD_LOVE);
          addEnergy(15);
          chaseCooldownUntil = now + 10000;
          goTo(CAUGHT, 2500);
          break;
        }
        int speed = cfg.driveSpeed * (vis.ballSize < 0.03 ? 1.0 : 0.7);
        if (fabs(vis.ballX) > 0.6) {                            // far to one side: turn on the spot
          int t = (vis.ballX > 0 ? 1 : -1) * cfg.turnSpeed * 0.8;
          driveSmooth(t, -t);
        } else {
          int steer = vis.ballX * speed * 0.8;
          driveSmooth(speed + steer, speed - steer);
        }
      } else if (now - lastBallMs > 700) {
        turnDirection = lastBallX >= 0 ? 1 : -1;
        faceMood(MOOD_NORMAL);
        goTo(SEARCH, 3000);
      } else if (now - lastBallMs > 250) stopMotors();          // ball gone, or the camera stalled: wait, do not drive on blind
      break;

    case SEARCH:                                               // spin slowly where the ball was last seen
      driveSmooth(turnDirection * cfg.turnSpeed * 0.6, -turnDirection * cfg.turnSpeed * 0.6);
      lookAt(turnDirection, 0);
      if (vis.ballSeen) { faceMood(MOOD_FOCUSED); lastBallMs = now; goTo(CHASE); }
      else if (stateTimeUp()) { say(SND_QUESTION); chaseCooldownUntil = now + 4000; startIdle(); }
      break;

    case CAUGHT:
      if (now - stateStartMs < 1200) tiltTo((now / 250) % 2 ? 15 : 0, 120);   // happy nods
      if (stateTimeUp()) startIdle();
      break;

    case DANCE: {
      // Every 250 ms a new move: wiggle, wiggle, nod, spin...
      static const int8_t moves[][3] = {   // left, right (x cfg.turnSpeed/100), head
        {100, -100, 0}, {-100, 100, 20}, {100, -100, 0}, {-100, 100, 20},
        {0, 0, 25}, {0, 0, 0}, {0, 0, 25}, {0, 0, 0},
        {100, -100, 10}, {100, -100, 10}, {100, -100, 10}, {100, -100, 10},
        {-100, 100, 0}, {100, -100, 20}, {0, 0, 0}, {0, 0, 25} };
      int step = (now - stateStartMs) / 250;
      if (step != phase || phaseEndMs == 0) {
        phase = step;
        phaseEndMs = 1;
        if (step < 16) {
          if (stayOn) stopMotors();                   // two claps while staying put: dance with the face only
          else driveSmooth(moves[step][0] * cfg.turnSpeed / 100, moves[step][1] * cfg.turnSpeed / 100);
          tiltTo(moves[step][2], 150);
          faceMood(step % 4 < 2 ? MOOD_HAPPY : MOOD_LOVE);
          faceLook((step % 2) ? 0.8 : -0.8, 0);
        }
      }
      if (stateTimeUp()) { stopMotors(); say(SND_HAPPY); startIdle(); }
      break;
    }

    case FRIEND:
      if (now - stateStartMs < 1200) {                         // a happy wiggle hello
        int w = ((now - stateStartMs) / 200) % 2 ? 1 : -1;
        driveSmooth(w * cfg.turnSpeed * 0.7, -w * cfg.turnSpeed * 0.7);
      } else stopMotors();
      faceLook(sin(now / 300.0) * 0.6, 0);
      if (stateTimeUp()) startIdle();
      break;

    case FOLLOW: {
      // Turn on the spot towards the person: a short push, stop, look again. Never drives forward.
      if (!followOn) { startIdle(); break; }
      if (phase == 1) {                                        // pushing: wait for it to end
        if (timePassed(now, phaseEndMs)) { stopMotors(); phase = 0; followStoppedMs = now; }
        break;
      }
      int way = 0;                                             // which way to push now: 1 right, -1 left, 0 not at all
      long pushMs = 0;
      if (personNew) {
        // Learn how long a push this floor needs, from how far the last one really turned Dimer:
        // 1 = the person is now exactly in the middle, 2 = as far out on the other side, 0 = nothing moved.
        // A push has two parts: a start-up time in which nothing moves yet (followDeadMs), and the time
        // the tracks really turn (followGain). Each is learned from what it explains.
        if (followLastX != 0 && now - followStoppedMs < 2000) {
          float done = (followLastX - personX) / followLastX;
          if (done < 0.15) followDeadMs = min(150.0f, followDeadMs + 15);    // nothing moved: starting takes longer
          else {
            if (done > 1.3 && followLiveMs < 25) followDeadMs = max(0.0f, followDeadMs - 10);
            followGain *= constrain(0.8f / done, 0.7f, 1.3f);                // aim a little short of the middle
          }
          followGain = constrain(followGain, 0.3, 3.0);
        }
        followLastX = 0;
        followSeenX = personX;
        followSearches = 0;
        lookAt(personX, personY * 0.7);
        if (fabs(personX) > 0.18) {                            // off to one side: turn that way
          way = personX > 0 ? 1 : -1;
          followLiveMs = followGain * fabs(personX) * 120;
          pushMs = followDeadMs + followLiveMs;
          followLastX = personX;
          faceMood(MOOD_FOCUSED);
        } else faceMood(now - stateStartMs > 1500 ? MOOD_LOVE : MOOD_HAPPY);   // looking right at you
      } else if (now - personMs > 1500 && now - followStoppedMs > 1200) {
        // No face for a moment. Mostly the person is still there and the search just missed them (they
        // looked away, a hand was in front), so Dimer waits. Only when they were last seen near the side of
        // the picture have they probably stepped out there: look that way, twice at most. If Dimer's own turn
        // came just before, it may have turned too far: then it first looks back, and pushes less next time.
        int side = followSeenX > 0 ? 1 : -1;
        bool turnedFirst = followLastX != 0;
        int plan[3] = { turnedFirst ? -side : side, side, turnedFirst ? side : 0 };
        bool calm = vis.frameMs > stillSinceMs + 700;          // the picture has settled since the last push
        if (fabs(followSeenX) > 0.35 && followSearches < 3 && plan[followSearches] != 0) {
          if (turnedFirst && followSearches == 0) followGain = max(0.3f, followGain * 0.7f);
          way = plan[followSearches++];
        } else if (calm && vis.motion > 0.03 && fabs(vis.motionX) > 0.4) way = vis.motionX > 0 ? 1 : -1;   // someone moving at one side
        if (way) {
          pushMs = followDeadMs + followGain * 70;
          faceMood(MOOD_SURPRISED);
          lookAt(way, 0);
        }
      }
      if (way) {
        // Start at a good part of the turning speed at once. Creeping up from zero, the tracks first stick
        // and then jump, and no push length fits.
        int v = cfg.turnSpeed;
        drive(way * (v * 6 / 10), -way * (v * 6 / 10));
        driveSmooth(way * v, -way * v);
        phase = 1;
        phaseEndMs = now + constrain(pushMs, 25L, 250L);
      }
      if (now - personMs > 8000) { say(SND_QUESTION); startIdle(); }           // lost you
      break;
    }

    case REMOTE: {
      if (now - remoteLastMs > 600 && (remoteX != 0 || remoteY != 0)) {   // phone stopped sending: stop now
        remoteX = remoteY = 0;
        stopMotors();
      }
      int l = (remoteY + remoteX * 0.7) * 255;
      int r = (remoteY - remoteX * 0.7) * 255;
      if ((edgeL || edgeR) && (l > 0 || r > 0)) {              // at an edge: only straight or curved backwards
        if (motorsMoving()) { say(SND_SCARED); faceMood(MOOD_SCARED); }
        l = r = 0;
        stopMotors();
      } else if (l != 0 || r != 0) faceMood(MOOD_FOCUSED);
      driveSmooth(constrain(l, -255, 255), constrain(r, -255, 255));
      lookAt(remoteX, -remoteY * 0.5);
      if (now - remoteLastMs > 10000) startIdle();             // 10 s without the joystick: back to normal
      break;
    }

    case EDGE_BACK:
      if (now - stateStartMs > 150) driveSmooth(-cfg.driveSpeed, -cfg.driveSpeed);
      if (!edgeL && !edgeR) { if (clearSinceMs == 0) clearSinceMs = now; }
      else clearSinceMs = 0;
      if (clearSinceMs && now - clearSinceMs > 200 && now - stateStartMs > 400) {
        driveSmooth(turnDirection * cfg.turnSpeed, -turnDirection * cfg.turnSpeed);
        lookAt(turnDirection, 0);
        goTo(EDGE_TURN, random(400, 900));
      } else if (stateTimeUp()) startStuck();
      break;

    case EDGE_TURN:
      if (stateTimeUp()) { if (roaming()) startWander(); else startIdle(); }
      break;

    case STUCK:
    case LIFTED:
      if (!edgeL && !edgeR) {
        if (clearSinceMs == 0) clearSinceMs = now;
        if (now - clearSinceMs > 1000 && (state == LIFTED || now - stateStartMs > 3000)) {
          say(SND_HAPPY);
          faceMood(MOOD_HAPPY);
          goTo(NOTICE, 1500);
        }
      } else clearSinceMs = 0;
      break;

    case NOTICE:
      if (now - stateStartMs > 1200) faceMood(MOOD_HAPPY);
      if (stateTimeUp()) startIdle();
      break;

    case SLEEP: {
      bool rested = energy >= (roaming() ? 70 : 100) && !darkSinceMs;   // free mode: a short nap
      bool lightsOn = faceMoodNow == MOOD_ASLEEP && lightSinceMs && now - lightSinceMs > 3000 && energy > 30;
      if (rested || lightsOn) wakeUp();
      break;
    }

    case TEST:
      if (stateTimeUp()) startIdle();
      break;

    case BROKEN:
      // The power board did not answer at the start. Ask again every 2 s: if it was only switched on
      // late (or a wire was put back), Dimer comes to life without a restart.
      if (now - lastBrokenTryMs > 2000) {
        lastBrokenTryMs = now;
        if (expanderBegin() && expAllOff() && motorsBegin()) {
          Serial.println("Expander found: Dimer is ready");
          faceRestart();                                         // the screen was without power too
          edgeCountL = edgeCountR = 0;
          bothEdgesSinceMs = 0;
          say(SND_HAPPY);
          faceMood(MOOD_HAPPY);
          goTo(NOTICE, 1500);
        }
      }
      break;
  }

  // 7) Last safety check, after every decision above: with an edge under either sensor, the
  //    only movement allowed is backing straight away from it.
  if ((edgeL || edgeR) && state != BROKEN) {
    // (by itself in EDGE_BACK, or with the joystick pulled back)
    bool backingAway = (state == EDGE_BACK || state == REMOTE) && motorTarget[0] <= 0 && motorTarget[1] <= 0;
    if (!backingAway && (motorsMoving() || motorTarget[0] != 0 || motorTarget[1] != 0)) stopMotors();
  }

  // 8) Tracks, face, head.
  motorsUpdate();
  faceRowsPerCall = motorsMoving() ? 20 : 80;      // driving: short screen updates, so the edges are checked more often
  faceUpdate();

  // 9) Tell the phone page what is going on (5 times a second).
  if (now - lastStatusMs > 200) {
    lastStatusMs = now;
    static char j[1000];
    int len = snprintf(j, sizeof(j),
      "{\"state\":\"%s\",\"mood\":\"%s\",\"energy\":%d,\"edgeL\":%d,\"edgeR\":%d,\"loud\":%d,"
      "\"light\":%d,\"motion\":%.3f,\"ball\":%d,\"ballX\":%.2f,\"ballSize\":%.3f,"
      "\"motL\":%d,\"motR\":%d,\"friend\":\"%s\",\"friendRssi\":%d,\"cam\":%d,\"fps\":%d,"
      "\"face\":%d,\"faceX\":%.2f,\"faceY\":%.2f,\"faceW\":%.2f,\"faceH\":%.2f,\"faceMs\":%d,\"look\":%d,\"follow\":%d,\"quiet\":%d,\"ears\":%d,"
      "\"chase\":%d,\"stay\":%d,\"driving\":%d,\"build\":\"%s\",\"part\":\"%s\",\"up\":%lu,\"heap\":%u,\"reset\":\"%s\",\"faults\":%d,\"camturn\":%d,\"rssi\":%d,\"channel\":%d,\"ip\":\"%s\"}",
      stateNames[state], moodNames[faceMoodNow], (int)energy, edgeL, edgeR, lastLoud,
      vis.brightness, vis.motion, vis.ballSeen, vis.ballX, vis.ballSize,
      motorSpeedNow[0], motorSpeedNow[1], friendNearby() ? friendName : "", (int)friendRssi, visionFresh(), vis.fps,
      vis.faceSeen && visionFaceMode > 0 && millis() - vis.faceMs < 1500, vis.faceX, vis.faceY, vis.faceW, vis.faceH, vis.faceTookMs,
      (int)visionFaceMode, followOn, (int)((soundQuietLeftMs() + 999) / 1000), clapsOffUntilMs == 0,
      chaseOn, stayOn, !motorsLocked, BUILD_LABEL, esp_ota_get_running_partition()->label, now / 1000, (unsigned)ESP.getFreeHeap(), resetReasonName(), motorFaults, visionTurn, WiFi.status() == WL_CONNECTED ? (int)WiFi.RSSI() : 0, (int)WiFi.channel(), netIp().c_str());
    if (len > 0 && len < (int)sizeof(j)) netSetStatus(j);     // never a cut-off (broken) status
  }
  delay(5);
}
