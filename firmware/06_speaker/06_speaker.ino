// Lesson 6: Speaker
// Plays each of Dimer's sounds, one per second, and says its name in the Serial Monitor.
// Needs: power board on, HEAD wires, amplifier BCLK to D6, LRC to D7, DIN to D3,
// amplifier VIN to 5V and GND to GND, speaker in the amplifier's screw terminal.
#include "sound.h"

void setup() {
  Serial.begin(115200);
  delay(2000);
  if (soundBegin()) Serial.println("Speaker ready");
  else Serial.println("Speaker did not start. Check the board choice and wiring.");
}

void loop() {
  for (int s = 0; s < SND_COUNT; s++) {        // every sound listed in the sound.h tab
    Serial.print("Playing: ");
    Serial.println(soundNames[s]);
    say((Sound)s, true);                       // true = asked for: Dimer's own sounds have a limit, these do not
    delay(1800);
  }
  delay(2000);
}
