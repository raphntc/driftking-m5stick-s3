// Renders the 3D loading screen frames for preview (PPM + JSON, see render.py).
//   g++ -O2 -std=c++17 -DDK_HOST_SIM -I DriftKing sim/sim_loading.cpp DriftKing/loading.cpp DriftKing/render3d.cpp DriftKing/carmesh.cpp DriftKing/cars.cpp -o sim/dkload
#include "loading.h"
#include <cstdio>
#include <string>
#include <chrono>

static void dump(Canvas& c, const std::string& base) {
  FILE* f = fopen((base + ".ppm").c_str(), "wb");
  fprintf(f, "P6 %d %d 255\n", c.w, c.h);
  for (uint16_t v : c.fb) {
    uint8_t rgb[3] = {(uint8_t)((v >> 11) << 3), (uint8_t)(((v >> 5) & 63) << 2), (uint8_t)((v & 31) << 3)};
    fwrite(rgb, 1, 3, f);
  }
  fclose(f);
  f = fopen((base + ".json").c_str(), "w");
  fprintf(f, "{\"texts\":[");
  for (size_t i = 0; i < c.texts.size(); i++) {
    auto& t = c.texts[i];
    fprintf(f, "%s{\"x\":%d,\"y\":%d,\"d\":%d,\"f\":%d,\"c\":%u,\"s\":\"%s\"}", i ? "," : "", t.x, t.y, t.datum, t.font, t.color, t.s.c_str());
  }
  fprintf(f, "],\"qrs\":[]}\n");
  fclose(f);
}

int main(int argc, char** argv) {
  std::string out = argc > 1 ? argv[1] : "sim/out_loading";
  int frames = argc > 2 ? atoi(argv[2]) : 60;
  Canvas c(240, 135);
  LoadingScreen ls;
  ls.begin();
  const char* steps[] = {"Ligando o motor", "Criando rede Wi-Fi", "Montando a pista", "Aquecendo os pneus", "Pronto!"};
  auto t0 = std::chrono::steady_clock::now();
  for (int i = 0; i < frames; i++) {
    float t = i / 20.0f;  // 20 fps preview
    float p = argc > 3 ? -1.0f : (float)i / (frames - 1);
    c.clearCalls();
    ls.render(c, t, p, p < 0 ? "" : steps[(int)(p * 4.999f)]);
    char nm[32];
    snprintf(nm, sizeof nm, "/load_%03d", i);
    dump(c, out + nm);
  }
  double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  printf("%d frames, %.2f ms/frame (host, incl. file I/O)\n", frames, ms / frames);
}
