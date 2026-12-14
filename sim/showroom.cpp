// Showroom: draws every car model (cars.cpp) in 5 views at game size and
// checks the mesh budget (CARROS.md, K1..K4). Output: PPM files for
// sim/showroom.py, which assembles sim/out_cars/showroom.png.
//   g++ -O2 -std=c++17 -DDK_HOST_SIM -I DriftKing sim/showroom.cpp DriftKing/render3d.cpp DriftKing/carmesh.cpp DriftKing/cars.cpp -o sim/dkshow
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

static void studio() {
  for (int y = 0; y < 135; y++) {
    uint8_t k = (uint8_t)(14 + y * 0.18f);
    canvas.drawFastHLine(0, y, 240, RGB(k, k, (uint8_t)(k + 10)));
  }
}

static int countDiff() {  // pixels that are not studio background
  int n = 0;
  for (int y = 0; y < 135; y++) {
    uint8_t k = (uint8_t)(14 + y * 0.18f);
    uint16_t bg = RGB(k, k, (uint8_t)(k + 10));
    for (int x = 0; x < 240; x++) n += canvas.fb[y * 240 + x] != bg;
  }
  return n;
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
  FILE* list = fopen((std::string(out) + "/cars.txt").c_str(), "w");
  for (int m = 0; m < NUM_CAR_MODELS; m++) {
    const CarModel& model = CAR_MODELS[m];
    car3d::build(model);
    int t0 = car3d::triangles(0), t1 = car3d::triangles(1), t2 = car3d::triangles(2);
    float len = model.sec[0].x - model.sec[model.nsec - 1].x;
    printf("%-13s classe %s  LOD0 %3d tri %3d vert | LOD1 %3d tri %3d vert | LOD2 %2d tri %2d vert | comprimento %.2f\n", model.name,
           CLASS_NAMES[model.spec.cls], t0, car3d::vertices(0), t1, car3d::vertices(1), t2, car3d::vertices(2), len);
    if (t0 > 420) { printf("FAIL: %s passa de 420 triangulos\n", model.id); fails++; }
    if (t1 > 160) { printf("FAIL: %s LOD1 passa de 160 triangulos\n", model.id); fails++; }
    if (t2 > 60) { printf("FAIL: %s LOD2 passa de 60 triangulos\n", model.id); fails++; }
    if (len < 3.6f || len > 5.0f) { printf("FAIL: %s com comprimento fora de 3.6..5.0\n", model.id); fails++; }
    if (model.wheelZ + model.wheelHW + model.flare > 1.2f) { printf("FAIL: %s rodas largas demais\n", model.id); fails++; }
    if (m > 0 && model.spec.cls < CAR_MODELS[m - 1].spec.cls && m > 1) {
      printf("FAIL: %s fora da ordem das classes\n", model.id); fails++;
    }
    char tag[64];
    snprintf(tag, sizeof(tag), "%02d_%s", m, model.id);
    fprintf(list, "%s|%s|%s\n", tag, model.name, CLASS_NAMES[model.spec.cls]);
    CarPaint paint;
    car3d::paintOf(model, paint);
    for (int vi = 0; vi < 4; vi++) {
      const View& v = views[vi];
      studio();
      Cam3D c;
      c.focal = 240 * 0.62f;
      c.cx = 120;
      c.cy = 72;
      c.nearZ = 1;
      lookAt(c, v.pos, {0, 0.5f * S, 0});
      CarPose pose;
      pose.scale = S;
      if (vi == 1) { pose.lights = 1; pose.steer = 0.35f; }  // pop-ups open, wheels turned
      if (vi == 2) pose.brake = true;
      car3d::draw(canvas, c, pose, paint, false, none);
      if (countDiff() < 800) { printf("FAIL: %s vista %s quase vazia\n", model.id, v.name); fails++; }
      save(std::string(out) + "/" + tag + "_" + v.name + ".ppm");
    }
    // levels of detail side by side (LOD0, LOD1, LOD2) from the chase camera
    studio();
    Cam3D c;
    c.focal = 240 * 0.62f;
    c.cx = 120;
    c.cy = 72;
    c.nearZ = 1;
    lookAt(c, {-9.0f * S, 2.8f * S, -5.4f * S}, {0, 0.5f * S, 0});
    for (int l = 0; l < 3; l++) {
      CarPose pose;
      pose.scale = S;
      pose.x = (l - 1) * -0.514f * 4.2f * S;
      pose.z = (l - 1) * 0.857f * 4.2f * S;
      car3d::drawModel(canvas, c, model, l, pose, paint, false, none);
    }
    save(std::string(out) + "/" + tag + "_lod.ppm");
  }
  fclose(list);
  if (car3d::meshOverflow()) { printf("FAIL: uma malha nao coube no cache\n"); fails++; }
  printf(fails ? "\n%d FAILURES\n" : "\nSHOWROOM OK\n", fails);
  return fails ? 1 : 0;
}
