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
  faceCanvas.fillScreen(ST77XX_BLACK);
  faceCanvas.drawRect(0, 0, 160, 80, ST77XX_WHITE);
  faceCanvas.drawFastVLine(10, 0, 80, ST77XX_GREEN);
  faceCanvas.drawFastVLine(149, 0, 80, ST77XX_GREEN);
  faceCanvas.drawFastHLine(0, 10, 160, ST77XX_GREEN);
  faceCanvas.drawFastHLine(0, 69, 160, ST77XX_GREEN);
  faceSendAll = true;
  faceSend();
  delay(4000);
  faceSendAll = true;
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
