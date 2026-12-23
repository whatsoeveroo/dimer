// Checks faceGrayUpright against a straightforward version, and against visionToUpright's directions.
#include <cstdio>
#include <vector>
#include <cstdlib>
#include "../../common/facefind.h"
int main() {
  int w = 320, h = 240, bad = 0;
  std::vector<uint8_t> rgb(w * h * 2), g(w * h);
  for (auto &v : rgb) v = rand();
  for (int turn = 0; turn < 360; turn += 90) {
    faceGrayUpright(rgb.data(), w, h, turn, g.data());
    int gw = (turn % 180) ? h : w;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
      int u, v;
      if (turn == 0) { u = x; v = y; } else if (turn == 90) { u = h - 1 - y; v = x; }
      else if (turn == 180) { u = w - 1 - x; v = h - 1 - y; } else { u = y; v = w - 1 - x; }
      if (g[v * gw + u] != faceGrayOf(&rgb[(y * w + x) * 2])) bad++;
    }
    // direction check, same rule as visionToUpright(): raw (a, b) in -1..1
    float a = 0.5f, b = -0.25f, ux = a, uy = b;
    if (turn == 90) { ux = -b; uy = a; } else if (turn == 180) { ux = -a; uy = -b; } else if (turn == 270) { ux = b; uy = -a; }
    int x = (int)((a + 1) / 2 * (w - 1)), y = (int)((b + 1) / 2 * (h - 1)), u, v;
    if (turn == 0) { u = x; v = y; } else if (turn == 90) { u = h - 1 - y; v = x; }
    else if (turn == 180) { u = w - 1 - x; v = h - 1 - y; } else { u = y; v = w - 1 - x; }
    int gh = (turn % 180) ? w : h;
    float nu = (float)u / (gw - 1) * 2 - 1, nv = (float)v / (gh - 1) * 2 - 1;
    printf("turn %d: mismatches %d, direction (%.2f,%.2f) vs visionToUpright (%.2f,%.2f)\n", turn, bad, nu, nv, ux, uy);
  }
  return bad != 0;
}
