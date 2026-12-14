// Renders the 3D scene of the loading screen (no UI) at a banner size, for
// tools/banner/make_banner.py. Pixels only: the logo is added in Python.
//   g++ -O2 -std=c++17 -DDK_HOST_SIM -I DriftKing tools/banner/banner.cpp
//       (continua) DriftKing/loading.cpp DriftKing/render3d.cpp DriftKing/carmesh.cpp DriftKing/cars.cpp -o tools/banner/banner
#include "loading.h"
#include <cstdio>
#include <cstdlib>

int main(int argc, char** argv) {
  const char* out = argc > 1 ? argv[1] : "banner_scene.ppm";
  int W = argc > 2 ? atoi(argv[2]) : 320, H = argc > 3 ? atoi(argv[3]) : 100;
  float t = argc > 4 ? (float)atof(argv[4]) : 2.6f;
  Canvas c(W, H);
  LoadingScreen ls;
  ls.begin();
  ls.setFraming(0.77f, 0.70f, 0.42f);
  // run the animation up to time t so the smoke is already rolling
  for (float k = 0; k < t; k += 1.0f / 30) { c.clearCalls(); ls.render(c, k, -1, ""); }
  FILE* f = fopen(out, "wb");
  fprintf(f, "P6 %d %d 255\n", W, H);
  for (uint16_t v : c.fb) {
    uint8_t rgb[3] = {(uint8_t)((v >> 11) << 3), (uint8_t)(((v >> 5) & 63) << 2), (uint8_t)((v & 31) << 3)};
    fwrite(rgb, 1, 3, f);
  }
  fclose(f);
  return 0;
}
