// Lesson 2: Face
// Shows Dimer's eyes on the screen and goes through every mood, two seconds each,
// while the eyes look around and blink.
// Needs: the XIAO and the screen wired as in the guide (only 3V3, GND, D8, D9, D10).
#include "face.h"

// The moods and their names (moodNames) are listed in the face.h tab.
int moodIndex = 0;
unsigned long lastChangeMs = 0;

void setup() {
  Serial.begin(115200);
  faceBegin();

  // A 4-second alignment check: a white frame exactly on the edge of the picture, and
  // green lines 10 pixels in from each side. On a well-set screen the white frame sits
  // right at the glass edge, all the way round, with nothing lit outside it.
  tft.drawRect(0, 0, 160, 80, ST77XX_WHITE);
  tft.drawFastVLine(10, 0, 80, ST77XX_GREEN);
  tft.drawFastVLine(149, 0, 80, ST77XX_GREEN);
  tft.drawFastHLine(0, 10, 160, ST77XX_GREEN);
  tft.drawFastHLine(0, 69, 160, ST77XX_GREEN);
  delay(4000);
  tft.fillScreen(ST77XX_BLACK);
  Serial.println("Face test started");
}

void loop() {
  if (millis() - lastChangeMs > 2000) {     // every 2 seconds: next mood, look somewhere new
    lastChangeMs = millis();
    moodIndex = (moodIndex + 1) % MOOD_COUNT;
    faceMood((Mood)moodIndex);
    faceLook(random(-10, 11) / 10.0, random(-10, 11) / 10.0);
    Serial.print("Mood: ");
    Serial.println(moodNames[moodIndex]);
  }
  faceUpdate();
}
