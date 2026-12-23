// The microphone on the XIAO Sense camera board (PDM type, wired inside the board:
// clock on GPIO 42, data on GPIO 41). We use it to hear how loud it is, and to count claps.
// It listens all the time in a background task, so no sound is missed while the robot is busy.
//   micLoudness()  loudest moment since you last asked (0 = silent, up to 32767)
//   micTakeClaps() how many claps in the last finished group (1 = one clap, 2 = double clap...), else 0
#pragma once
#include <ESP_I2S.h>
#include "dimer_config.h"

#define MIC_CLK_PIN  42
#define MIC_DATA_PIN 41
// Start the microphone BEFORE the speaker: PDM microphones only work on I2S unit 0,
// and each I2SClass takes the first free unit when it begins.
I2SClass mic;

volatile int micPeakSinceAsked = 0;
int micClapGroup = 0;           // claps in a finished group, waiting to be taken
volatile bool micMuted = false;          // set true to ignore sounds (e.g. while Dimer itself talks)
bool (*micMuteCheck)() = NULL;            // optional: asked on every listen, e.g. "is Dimer talking right now?"
int micClapsRunning = 0;
unsigned long micLastClapMs = 0;

void micTask(void *) {
  int16_t buf[256];                      // 16 ms of sound per read
  bool wasLoud = false;
  unsigned long startMs = millis();
  for (;;) {
    size_t got = mic.readBytes((char *)buf, sizeof(buf)) / sizeof(int16_t);
    if (got == 0) { vTaskDelay(10); continue; }
    long sum = 0;
    for (size_t i = 0; i < got; i++) sum += buf[i];
    int mean = sum / (long)got;          // remove the steady offset
    int peak = 0;
    for (size_t i = 0; i < got; i++) peak = max(peak, abs(buf[i] - mean));
    if (peak > micPeakSinceAsked) micPeakSinceAsked = peak;

    unsigned long now = millis();
    bool muted = micMuted || (micMuteCheck && micMuteCheck());
    bool settling = now - startMs < 300;   // the microphone pops when it starts: not a clap
    bool loud = !muted && !settling && peak > cfg.clapLevel;
    if (loud && !wasLoud && now - micLastClapMs > 120) {   // a new clap starts
      micClapsRunning++;
      micLastClapMs = now;
    }
    wasLoud = loud;
    if (micClapsRunning > 0 && now - micLastClapMs > 800) {  // group finished: 0.8 s of no new clap
      micClapGroup = micClapsRunning;
      micClapsRunning = 0;
    }
  }
}

bool micBegin() {
  mic.setPinsPdmRx(MIC_CLK_PIN, MIC_DATA_PIN);
  if (!mic.begin(I2S_MODE_PDM_RX, 16000, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO)) return false;
  if (xTaskCreatePinnedToCore(micTask, "mic", 4096, NULL, 2, NULL, 0) != pdPASS) return false;
  return true;
}

int micLoudness() {
  int p = __atomic_exchange_n(&micPeakSinceAsked, 0, __ATOMIC_SEQ_CST);
  return p;
}

int micTakeClaps() {
  int n = __atomic_exchange_n(&micClapGroup, 0, __ATOMIC_SEQ_CST);   // take and clear in one step
  return n;
}
