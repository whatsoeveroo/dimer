// PC test for facefind.h: reads grey PGM pictures (P5), prints the faces found.
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <chrono>
#include "../../common/facefind.h"
#ifdef RGB_MODE
// host <file with raw RGB565 bytes> <width> <height> <turn>: the same steps as the robot's vision task.
int main(int argc, char **argv) {
  if (argc < 5) return 1;
  int w = atoi(argv[2]), h = atoi(argv[3]), turn = atoi(argv[4]);
  std::vector<uint8_t> rgb(w * h * 2), g(w * h), sc(w * h);
  std::vector<uint32_t> ii((w + 1) * (h + 1));
  FILE *f = fopen(argv[1], "rb");
  if (!f || fread(rgb.data(), 1, rgb.size(), f) != rgb.size()) return 1;
  fclose(f);
  faceGrayUpright(rgb.data(), w, h, turn, g.data());
  bool side = turn == 90 || turn == 270;
  int gw = side ? h : w, gh = side ? w : h;
  FaceWork wk = { sc.data(), ii.data() };
  FaceBox b[1];
  int n = faceFind(g.data(), gw, gh, wk, 36, b, 1, 3);
  if (n) printf("turn %3d: face at x %+.2f y %+.2f, width %.0f %% (hits %d)\n", turn, (b[0].x + b[0].size * 0.5f) / gw * 2 - 1,
                (b[0].y + b[0].size * 0.5f) / gh * 2 - 1, 100.0f * b[0].size / gw, b[0].hits);
  else printf("turn %3d: no face\n", turn);
}
#else
int main(int argc, char **argv) {
  int minFace = 24, minHits = 3, maxFace = 0;
  for (int a = 1; a < argc; a++) {
    if (!strcmp(argv[a], "-m")) { minFace = atoi(argv[++a]); continue; }
    if (!strcmp(argv[a], "-n")) { minHits = atoi(argv[++a]); continue; }
    if (!strcmp(argv[a], "-M")) { maxFace = atoi(argv[++a]); continue; }
    FILE *f = fopen(argv[a], "rb");
    if (!f) { printf("%s: cannot open\n", argv[a]); continue; }
    int w, h, mx;
    if (fscanf(f, "P5 %d %d %d", &w, &h, &mx) != 3) { printf("%s: not a P5 PGM\n", argv[a]); fclose(f); continue; }
    fgetc(f);
    std::vector<uint8_t> g(w * h), sc(w * h);
    std::vector<uint32_t> ii((w + 1) * (h + 1));
    if (fread(g.data(), 1, w * h, f) != (size_t)(w * h)) { printf("%s: short\n", argv[a]); fclose(f); continue; }
    fclose(f);
    FaceWork wk = { sc.data(), ii.data() };
    FaceBox out[8];
    uint32_t evals = 0;
    auto t0 = std::chrono::steady_clock::now();
    int n = faceFind(g.data(), w, h, wk, minFace, out, 8, minHits, &evals, maxFace);
    double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    printf("%s %dx%d faces=%d evals=%u ms=%.2f", argv[a], w, h, n, evals, ms);
    for (int i = 0; i < n; i++) printf(" [%d,%d,%d hits=%d]", out[i].x, out[i].y, out[i].size, out[i].hits);
    printf("\n");
  }
}
#endif
