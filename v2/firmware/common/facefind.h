// Finds faces in a small grey picture. No machine-learning library needed: it uses the classic
// "LBP cascade" method with the frontal-face data from the OpenCV project (facedata.h).
//
// How it works, in short: a 24 x 24 pixel window slides over the picture. For each spot, a chain of
// 20 quick tests ("stages") asks "could this be a face?". Almost every spot fails the first test or two,
// so it is fast. To find bigger faces the picture is shrunk step by step (by 1.1 each time) and the same
// window slides over the smaller pictures. A real face is found several times, at nearby spots and sizes;
// those hits are merged into one box. A lone hit is ignored, because it is usually a mistake.
//
// This file uses nothing from Arduino, so the same code is tested on a PC (tools/face in the repo).
#pragma once
#include <stdint.h>
#include <string.h>
#include "facedata.h"

struct FaceBox { int16_t x, y, size, hits; };   // top-left corner, side length (pixels), how many hits were merged

// Working memory, given by the caller (on the robot it comes from the big PSRAM memory).
struct FaceWork {
  uint8_t *scaled;      // room for w * h bytes
  uint32_t *integral;   // room for (w + 1) * (h + 1) numbers
};

#define FACE_MAX_RAW 96                 // hits kept before merging
#ifndef FACE_SCALE_STEP
#define FACE_SCALE_STEP 1.1f           // how much bigger each next face size is. 1.2 is quicker, but a face whose
#endif                                  // size falls between two steps is then often missed (seen on the robot)
#ifndef FACE_FINE_BELOW
#define FACE_FINE_BELOW 100              // pictures narrower than this are searched at every spot, wider ones at every second
#endif

static int32_t faceOfs[FACE_FEATURES][16];   // where each feature's 16 corner points are, for the current picture width

// One window: does it pass all stages? p points at the window's top-left corner in the integral picture.
static inline bool faceWindow(const uint32_t *p, uint32_t &evals) {
  int wi = 0;
  for (int st = 0; st < FACE_STAGES; st++) {
    float sum = 0;
    int n = FACE_STAGE_WEAKS[st];
    for (int k = 0; k < n; k++, wi++) {
      const FaceWeak &wk = FACE_WEAK[wi];
      const int32_t *o = faceOfs[wk.feature];
#define FACE_SUM(a, b, c, d) ((int32_t)(p[o[a]] - p[o[b]] - p[o[c]] + p[o[d]]))
      // Brightness of the middle cell, compared with its 8 neighbours: that gives an 8-bit pattern.
      int32_t c = FACE_SUM(5, 6, 9, 10);
      uint32_t code = (FACE_SUM(0, 1, 4, 5) >= c ? 128u : 0) | (FACE_SUM(1, 2, 5, 6) >= c ? 64u : 0) |
                      (FACE_SUM(2, 3, 6, 7) >= c ? 32u : 0) | (FACE_SUM(6, 7, 10, 11) >= c ? 16u : 0) |
                      (FACE_SUM(10, 11, 14, 15) >= c ? 8u : 0) | (FACE_SUM(9, 10, 13, 14) >= c ? 4u : 0) |
                      (FACE_SUM(8, 9, 12, 13) >= c ? 2u : 0) | (FACE_SUM(4, 5, 8, 9) >= c ? 1u : 0);
#undef FACE_SUM
      sum += (((uint32_t)wk.subset[code >> 5]) & (1u << (code & 31))) ? wk.yes : wk.no;
    }
    evals += n;
    if (sum < FACE_STAGE_THRESHOLD[st]) return false;
  }
  return true;
}

static inline bool faceSimilar(const FaceBox &a, const FaceBox &b) {
  int d = (a.size < b.size ? a.size : b.size) / 5;      // within 20 % of the smaller box
  int dx = a.x - b.x, dy = a.y - b.y, dr = a.x + a.size - b.x - b.size, db = a.y + a.size - b.y - b.size;
  return dx <= d && -dx <= d && dy <= d && -dy <= d && dr <= d && -dr <= d && db <= d && -db <= d;
}

// gray: the picture, w x h, upright, one byte per pixel. minFace: the smallest face to look for, in pixels
// (24 or more; bigger = faster, but faces far away are missed). minHits: hits a face needs to count (3 is safe).
// Fills out[] with up to maxOut faces, the surest first, and returns how many. evals (optional) counts the
// work done, to compare speeds. maxFace (optional): the biggest face to look for, in pixels; 0 = no limit.
static int faceFind(const uint8_t *gray, int w, int h, FaceWork &wk, int minFace, FaceBox *out, int maxOut,
                    int minHits = 3, uint32_t *evalsOut = nullptr, int maxFace = 0) {
  static FaceBox raw[FACE_MAX_RAW];
  int nRaw = 0;
  uint32_t evals = 0;
  float scale = minFace > FACE_WIN ? (float)minFace / FACE_WIN : 1.0f;
  for (;; scale *= FACE_SCALE_STEP) {
    int sw = (int)(w / scale), sh = (int)(h / scale);
    if (sw < FACE_WIN || sh < FACE_WIN) break;
    if (maxFace > 0 && FACE_WIN * scale > maxFace) break;
    // 1) The picture at this size (smooth shrinking: each new pixel mixes its 4 nearest old ones).
    const uint8_t *img = gray;
    if (sw != w || sh != h) {
      uint32_t fx = (uint32_t)((float)w / sw * 65536.0f), fy = (uint32_t)((float)h / sh * 65536.0f);
      for (int y = 0; y < sh; y++) {
        int32_t sy = (int32_t)(((uint32_t)(2 * y + 1) * fy) >> 1) - 32768;
        if (sy < 0) sy = 0;
        int y0 = sy >> 16, wy = (sy >> 8) & 255;
        int y1 = y0 + 1 < h ? y0 + 1 : h - 1;
        if (y0 > h - 1) y0 = h - 1;
        const uint8_t *r0 = gray + y0 * w, *r1 = gray + y1 * w;
        uint8_t *d = wk.scaled + y * sw;
        for (int x = 0; x < sw; x++) {
          int32_t sx = (int32_t)(((uint32_t)(2 * x + 1) * fx) >> 1) - 32768;
          if (sx < 0) sx = 0;
          int x0 = sx >> 16, wx = (sx >> 8) & 255;
          int x1 = x0 + 1 < w ? x0 + 1 : w - 1;
          if (x0 > w - 1) x0 = w - 1;
          int top = r0[x0] * (256 - wx) + r0[x1] * wx;
          int bot = r1[x0] * (256 - wx) + r1[x1] * wx;
          d[x] = (uint8_t)((top * (256 - wy) + bot * wy + 32768) >> 16);
        }
      }
      img = wk.scaled;
    }
    // 2) "Integral picture": each number is the sum of all pixels above and left of it. With it, the
    //    brightness of any rectangle takes just 4 look-ups.
    int stride = sw + 1;
    uint32_t *ii = wk.integral;
    memset(ii, 0, stride * sizeof(uint32_t));
    for (int y = 0; y < sh; y++) {
      uint32_t rowSum = 0;
      const uint8_t *s = img + y * sw;
      uint32_t *up = ii + y * stride, *cur = up + stride;
      cur[0] = 0;
      for (int x = 0; x < sw; x++) { rowSum += s[x]; cur[x + 1] = up[x + 1] + rowSum; }
    }
    for (int f = 0; f < FACE_FEATURES; f++)
      for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
          faceOfs[f][i * 4 + j] = (FACE_RECTS[f][1] + i * FACE_RECTS[f][3]) * stride + FACE_RECTS[f][0] + j * FACE_RECTS[f][2];
    // 3) Slide the window. Every second spot is enough while the picture is big.
    int step = sw >= FACE_FINE_BELOW ? 2 : 1;
    for (int y = 0; y + FACE_WIN <= sh; y += step) {
      const uint32_t *row = ii + y * stride;
      for (int x = 0; x + FACE_WIN <= sw; x += step) {
        if (!faceWindow(row + x, evals)) continue;
        if (nRaw < FACE_MAX_RAW) {
          raw[nRaw].x = (int16_t)(x * scale); raw[nRaw].y = (int16_t)(y * scale);
          raw[nRaw].size = (int16_t)(FACE_WIN * scale); raw[nRaw].hits = 1;
          nRaw++;
        }
      }
    }
  }
  if (evalsOut) *evalsOut = evals;
  // 4) Merge hits that sit on (nearly) the same spot into groups.
  static uint8_t group[FACE_MAX_RAW];
  for (int i = 0; i < nRaw; i++) group[i] = i;
  for (int i = 0; i < nRaw; i++)
    for (int j = i + 1; j < nRaw; j++)
      if (faceSimilar(raw[i], raw[j])) {
        int a = i, b = j;
        while (group[a] != a) a = group[a];
        while (group[b] != b) b = group[b];
        if (a != b) group[b] = a;
      }
  // Each group becomes one box (the average of its hits). Groups with too few hits are dropped.
  static FaceBox found[FACE_MAX_RAW];
  int nFound = 0;
  for (int i = 0; i < nRaw; i++) {
    if (group[i] != i) continue;                      // i is the head of a group
    long sx = 0, sy = 0, ss = 0;
    int n = 0;
    for (int j = 0; j < nRaw; j++) {
      int r = j;
      while (group[r] != r) r = group[r];
      if (r == i) { sx += raw[j].x; sy += raw[j].y; ss += raw[j].size; n++; }
    }
    if (n < minHits) continue;
    found[nFound].x = (int16_t)(sx / n); found[nFound].y = (int16_t)(sy / n);
    found[nFound].size = (int16_t)(ss / n); found[nFound].hits = (int16_t)n;
    nFound++;
  }
  int nOut = 0;
  while (nOut < maxOut && nOut < nFound) {            // the surest (most hits) first
    int best = -1;
    for (int i = 0; i < nFound; i++)
      if (found[i].hits > 0 && (best < 0 || found[i].hits > found[best].hits)) best = i;
    out[nOut++] = found[best];
    found[best].hits = 0;
  }
  return nOut;
}

// Turns the camera's colour picture (RGB565, high byte first, w x h) into a grey, upright one.
// turn = how far the picture must be turned clockwise to stand upright: 0, 90, 180 or 270.
// The grey picture is w x h for 0 and 180, and h x w for 90 and 270. gray needs room for w * h bytes.
static inline uint8_t faceGrayOf(const uint8_t *px) {
  int r = px[0] & 0xF8, g = ((px[0] & 0x07) << 5) | ((px[1] & 0xE0) >> 3), b = (px[1] & 0x1F) << 3;
  return (uint8_t)((2 * r + 5 * g + b) >> 3);          // brightness roughly as the eye sees it
}
static void faceGrayUpright(const uint8_t *rgb, int w, int h, int turn, uint8_t *gray) {
  if (turn == 90 || turn == 270) {
    // Raw rows become upright columns. 16 rows at a time, so reads and writes stay close together in memory.
    for (int yb = 0; yb < h; yb += 16) {
      int yEnd = yb + 16 < h ? yb + 16 : h;
      for (int x = 0; x < w; x++) {
        uint8_t *d = gray + (turn == 90 ? x : w - 1 - x) * h;      // upright row
        for (int y = yb; y < yEnd; y++) d[turn == 90 ? h - 1 - y : y] = faceGrayOf(rgb + (y * w + x) * 2);
      }
    }
  } else {
    for (int y = 0; y < h; y++) {
      const uint8_t *s = rgb + y * w * 2;
      if (turn == 180) { uint8_t *d = gray + (h - 1 - y) * w + w - 1; for (int x = 0; x < w; x++) *d-- = faceGrayOf(s + x * 2); }
      else { uint8_t *d = gray + y * w; for (int x = 0; x < w; x++) d[x] = faceGrayOf(s + x * 2); }
    }
  }
}
