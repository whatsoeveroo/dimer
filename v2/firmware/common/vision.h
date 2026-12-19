// Dimer's eyes: the OV2640 camera on the XIAO Sense, looked at by the second processor core.
// About 15 times a second the vision task takes a small picture (160 x 120) and works out:
//   brightness  how light the room is (0-255)
//   motion      how much of the picture moved since the last one (0-1), and where (x, y: -1..1)
//   ball        whether a ball of the chosen colour (cfg.ballHue) is in view, where, and how big
// The robot's brain (the main loop, on the other core) reads the latest answers with visionGet().
// When the phone page shows the live picture, the task also turns pictures into JPEG for it.
#pragma once
#include <atomic>
#include "esp_camera.h"
#include "img_converters.h"
#include "dimer_config.h"

struct VisionResult {
  unsigned long frameMs;   // when the picture was taken
  int brightness;
  float motion, motionX, motionY;
  bool ballSeen;
  float ballX, ballY, ballSize;   // ballSize = share of the picture the ball covers (0-1)
  int fps;
};

VisionResult visionLatest = {};
SemaphoreHandle_t visionMutex = NULL;
bool visionOk = false;
volatile bool visionPaused = false;

// Latest JPEG for the live view on the phone.
uint8_t *visionJpeg = NULL;
size_t visionJpegLen = 0;
volatile unsigned long visionJpegMs = 0;
std::atomic<int> visionStreamClients(0);   // how many phones are watching
SemaphoreHandle_t visionJpegMutex = NULL;

#define VIS_W 160
#define VIS_H 120
#define GRID 5                     // motion is checked on 5 x 5 pixel cells
#define GW (VIS_W / GRID)          // 32 cells across
#define GH (VIS_H / GRID)          // 24 cells down
uint8_t visionPrevGrid[GW * GH * 3];
volatile bool visionLearnBall = false;   // set true: the next picture teaches the ball colour
volatile int visionLearnedHue = -1;      // the answer: hue of what was in the middle, or -2 if no colour found
bool visionHavePrev = false;

VisionResult visionGet() {
  VisionResult r;
  xSemaphoreTake(visionMutex, portMAX_DELAY);
  r = visionLatest;
  xSemaphoreGive(visionMutex);
  return r;
}

// The camera sits sideways in the head. visionTurn = how far the picture is turned clockwise to stand
// upright: 0, 90, 180 or 270. The page turns the live picture, and visionToUpright() turns the directions
// Dimer acts on (left/right of the ball and of movement). Kept after switching off.
#include <Preferences.h>
volatile int visionTurn = 90;
void visionSetTurn(int deg) {
  visionTurn = ((deg % 360) + 360) % 360;
  Preferences p;
  if (p.begin("dimercam", false)) { p.putInt("turn", visionTurn); p.end(); }
}
void visionLoadTurn() {
  Preferences p;
  if (p.begin("dimercam", true)) { visionTurn = p.getInt("turn", 90); p.end(); }
}
void visionToUpright(float &x, float &y) {
  float a = x, b = y;
  if (visionTurn == 90)       { x = -b; y = a; }     // the raw picture's top becomes the right side
  else if (visionTurn == 180) { x = -a; y = -b; }
  else if (visionTurn == 270) { x = b;  y = -a; }    // the raw top becomes the left side
}

void visionApplyOrientation() {
  sensor_t *s = esp_camera_sensor_get();
  if (!s) return;
  s->set_vflip(s, cfg.camFlip);
  s->set_hmirror(s, cfg.camMirror);
}

// Colour of one pixel (camera RGB565, high byte first) -> hue 0-359, or -1 if too grey or dark.
inline int visionHue(uint8_t hi, uint8_t lo) {
  int r = hi & 0xF8;
  int g = ((hi & 0x07) << 5) | ((lo & 0xE0) >> 3);
  int b = (lo & 0x1F) << 3;
  int mx = max(r, max(g, b)), mn = min(r, min(g, b));
  int d = mx - mn;
  if (mx < 60 || d * 100 < mx * 45) return -1;          // too dark or too grey to be a coloured ball
  int h;
  if (mx == r)      h = 60 * (g - b) / d;
  else if (mx == g) h = 120 + 60 * (b - r) / d;
  else              h = 240 + 60 * (r - g) / d;
  return (h + 360) % 360;
}

void visionAnalyse(camera_fb_t *fb) {
  const uint8_t *p = fb->buf;
  VisionResult r = {};
  r.frameMs = millis();

  // Brightness and motion grid: the average colour of each 5 x 5 cell (from 9 of its pixels).
  uint32_t total = 0;
  uint8_t grid[GW * GH * 3];
  for (int gy = 0; gy < GH; gy++) {
    for (int gx = 0; gx < GW; gx++) {
      uint32_t sr = 0, sg = 0, sb = 0;
      for (int y = 0; y < GRID; y += 2) {
        for (int x = 0; x < GRID; x += 2) {
          int i = ((gy * GRID + y) * VIS_W + gx * GRID + x) * 2;
          sr += p[i] & 0xF8;
          sg += ((p[i] & 0x07) << 5) | ((p[i + 1] & 0xE0) >> 3);
          sb += (p[i + 1] & 0x1F) << 3;
        }
      }
      int c = (gy * GW + gx) * 3;
      grid[c] = sr / 9; grid[c + 1] = sg / 9; grid[c + 2] = sb / 9;
      total += (2 * sr + 5 * sg + sb) / 72;           // brightness as the eye sees it
    }
  }
  r.brightness = total / (GW * GH);

  if (visionHavePrev) {
    int changed = 0;
    float sx = 0, sy = 0;
    for (int gy = 0; gy < GH; gy++)
      for (int gx = 0; gx < GW; gx++) {
        int c = (gy * GW + gx) * 3;
        int d = abs(grid[c] - visionPrevGrid[c]) + abs(grid[c + 1] - visionPrevGrid[c + 1]) +
                abs(grid[c + 2] - visionPrevGrid[c + 2]);
        if (d > 45) { changed++; sx += gx; sy += gy; }
      }
    float share = (float)changed / (GW * GH);
    if (changed >= 3 && share < 0.5) {     // more than half changing = lights or Dimer itself moved
      r.motion = share;
      r.motionX = (sx / changed) / (GW - 1) * 2 - 1;
      r.motionY = (sy / changed) / (GH - 1) * 2 - 1;
    }
  }
  memcpy(visionPrevGrid, grid, sizeof(grid));
  visionHavePrev = true;

  // Ball: every other pixel whose colour is close to cfg.ballHue.
  int count = 0;
  long bx = 0, by = 0;
  for (int y = 0; y < VIS_H; y += 2) {
    for (int x = 0; x < VIS_W; x += 2) {
      int i = (y * VIS_W + x) * 2;
      int h = visionHue(p[i], p[i + 1]);
      if (h < 0) continue;
      int dh = abs(h - cfg.ballHue);
      if (dh > 180) dh = 360 - dh;
      if (dh <= 15) { count++; bx += x; by += y; }
    }
  }
  int samples = (VIS_W / 2) * (VIS_H / 2);
  if (count > samples / 200) {             // at least 0.5 % of the picture
    r.ballSeen = true;
    r.ballX = (float)bx / count / (VIS_W - 1) * 2 - 1;
    r.ballY = (float)by / count / (VIS_H - 1) * 2 - 1;
    r.ballSize = (float)count / samples;
  }

  // Learn the ball colour from the middle of the picture: most common hue in a 40 x 40 square.
  if (visionLearnBall) {
    int bins[36] = {0};
    for (int y = VIS_H / 2 - 20; y < VIS_H / 2 + 20; y += 2)
      for (int x = VIS_W / 2 - 20; x < VIS_W / 2 + 20; x += 2) {
        int i = (y * VIS_W + x) * 2;
        int h = visionHue(p[i], p[i + 1]);
        if (h >= 0) bins[h / 10]++;
      }
    int best = 0;
    for (int b = 1; b < 36; b++) if (bins[b] > bins[best]) best = b;
    visionLearnedHue = bins[best] > 40 ? best * 10 + 5 : -2;
    visionLearnBall = false;
  }

  visionToUpright(r.motionX, r.motionY);
  visionToUpright(r.ballX, r.ballY);

  static unsigned long lastFrameMs = 0;
  static float fpsAvg = 0;
  if (lastFrameMs) fpsAvg = fpsAvg * 0.9 + 0.1 * (1000.0 / max(1UL, r.frameMs - lastFrameMs));
  lastFrameMs = r.frameMs;
  r.fps = (int)fpsAvg;

  xSemaphoreTake(visionMutex, portMAX_DELAY);
  visionLatest = r;
  xSemaphoreGive(visionMutex);
}

void visionTask(void *) {
  unsigned long lastJpegMs = 0;
  for (;;) {
    if (visionPaused) { vTaskDelay(100); continue; }
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) { vTaskDelay(50); continue; }
    if (fb->width == VIS_W && fb->height == VIS_H && fb->len >= VIS_W * VIS_H * 2) visionAnalyse(fb);

    if (visionStreamClients > 0 && millis() - lastJpegMs > 80) {   // up to about 12 pictures a second
      uint8_t *jpg = NULL;
      size_t len = 0;
      if (frame2jpg(fb, 70, &jpg, &len)) {
        xSemaphoreTake(visionJpegMutex, portMAX_DELAY);
        free(visionJpeg);
        visionJpeg = jpg;
        visionJpegLen = len;
        visionJpegMs = millis();
        xSemaphoreGive(visionJpegMutex);
      }
      lastJpegMs = millis();
    }
    esp_camera_fb_return(fb);
    vTaskDelay(1);
  }
}

bool visionBegin() {
  visionMutex = xSemaphoreCreateMutex();
  visionJpegMutex = xSemaphoreCreateMutex();
  if (!visionMutex || !visionJpegMutex || !psramFound()) return false;   // PSRAM: Tools > PSRAM > OPI PSRAM        // Tools > PSRAM > OPI PSRAM
  camera_config_t c = {};
  // These pins are wired inside the XIAO ESP32S3 Sense; you never touch them.
  c.pin_pwdn = -1;  c.pin_reset = -1;  c.pin_xclk = 10;
  c.pin_sccb_sda = 40;  c.pin_sccb_scl = 39;
  c.pin_d7 = 48;  c.pin_d6 = 11;  c.pin_d5 = 12;  c.pin_d4 = 14;
  c.pin_d3 = 16;  c.pin_d2 = 18;  c.pin_d1 = 17;  c.pin_d0 = 15;
  c.pin_vsync = 38;  c.pin_href = 47;  c.pin_pclk = 13;
  c.xclk_freq_hz = 20000000;
  c.ledc_timer = LEDC_TIMER_3;            // keep clear of the timers the motors and servo use
  c.ledc_channel = LEDC_CHANNEL_7;
  c.pixel_format = PIXFORMAT_RGB565;      // raw colours, so we can look for the ball
  c.frame_size = FRAMESIZE_QQVGA;         // 160 x 120: small and fast
  c.fb_count = 2;
  c.fb_location = CAMERA_FB_IN_PSRAM;
  c.grab_mode = CAMERA_GRAB_LATEST;
  if (esp_camera_init(&c) != ESP_OK) return false;
  visionApplyOrientation();
  visionLoadTurn();
  if (xTaskCreatePinnedToCore(visionTask, "vision", 8192, NULL, 1, NULL, 0) != pdPASS) {
    esp_camera_deinit();
    return false;
  }
  visionOk = true;
  return true;
}
