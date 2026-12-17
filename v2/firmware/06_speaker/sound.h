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

// Plays a tone that slides from startHz to endHz over ms milliseconds.
void playSweep(float startHz, float endHz, int ms) {
  const int CHUNK = 128;
  int16_t buf[CHUNK];
  int total = SOUND_RATE * ms / 1000;
  int fade = SOUND_RATE / 200;                    // 5 ms fade in and out, so it does not click
  for (int i = 0; i < total; i += CHUNK) {
    int n = min(CHUNK, total - i);
    for (int k = 0; k < n; k++) {
      int s = i + k;
      float hz = startHz + (endHz - startHz) * s / total;
      soundPhase += 2 * PI * hz / SOUND_RATE;
      if (soundPhase > 2 * PI) soundPhase -= 2 * PI;
      float env = 1.0;
      if (s < fade) env = (float)s / fade;
      if (total - s < fade) env = (float)(total - s) / fade;
      buf[k] = (int16_t)(sin(soundPhase) * cfg.soundVolume * env);
    }
    speaker.write((uint8_t *)buf, n * sizeof(int16_t));
  }
}

void playSilence(int ms) {
  int16_t buf[128] = {0};
  int total = SOUND_RATE * ms / 1000;
  for (int i = 0; i < total; i += 128) speaker.write((uint8_t *)buf, sizeof(buf));
}

void playNote(float hz, int ms) { playSweep(hz, hz, ms); playSilence(20); }

void playSound(int s) {
  switch (s) {
    case SND_BEEP:     playSweep(1200, 1200, 80); break;
    case SND_HELLO:    playSweep(600, 1200, 120); playSilence(40); playSweep(900, 1600, 160); break;
    case SND_HAPPY:    playSweep(900, 1400, 80); playSweep(1400, 1100, 80); playSweep(1100, 1800, 120); break;
    case SND_QUESTION: playSweep(700, 700, 90); playSweep(700, 1500, 200); break;
    case SND_SCARED:   playSweep(2000, 700, 120); playSilence(30); playSweep(2000, 700, 120); break;
    case SND_SLEEPY:   playSweep(900, 300, 500); break;
    case SND_WHEE:     playSweep(500, 2200, 450); break;
    case SND_LOVE:     playSweep(800, 1000, 150); playSweep(1000, 800, 150); playSilence(60);
                       playSweep(800, 1000, 150); playSweep(1000, 700, 250); break;
    case SND_DANCE:    playNote(784, 120); playNote(988, 120); playNote(1175, 120); playNote(988, 120);
                       playNote(1319, 240); break;
    case SND_FRIEND:   playSweep(700, 1400, 100); playSilence(40); playSweep(700, 1400, 100);
                       playSilence(40); playSweep(1400, 2000, 200); break;
    case SND_FOUND:    playSweep(1000, 2000, 90); playSweep(2000, 1600, 90); break;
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
  soundQueue = xQueueCreate(4, sizeof(int));
  if (!soundQueue) return false;
  if (xTaskCreatePinnedToCore(soundTask, "sound", 4096, NULL, 2, NULL, 0) != pdPASS) return false;
  return true;
}

void say(Sound s) {
  if (soundQueue == NULL) return;   // the speaker did not start: stay quiet instead of crashing
  int v = s;
  // Count as "playing" from this moment, so the microphone ignores it from the very start.
  if (xQueueSend(soundQueue, &v, 0) == pdTRUE) soundPlaying = true;   // queue full: sound skipped
}

// True while a sound plays and for a short moment after (so the microphone ignores Dimer's own voice).
bool soundRecentlyPlayed(unsigned long ms = 300) {
  return soundPlaying || millis() - soundLastEndMs < ms;
}
