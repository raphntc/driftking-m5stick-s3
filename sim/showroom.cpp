// Showroom: draws every car model (cars.cpp) in 4 views at game size and
// checks the mesh budget (CARROS.md, K1). Output: PPM files for
// sim/showroom.py, which assembles sim/out_cars/showroom.png.
//   g++ -O2 -std=c++17 -DDK_HOST_SIM -I DriftKing sim/showroom.cpp DriftKing/render3d.cpp DriftKing/cars.cpp -o sim/dkshow
#include "render3d.h"
#include <cstdio>
#include <cmath>
#include <string>

static Canvas canvas(240, 135);

static void lookAt(Cam3D& c, Vec3 pos, Vec3 target) {
  c.pos = pos;
  float dx = target.x - pos.x, dy = target.y - pos.y, dz = target.z - pos.z;
  c.yaw = atan2f(dz, dx);
  c.pitch = atan2f(-dy, sqrtf(dx * dx + dz * dz));
  c.setup();
}

static void save(const std::string& path) {
  FILE* f = fopen(path.c_str(), "wb");
  fprintf(f, "P6 %d %d 255\n", canvas.w, canvas.h);
  for (uint16_t c : canvas.fb) {
    uint8_t rgb[3] = {(uint8_t)((c >> 11) << 3), (uint8_t)(((c >> 5) & 63) << 2), (uint8_t)((c & 31) << 3)};
    fwrite(rgb, 1, 3, f);
  }
  fclose(f);
}

int main(int argc, char** argv) {
  const char* out = argc > 1 ? argv[1] : "sim/out_cars";
  int fails = 0;
  const float S = 20.0f;  // mesh -> world
  struct View { const char* name; Vec3 pos; };
  const View views[] = {
    {"lado", {0, 0.55f * S, -4.6f * S}},
    {"frente34", {3.3f * S, 1.2f * S, -2.8f * S}},
    {"traseira", {-4.2f * S, 1.1f * S, -0.9f * S}},
    {"cima", {0.01f, 5.6f * S, -0.4f * S}},
  };
  Fog none;
  for (int m = 0; m < NUM_CAR_MODELS; m++) {
    const CarModel& model = CAR_MODELS[m];
    car3d::build(model);
    int tris = car3d::triangles(), verts = car3d::vertices();
    float len = model.sec[0].x - model.sec[model.nsec - 1].x;
    printf("%-14s %3d triangulos, %3d vertices, comprimento %.2f\n", model.name, tris, verts, len);
    if (tris > 420) { printf("FAIL: %s passa de 420 triangulos\n", model.id); fails++; }
    if (len < 3.6f || len > 5.0f) { printf("FAIL: %s com comprimento fora de 3.6..5.0\n", model.id); fails++; }
    CarPaint paint;
    for (int i = 0; i < 3; i++) { paint.body[i] = model.body[i]; paint.vinyl[i] = model.vinyl[i]; }
    for (const View& v : views) {
      // background: dark studio gradient + floor
      for (int y = 0; y < 135; y++) {
        uint8_t k = (uint8_t)(14 + y * 0.18f);
        canvas.drawFastHLine(0, y, 240, RGB(k, k, (uint8_t)(k + 10)));
      }
      Cam3D c;
      c.focal = 240 * 0.62f;
      c.cx = 120;
      c.cy = 72;
      c.nearZ = 1;
      lookAt(c, v.pos, {0, 0.5f * S, 0});
      CarPose pose;
      pose.scale = S;
      car3d::draw(canvas, c, pose, paint, false, none);
      save(std::string(out) + "/" + model.id + "_" + v.name + ".ppm");
    }
  }
  printf(fails ? "\n%d FAILURES\n" : "\nSHOWROOM OK\n", fails);
  return fails ? 1 : 0;
}
