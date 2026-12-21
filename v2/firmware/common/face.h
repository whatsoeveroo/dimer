// Dimer's face on the 0.96" ST7735 screen (160 x 80 pixels): two clean cyan eyes on black.
//
// Every expression is made from the same simple eye: a rounded rectangle that can be
//   - wider or taller,
//   - cut from the top by a straight "eyelid" that can tilt (angry, sad, worried),
//   - cut from the bottom by a curve (happy, glee).
// When the mood changes, the eyes glide from one shape to the next instead of jumping.
//
// We draw each frame on an invisible canvas in memory first, then copy it to the screen
// in one go, so nothing flickers.
// Use: faceBegin() once, faceMood(...) / faceLook(...) whenever you like, faceUpdate() every loop.
#pragma once
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include "dimer_v2_pins.h"
#include "dimer_config.h"

// How fast the picture is sent to the screen. 4 MHz is safe over 10-20 cm jumper wires.
#ifndef FACE_SPI_HZ
#define FACE_SPI_HZ 4000000
#endif

enum Mood { MOOD_NORMAL, MOOD_HAPPY, MOOD_SURPRISED, MOOD_SCARED, MOOD_SLEEPY, MOOD_DIZZY,
            MOOD_LOVE, MOOD_FOCUSED, MOOD_ASLEEP, MOOD_ANGRY, MOOD_SAD, MOOD_SKEPTIC, MOOD_SQUINT,
            MOOD_GLEE, MOOD_WORRIED, MOOD_ANNOYED, MOOD_COUNT };
const char *moodNames[] = { "normal", "happy", "surprised", "scared", "sleepy", "dizzy",
                            "love", "focused", "asleep", "angry", "sad", "skeptic", "squint",
                            "glee", "worried", "annoyed" };

// One eye's shape, in pixels on the 160 x 80 screen.
struct EyeShape {
  float dx, dy;     // move the eye from its home spot (left eye x=54, right eye x=106, both y=40)
  float w, h;       // width and height
  float r;          // corner roundness
  float lid;        // top eyelid: how far it comes down, measured at the middle of the eye
  float tilt;       // eyelid slope: + = lower on the nose side (angry), - = lower outside (sad)
  float arch;       // how far a curved bottom lid pushes up (happy, glee)
};

// The shapes for each mood: { left eye, right eye }.
const EyeShape MOOD_SHAPES[MOOD_COUNT][2] = {
  //                  dx  dy  w   h   r  lid tilt arch
  /* normal    */ {{ 0,  0, 32, 36,  8,  0,   0,  0}, { 0,  0, 32, 36,  8,  0,   0,  0}},
  /* happy     */ {{ 0, -2, 34, 30, 12,  0,   0, 15}, { 0, -2, 34, 30, 12,  0,   0, 15}},
  /* surprised */ {{ 0,  0, 38, 48, 12,  0,   0,  0}, { 0,  0, 38, 48, 12,  0,   0,  0}},
  /* scared    */ {{-2,  0, 26, 48,  7,  8, -12,  0}, { 2,  0, 26, 48,  7,  8, -12,  0}},
  /* sleepy    */ {{ 0,  5, 32, 36,  8, 24,   0,  0}, { 0,  5, 32, 36,  8, 24,   0,  0}},
  /* dizzy     */ {{ 0,  0, 30, 30, 10,  0,   0,  0}, { 0,  0, 30, 30, 10,  0,   0,  0}},
  /* love      */ {{ 0, -6, 38, 28, 13,  0,   0, 15}, { 0, -6, 38, 28, 13,  0,   0, 15}},
  /* focused   */ {{ 2,  0, 32, 28,  5, 10,   4,  0}, { 2,  0, 32, 28,  5, 10,   4,  0}},
  /* asleep    */ {{ 0,  6, 32,  4,  2,  0,   0,  0}, { 0,  6, 32,  4,  2,  0,   0,  0}},
  /* angry     */ {{ 0,  0, 36, 36,  6, 12,  20,  0}, { 0,  0, 36, 36,  6, 12,  20,  0}},
  /* sad       */ {{ 0,  4, 32, 34,  8, 10, -16,  0}, { 0,  4, 32, 34,  8, 10, -16,  0}},
  /* skeptic   */ {{ 3, -4, 32, 36,  8,  2,   0,  0}, { 3,  3, 32, 28,  6, 16,   6,  0}},
  /* squint    */ {{ 0,  1, 30, 12,  5,  3,   2,  0}, { 0,  1, 30, 12,  5,  3,   2,  0}},
  /* glee      */ {{ 0, -6, 38, 28, 13,  0,   0, 15}, { 0, -6, 38, 28, 13,  0,   0, 15}},
  /* worried   */ {{-2, -1, 30, 34,  8,  8, -12,  0}, {-2,  1, 30, 38,  8, 10, -16,  0}},
  /* annoyed   */ {{-3,  1, 34, 32,  7, 18,   0,  0}, {-3,  1, 34, 32,  7, 18,   0,  0}},
};

// CS is wired to GND and RES to 3V3, so we pass -1 for both.
// FACE_RES_PIN: if the screen's RES wire goes to a XIAO pin (instead of 3V3), put that pin
// here (e.g. D2). The library then resets the screen properly at every start, so it can
// never miss its start-up, even after an upload without unplugging.
#ifndef FACE_RES_PIN
#define FACE_RES_PIN -1
#endif
// The library's own start-up commands normally go out at 32 MHz, too fast for jumper wires: false clock
// pulses can knock the screen out of step. This version uses our slow speed from the first command.
class FaceScreen : public Adafruit_ST7735 {
 public:
  using Adafruit_ST7735::Adafruit_ST7735;
 protected:
  void begin(uint32_t = 0) override { Adafruit_ST77xx::begin(FACE_SPI_HZ); }
};
FaceScreen tft(&SPI, -1, PIN_LCD_DC, FACE_RES_PIN);
GFXcanvas16 faceCanvas(160, 80);

Mood faceMoodNow = MOOD_NORMAL;
EyeShape faceEye[2] = { MOOD_SHAPES[0][0], MOOD_SHAPES[0][1] };   // what is drawn now (gliding)
float faceLookX = 0, faceLookY = 0;          // where the eyes look now (-1 .. 1)
float faceLookTargetX = 0, faceLookTargetY = 0;
float faceOpen = 1.0;                         // 1 = open, 0 = shut (blinks)
unsigned long faceNextBlinkMs = 0, faceBlinkStartMs = 0, faceLastDrawMs = 0, faceTextUntilMs = 0;
bool faceBlinking = false, faceDoubleBlink = false;
uint16_t faceEyeColor;
bool faceSendAll = true;          // true = send every row next time (after start-up or text)
// Most rows sent to the screen in one go. A full picture takes about 50 ms; while the tracks run, the brain
// lowers this to 20 rows (13 ms), so the table-edge sensors are read more often.
int faceRowsPerCall = 80;
char faceTextLine1[28] = "", faceTextLine2[28] = "";

void faceSetColor(int r, int g, int b) {
  faceEyeColor = cfg.faceSwapRB ? tft.color565(b, g, r) : tft.color565(r, g, b);
}

// The screen's start-up commands (the same ones the library uses), sent slowly.
void faceSendStartCommands() {
  struct Cmd { uint8_t cmd, n; uint8_t data[16]; uint16_t waitMs; };
  static const Cmd cmds[] = {
    {ST77XX_SWRESET, 0, {}, 150},
    {ST77XX_SLPOUT, 0, {}, 500},
    {ST7735_FRMCTR1, 3, {0x01, 0x2C, 0x2D}, 0},
    {ST7735_FRMCTR2, 3, {0x01, 0x2C, 0x2D}, 0},
    {ST7735_FRMCTR3, 6, {0x01, 0x2C, 0x2D, 0x01, 0x2C, 0x2D}, 0},
    {ST7735_INVCTR, 1, {0x07}, 0},
    {ST7735_PWCTR1, 3, {0xA2, 0x02, 0x84}, 0},
    {ST7735_PWCTR2, 1, {0xC5}, 0},
    {ST7735_PWCTR3, 2, {0x0A, 0x00}, 0},
    {ST7735_PWCTR4, 2, {0x8A, 0x2A}, 0},
    {ST7735_PWCTR5, 2, {0x8A, 0xEE}, 0},
    {ST7735_VMCTR1, 1, {0x0E}, 0},
    {ST77XX_COLMOD, 1, {0x05}, 0},                  // 16-bit colour
    {ST7735_GMCTRP1, 16, {0x02, 0x1c, 0x07, 0x12, 0x37, 0x32, 0x29, 0x2d,
                          0x29, 0x25, 0x2B, 0x39, 0x00, 0x01, 0x03, 0x10}, 0},
    {ST7735_GMCTRN1, 16, {0x03, 0x1d, 0x07, 0x06, 0x2E, 0x2C, 0x29, 0x2D,
                          0x2E, 0x2E, 0x37, 0x3F, 0x00, 0x00, 0x02, 0x10}, 0},
    {ST77XX_NORON, 0, {}, 10},
    {ST77XX_DISPON, 0, {}, 100},
  };
  for (const Cmd &c : cmds) {
    tft.sendCommand(c.cmd, c.data, c.n);
    if (c.waitMs) delay(c.waitMs);
  }
}

// The screen's memory is a little bigger than the 160 x 80 we draw on. Whatever was left in
// the unused edge shows up as a bright margin, so we blank the whole memory once at start.
void faceClearWholeMemory() {
  static uint8_t zeros[162 * 2] = {0};
  for (int pass = 0; pass < 2; pass++) {          // the memory's two possible shapes
    int cols = pass ? 132 : 162, rows = pass ? 162 : 132;
    for (int r = 0; r < rows; r++) {              // one row at a time (see faceSend)
      uint8_t ca[4] = {0, 0, 0, (uint8_t)(cols - 1)};
      uint8_t ra[4] = {0, (uint8_t)r, 0, (uint8_t)r};
      tft.sendCommand(ST77XX_CASET, ca, 4);
      tft.sendCommand(ST77XX_RASET, ra, 4);
      tft.sendCommand(ST77XX_RAMWR);
      tft.startWrite();
      SPI.writeBytes(zeros, cols * 2);
      tft.endWrite();
    }
  }
}

void faceBegin() {
  SPI.begin(PIN_LCD_SCK, -1, PIN_LCD_MOSI, -1);   // only clock and data out; D9 is used for DC
  // The library sends the software reset (0x01) and waits, because RES is not wired to a pin.
  // The library sends its start-up commands first (slowly, see FaceScreen), then we send ours.
  tft.initR(cfg.faceIpsPlugin ? INITR_MINI160x80_PLUGIN : INITR_MINI160x80);
  tft.setSPISpeed(FACE_SPI_HZ);
  faceSendStartCommands();
  tft.sendCommand(cfg.faceInvert ? ST77XX_INVON : ST77XX_INVOFF);   // colour inversion on or off
  tft.setRotation(cfg.faceRotation);
  faceClearWholeMemory();
  faceSetColor(cfg.eyeR, cfg.eyeG, cfg.eyeB);
  faceNextBlinkMs = millis() + 2000;
}

// Fix a frozen screen without switching it off. The screen's CS wire is tied to GND, so if one false
// clock pulse gets in (for example from a power dip), the screen reads every later byte shifted by a
// bit and ignores it all. Each call sends one extra clock pulse and starts the screen again. After at
// most 7 calls the bits line up again (one more would spoil it). Takes about a second, so the tracks must be stopped.
void faceRestart();
void faceShiftAndRestart() {
  SPI.beginTransaction(SPISettings(FACE_SPI_HZ, MSBFIRST, SPI_MODE0));
  digitalWrite(PIN_LCD_DC, LOW);
  SPI.transferBits(0, NULL, 1);
  SPI.endTransaction();
  faceRestart();
}

// Starts the screen again, as after switching on. Needed when the screen lost its power while the
// program kept running (power board switched off and on with the USB cable in). About a second.
void faceRestart() {
  faceSendStartCommands();
  tft.sendCommand(cfg.faceInvert ? ST77XX_INVON : ST77XX_INVOFF);
  tft.setRotation(cfg.faceRotation);
  faceClearWholeMemory();
  faceTextUntilMs = millis();       // show the eyes, not an old text
  faceSendAll = true;
}

void faceMood(Mood m) { if (m >= 0 && m < MOOD_COUNT) faceMoodNow = m; }
void faceLook(float x, float y) {             // -1 = left/up, 1 = right/down
  faceLookTargetX = constrain(x, -1, 1);
  faceLookTargetY = constrain(y, -1, 1);
}
void faceBlink() { faceBlinking = true; faceBlinkStartMs = millis(); }

// Shows two short lines of text instead of the eyes for a while (e.g. the Wi-Fi address).
void faceShowText(const char *line1, const char *line2, unsigned long ms) {
  faceSendAll = true;
  strlcpy(faceTextLine1, line1, sizeof(faceTextLine1));
  strlcpy(faceTextLine2, line2, sizeof(faceTextLine2));
  faceTextUntilMs = millis() + ms;
}

// Edge pixels get a dimmer cyan in proportion to how much of them the eye covers, so curves
// and slanted eyelids look smooth instead of stair-stepped. a = 0 (black) .. 16 (full colour).
uint16_t faceShade(int a) {
  if (a >= 16) return faceEyeColor;
  int r = (faceEyeColor >> 11) & 31, g = (faceEyeColor >> 5) & 63, b = faceEyeColor & 31;
  return ((r * a / 16) << 11) | ((g * a / 16) << 5) | (b * a / 16);
}

// Draws one eye, one column of pixels at a time. side = -1 for the left eye, 1 for the right.
// Each column is the rounded rectangle, cut from above by the straight eyelid and from below
// by the curved happy lid.
void faceDrawEye(float cx, float cy, const EyeShape &e, int side) {
  float w = max(4.0f, e.w);
  float h = max(3.0f, e.h * faceOpen);       // blinking squashes the eye towards its middle
  float s = h / max(1.0f, e.h);              // and the lids shrink with it
  cx += e.dx;  cy += e.dy;
  float x0 = cx - w / 2, y0 = cy - h / 2;
  float r = min(e.r, min(w, h) / 2);
  for (int x = (int)floorf(x0); x < x0 + w; x++) {
    float px = constrain(x + 0.5f, x0 + 0.01f, x0 + w - 0.01f);   // middle of this column
    float across = min(x + 1.0f, x0 + w) - max((float)x, x0);     // 0-1: column covered sideways
    float edge = min(px - x0, x0 + w - px);  // distance from the nearer side
    float inset = 0;
    if (edge < r) { float d = r - edge; inset = r - sqrtf(max(0.0f, r * r - d * d)); }
    float top = y0 + inset, bottom = y0 + h - inset;
    // Eyelid: u goes from -0.5 on the outer side to +0.5 on the nose side.
    float u = (px - cx) / w * (side < 0 ? 1 : -1);
    top = max(top, y0 + (e.lid + e.tilt * u) * s);
    // Happy lid: a curve that pushes up most in the middle and not at all at the sides.
    float k = 2 * (px - cx) / w;
    bottom = min(bottom, y0 + h - e.arch * s * max(0.0f, 1 - k * k));
    if (bottom <= top) continue;
    int yA = (int)floorf(top), yB = (int)floorf(bottom);
    if (yA == yB) {                          // the whole column fits inside one pixel
      faceCanvas.drawPixel(x, yA, faceShade((int)(16 * across * (bottom - top))));
      continue;
    }
    faceCanvas.drawPixel(x, yA, faceShade((int)(16 * across * (yA + 1 - top))));
    if (yB > yA + 1) faceCanvas.drawFastVLine(x, yA + 1, yB - yA - 1, faceShade((int)(16 * across)));
    faceCanvas.drawPixel(x, yB, faceShade((int)(16 * across * (bottom - yB))));
  }
}

void faceSend();

void faceDraw() {
  faceCanvas.fillScreen(ST77XX_BLACK);
  if ((long)(millis() - faceTextUntilMs) < 0) {
    faceCanvas.setTextColor(faceEyeColor);
    faceCanvas.setTextSize(1);
    faceCanvas.setCursor(4, 22); faceCanvas.print(faceTextLine1);
    faceCanvas.setCursor(4, 48); faceCanvas.print(faceTextLine2);
  } else {
    int dx = (int)(faceLookX * 18);
    int dy = (int)(faceLookY * 10);
    if (faceMoodNow == MOOD_LOVE) dy += (int)(2 * sin(millis() / 150.0));   // happy bounce
    if (faceMoodNow == MOOD_DIZZY) {                                       // eyes roll in circles
      float a = millis() / 250.0;
      dx += (int)(8 * cos(a));  dy += (int)(6 * sin(a));
    }
    faceDrawEye(54 + dx, 40 + dy, faceEye[0], -1);
    faceDrawEye(106 + dx, 40 + dy, faceEye[1], 1);
    if (faceMoodNow == MOOD_ASLEEP && (millis() / 700) % 2) {   // a little z
      faceCanvas.setTextColor(faceEyeColor);
      faceCanvas.setCursor(140, 8); faceCanvas.print("z");
    }
  }
  faceSend();
}

// Sends the picture to the screen. On this screen only one-row-high "windows" land reliably
// (taller ones wrap at the edges), so every row gets its own window. To save time, only the
// rows that can have changed are sent: the rows lit now plus the rows lit last time (so old
// eyes get wiped). If the picture is exactly the same as last time, nothing is sent.
// Each pixel's two bytes go out high byte first, sent by us, so nothing can swap them.

void faceSend() {
  static int lastY0 = 0, lastY1 = 79;
  static uint32_t lastHash = 0;
  static uint8_t row[160 * 2];
  static bool dirty[80];            // rows that still have to go to the screen
  static int cursor = 0;            // where the last call stopped
  uint16_t *pixels = faceCanvas.getBuffer();
  if (!pixels) return;              // no memory for the picture: nothing to send

  int y0 = 80, y1 = -1;
  uint32_t hash = 2166136261u;
  for (int y = 0; y < 80; y++) {
    const uint16_t *p = pixels + y * 160;
    bool lit = false;
    for (int x = 0; x < 160; x++) {
      if (!p[x]) continue;
      hash = (hash ^ (p[x] + x * 31 + y * 7919)) * 16777619u;
      lit = true;
    }
    if (lit) { if (y < y0) y0 = y; y1 = y; }
  }
  if (faceSendAll || hash != lastHash) {
    int from = faceSendAll ? 0 : min(y0, lastY0);
    int to = faceSendAll ? 79 : max(y1, lastY1);
    for (int y = from; y <= to; y++) dirty[y] = true;
    lastHash = hash;
    faceSendAll = false;
    lastY0 = y1 >= 0 ? y0 : 80;
    lastY1 = y1;
  }
  // Rolling refresh: every call also re-sends 2 more rows, so the whole screen is redrawn about
  // every 1.3 s. A row scrambled by electrical noise (motors, loose wire) heals by itself.
  static int sweepY = 0;
  dirty[sweepY] = dirty[sweepY + 1] = true;
  sweepY = (sweepY + 2) % 80;

  // Send the waiting rows, at most faceRowsPerCall of them, going round from where the last call stopped
  // (so every row gets its turn). The rest waits for the next call, 33 ms later.
  int budget = constrain(faceRowsPerCall, 4, 80);
  tft.startWrite();
  for (int i = 0; i < 80 && budget > 0; i++) {
    int y = (cursor + i) % 80;
    if (!dirty[y]) continue;
    const uint16_t *p = pixels + y * 160;
    for (int x = 0; x < 160; x++) { row[x * 2] = p[x] >> 8; row[x * 2 + 1] = p[x] & 0xFF; }
    tft.setAddrWindow(0, y, 160, 1);
    SPI.writeBytes(row, sizeof(row));
    dirty[y] = false;
    budget--;
    if (budget == 0) cursor = (y + 1) % 80;
  }
  tft.endWrite();
}

void faceUpdate() {
  unsigned long now = millis();
  if (now - faceLastDrawMs < 33) return;      // about 30 pictures a second
  faceLastDrawMs = now;

  // Eyes glide towards where they should look, and towards the mood's shape.
  faceLookX += (faceLookTargetX - faceLookX) * 0.3;
  faceLookY += (faceLookTargetY - faceLookY) * 0.3;
  for (int i = 0; i < 2; i++) {
    const EyeShape &t = MOOD_SHAPES[faceMoodNow][i];
    EyeShape &e = faceEye[i];
    const float k = 0.3;
    e.dx += (t.dx - e.dx) * k;  e.dy += (t.dy - e.dy) * k;
    e.w += (t.w - e.w) * k;  e.h += (t.h - e.h) * k;  e.r += (t.r - e.r) * k;
    e.lid += (t.lid - e.lid) * k;  e.tilt += (t.tilt - e.tilt) * k;  e.arch += (t.arch - e.arch) * k;
  }

  // Blink by itself every 2 to 6 seconds (sometimes twice).
  bool canBlink = faceMoodNow != MOOD_DIZZY && faceMoodNow != MOOD_ASLEEP;
  if (!faceBlinking && (long)(now - faceNextBlinkMs) > 0 && canBlink) faceBlink();
  if (faceBlinking) {
    float t = (now - faceBlinkStartMs) / 140.0;   // a blink takes 140 ms
    if (t >= 1) {
      faceBlinking = false;
      faceOpen = 1;
      if (!faceDoubleBlink && random(4) == 0) { faceDoubleBlink = true; faceNextBlinkMs = now + 120; }
      else { faceDoubleBlink = false; faceNextBlinkMs = now + random(2000, 6000); }
    } else faceOpen = (t < 0.5) ? 1 - t * 2 : (t - 0.5) * 2;
  }
  faceDraw();
}
