// Dimer's voice: little robot chirps through the MAX98357A amplifier (I2S).
// Sounds play in the background, so the robot keeps checking its edge sensors while it talks.
// Use: soundBegin() once, then say(SND_HAPPY) etc.
#pragma once
#include <ESP_I2S.h>
#include "dimer_v2_pins.h"
#include "dimer_config.h"

enum Sound { SND_BEEP, SND_HELLO, SND_HAPPY, SND_QUESTION, SND_SCARED, SND_SLEEPY, SND_WHEE,
             SND_LOVE, SND_DANCE, SND_FRIEND, SND_FOUND, SND_COUNT };
const char *soundNames[] = { "beep", "hello", "happy", "question", "scared", "sleepy", "whee",
                             "love", "dance", "friend", "found" };

#define SOUND_RATE 16000
// Start the microphone (if you use it) BEFORE the speaker: the microphone needs I2S unit 0,
// and each I2SClass takes the first free unit when it begins.
I2SClass speaker;
QueueHandle_t soundQueue = NULL;
volatile bool soundPlaying = false;
volatile unsigned long soundLastEndMs = 0;
float soundPhase = 0;

// One "syllable" of Dimer's voice: a pitch glide with a soft start and a gentle fade.
// curve > 1 holds the start pitch longer, then swoops; curve < 1 swoops first, then settles.
// wobble adds a little vibrato (in Hz), which sounds alive on longer notes.
void chirp(float startHz, float endHz, int ms, float curve = 1.0, float wobble = 0) {
  const int CHUNK = 128;
  int16_t buf[CHUNK];
  int total = SOUND_RATE * ms / 1000;
  int attack = SOUND_RATE * 4 / 1000;                     // 4 ms soft start: no click
  int release = min(total / 3, SOUND_RATE * 25 / 1000);   // up to 25 ms fade at the end
  // Settings use 0-10000; full scale is 32767. The x2.2 keeps 10000 just below clipping.
  float amp = cfg.soundVolume * 2.2f / 1.25f;
  float ratio = endHz / startHz;
  for (int i = 0; i < total; i += CHUNK) {
    int n = min(CHUNK, total - i);
    for (int k = 0; k < n; k++) {
      int s = i + k;
      float t = (float)s / total;
      // Glide on a musical (log) scale, so up and down slides sound even.
      float hz = startHz * powf(ratio, powf(t, curve));
      if (wobble > 0) hz += wobble * sinf(2 * PI * 7.0f * s / SOUND_RATE);   // 7 Hz vibrato
      soundPhase += 2 * PI * hz / SOUND_RATE;
      if (soundPhase > 2 * PI) soundPhase -= 2 * PI;
      float env = 1.0f - 0.25f * t;                         // slight fade across the note
      if (s < attack) env *= (float)s / attack;
      if (total - s < release) {
        float r = (float)(total - s) / release;
        env *= r * r;                                       // smooth tail
      }
      // A pure sine plus a soft second harmonic: rounder and "cuter" than a bare beep.
      float v = sinf(soundPhase) + 0.25f * sinf(2 * soundPhase);
      buf[k] = (int16_t)(v * amp * env);
    }
    speaker.write((uint8_t *)buf, n * sizeof(int16_t));
  }
}

void playSilence(int ms) {
  int16_t buf[128] = {0};
  int total = SOUND_RATE * ms / 1000;
  for (int i = 0; i < total; i += 128) speaker.write((uint8_t *)buf, sizeof(buf));
}

// Kept so older lessons still compile: a plain straight slide.
void playSweep(float startHz, float endHz, int ms) { chirp(startHz, endHz, ms); }

// Short, bouncy note followed by a tiny gap, for little tunes.
void blip(float hz, int ms, int gap = 25) { chirp(hz * 0.94f, hz, ms, 0.4f); playSilence(gap); }

// Every sound is built from chirps. Pitches sit between 700 and 3000 Hz,
// where a small speaker is clearest.
void playSound(int s) {
  switch (s) {
    case SND_BEEP:      // a tiny "bip"
      chirp(1900, 2100, 60, 0.5); break;
    case SND_HELLO:     // "hi-hi!" rising, friendly
      chirp(1100, 1700, 90, 0.6); playSilence(35);
      chirp(1300, 2300, 150, 0.7, 25); break;
    case SND_HAPPY:     // three bouncy hops up
      blip(1400, 60); blip(1750, 60); chirp(2000, 2600, 130, 0.5, 30); break;
    case SND_QUESTION:  // "hm?" holds, then curls up at the end
      chirp(1100, 1150, 110); playSilence(20); chirp(1150, 2200, 220, 2.5); break;
    case SND_SCARED:    // quick wobbly yelp down, twice
      chirp(2800, 1500, 110, 0.5, 60); playSilence(40); chirp(2600, 1300, 140, 0.5, 60); break;
    case SND_SLEEPY:    // slow yawn: up a little, then a long sigh down
      chirp(900, 1200, 180, 0.6); chirp(1200, 650, 520, 1.6, 12); break;
    case SND_WHEE:      // big swoop up with a happy wobble on top
      chirp(800, 2700, 380, 1.8); chirp(2700, 2500, 160, 1.0, 45); break;
    case SND_LOVE:      // two soft "oo-ooh" coos
      chirp(1300, 1700, 140, 0.5); chirp(1700, 1250, 200, 1.4, 15); playSilence(70);
      chirp(1300, 1700, 140, 0.5); chirp(1700, 1100, 280, 1.4, 15); break;
    case SND_DANCE:     // a little bouncy tune
      blip(1319, 90); blip(1568, 90); blip(1976, 90); blip(1568, 90);
      blip(2093, 90); chirp(2349, 2637, 200, 0.4, 35); break;
    case SND_FRIEND:    // excited "hey! hey! yay!"
      chirp(1200, 1800, 80, 0.5); playSilence(40); chirp(1200, 1800, 80, 0.5); playSilence(40);
      chirp(1500, 2600, 220, 0.6, 35); break;
    case SND_FOUND:     // "ta-da!" up, with a quick sparkle
      blip(1568, 70, 15); chirp(2093, 2500, 160, 0.4, 40); break;
  }
  playSilence(30);
}

void soundTask(void *) {
  int s;
  for (;;) {
    if (xQueueReceive(soundQueue, &s, portMAX_DELAY)) {
      soundPlaying = true;
      playSound(s);
      soundLastEndMs = millis();
      soundPlaying = uxQueueMessagesWaiting(soundQueue) > 0;   // still more sounds waiting?
    }
  }
}

bool soundBegin() {
  speaker.setPins(PIN_I2S_BCLK, PIN_I2S_WS, PIN_I2S_DOUT);
  if (!speaker.begin(I2S_MODE_STD, SOUND_RATE, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO)) return false;
  soundQueue = xQueueCreate(1, sizeof(int));
  if (!soundQueue) return false;
  if (xTaskCreatePinnedToCore(soundTask, "sound", 4096, NULL, 2, NULL, 0) != pdPASS) return false;
  return true;
}

// asked = true: somebody tapped it on the phone page. Dimer's own sounds have limits, so nothing can make
// it scream: at most one a second, and after 12 sounds in 30 s it rests its voice for 20 s.
#define SOUND_BURST 12
unsigned long soundRecent[SOUND_BURST] = {0}, soundLastSaidMs = 0, soundQuietUntilMs = 0;
int soundRecentAt = 0;
bool soundQuiet = false;

// How long the voice still rests, in ms (0 = not resting).
unsigned long soundQuietLeftMs() {
  if (!soundQuiet) return 0;
  long left = (long)(soundQuietUntilMs - millis());
  if (left <= 0) { soundQuiet = false; return 0; }
  return (unsigned long)left;
}

void say(Sound s, bool asked = false) {
  if (soundQueue == NULL) return;   // the speaker did not start: stay quiet instead of crashing
  unsigned long now = millis();
  if (!asked) {
    if (soundQuietLeftMs() > 0) return;
    if (soundLastSaidMs != 0 && now - soundLastSaidMs < 1000) return;
    if (soundRecent[soundRecentAt] != 0 && now - soundRecent[soundRecentAt] < 30000) {
      soundQuiet = true;
      soundQuietUntilMs = now + 20000;
      memset(soundRecent, 0, sizeof(soundRecent));
      Serial.println("Too many sounds: resting the voice for 20 s");
      return;
    }
    soundRecent[soundRecentAt] = now;
    soundRecentAt = (soundRecentAt + 1) % SOUND_BURST;
    soundLastSaidMs = now;
  }
  int v = s;
  // Count as "playing" from this moment, so the microphone ignores it from the very start.
  soundPlaying = true;
  xQueueOverwrite(soundQueue, &v);  // only the newest sound waits: they never pile up
}

void soundHush() { if (soundQueue) xQueueReset(soundQueue); }   // forget sounds still waiting

// True while a sound plays and for a short moment after (so the microphone ignores Dimer's own voice).
bool soundRecentlyPlayed(unsigned long ms = 1500) {
  return soundPlaying || millis() - soundLastEndMs < ms;
}
