// Lesson 7: Microphone
// Prints how loud it is, 10 times a second, and counts claps (try a double clap).
// Clap near the robot and note the number: put something a bit lower into CLAP_LEVEL.
// Tip: Tools > Serial Plotter draws it as a graph.
// Needs: only the XIAO Sense (the microphone is on the camera board).
#include "mic.h"

void setup() {
  Serial.begin(115200);
  delay(2000);
  if (!micBegin()) Serial.println("Microphone did not start. Is this the Sense version with the camera board on?");
}

void loop() {
  delay(100);                            // the microphone listens in the background meanwhile
  int loudest = micLoudness();           // loudest moment of the last 100 ms
  Serial.print("loudness:");
  Serial.print(loudest);
  if (loudest > cfg.clapLevel) Serial.print("   loud!");
  int claps = micTakeClaps();
  if (claps > 0) { Serial.print("   claps: "); Serial.print(claps); }
  Serial.println();
}
