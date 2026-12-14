// DriftKing - G11: replay with TV cameras and the photo mode.
//
// While racing, every car is sampled 25 times a second into a ring of the
// last 10 s. When a drift chain banks more than any before it, the window of
// that chain is copied aside: at the finish the phone's REPLAY shows the best
// drift of the run (or the last 10 s, when nothing was banked) from TV
// cameras on the trackside, a helicopter and a low chase, with a cut every
// 3 s. The photo mode freezes the scene and lets the phone orbit the camera
// around the car; the app then sends the frame to the phone as a picture.
#include "game.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>
#ifndef DK_HOST_SIM
#include <esp_heap_caps.h>
#endif

static inline float rclamp(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static inline float rwrap(float a) {
  while (a > 3.14159265f) a -= 6.2831853f;
  while (a < -3.14159265f) a += 6.2831853f;
  return a;
}

static uint32_t rpRng = 0x51f15e;
static inline float frand() {  // the replay's own (it never touches a race)
  rpRng = rpRng * 1664525u + 1013904223u;
  return (rpRng >> 8) * (1.0f / 16777216.0f);
}

static void* rpAlloc(size_t n) {
#ifdef DK_HOST_SIM
  return malloc(n);
#else
  void* p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  // no PSRAM: the internal RAM only with room to spare (Wi-Fi, the frames)
  if (!p && heap_caps_get_largest_free_block(MALLOC_CAP_8BIT) > n + 16384 &&
      heap_caps_get_free_size(MALLOC_CAP_8BIT) > n + 49152)
    p = heap_caps_malloc(n, MALLOC_CAP_8BIT);
  return p;
#endif
}

enum : uint8_t { RF_DRIFT = 1, RF_BRAKE = 2, RF_BOOST = 4, RF_GRASS = 8, RF_DIRT = 16 };
static const int RP_SLOTS = 6;  // the player and up to 5 bots
static const float RP_CUT = 3.0f;

void Game::rpReset() {
  if (rpOn) replayStop();
  rpHead = rpCount = rpBestN = 0;
  rpBestScore = 0;
  rpAcc = 0;
  rpCars = 1 + nbots;
  if (rpCars > RP_SLOTS) rpCars = RP_SLOTS;
  if (!rpRing) rpRing = (RpSnap*)rpAlloc(sizeof(RpSnap) * RP_N * RP_SLOTS);
  if (!rpBest) rpBest = (RpSnap*)rpAlloc(sizeof(RpSnap) * RP_N * RP_SLOTS);
  if (rpRing && !rpBest) { free(rpRing); rpRing = nullptr; }  // both or none
}

static void snapOf(const Car& c, void* out) {
  struct S { float x, y; int16_t hd, seg; int8_t steer, pitch; uint8_t slip, spd, fl, pad; };
  S& s = *(S*)out;
  s.x = c.pos.x;
  s.y = c.pos.y;
  s.hd = (int16_t)(rwrap(c.heading) * 10000);
  s.seg = (int16_t)c.seg;
  s.steer = (int8_t)rclamp(c.steerVis * 100, -127, 127);
  s.pitch = (int8_t)rclamp(c.pitch * 1000, -127, 127);
  s.slip = (uint8_t)rclamp(c.slip * 57.3f, 0, 255);
  s.spd = (uint8_t)rclamp(c.speed * 0.5f, 0, 255);
  s.fl = (c.drifting ? RF_DRIFT : 0) | (c.braking ? RF_BRAKE : 0) | (c.boost ? RF_BOOST : 0) | (c.onGrass ? RF_GRASS : 0) |
         (c.onDirt ? RF_DIRT : 0);
  s.pad = 0;
}

void Game::rpRecord(float dt) {
  if (!rpRing) return;
  rpAcc += dt;
  if (rpAcc < 1.0f / RP_HZ) return;
  rpAcc -= 1.0f / RP_HZ;
  RpSnap* row = rpRing + rpHead * RP_SLOTS;
  snapOf(car, &row[0]);
  for (int k = 1; k < rpCars; k++) snapOf(bots[k - 1], &row[k]);
  rpHead = (rpHead + 1) % RP_N;
  if (rpCount < RP_N) rpCount++;
}

// copy the last n samples of the ring, oldest first
static void ringCopy(const void* ring, int head, int count, int n, void* dst, size_t rowBytes) {
  if (n > count) n = count;
  for (int i = 0; i < n; i++) {
    int src = (head - n + i + Game::RP_N * 2) % Game::RP_N;
    memcpy((uint8_t*)dst + i * rowBytes, (const uint8_t*)ring + src * rowBytes, rowBytes);
  }
}

// a chain was banked: keep its window when it is the best of the run
void Game::rpKeep(uint32_t score) {
  if (!rpRing || !rpBest || score <= rpBestScore) return;
  int n = (int)((chainTime + 2.0f) * RP_HZ);
  if (n < RP_HZ * 4) n = RP_HZ * 4;  // at least 4 s: the entry and the exit
  if (n > rpCount) n = rpCount;
  if (n < RP_HZ) return;
  rpBestScore = score;
  ringCopy(rpRing, rpHead, rpCount, n, rpBest, sizeof(RpSnap) * RP_SLOTS);
  rpBestN = n;
}

bool Game::replayStart() {
  if (rpOn) return true;
  if (st != ST_FINISH || !rpBest) return false;
  if (rpBestN < RP_HZ) {  // nothing banked: the last seconds of the run
    int n = rpCount;
    if (n < RP_HZ) return false;
    ringCopy(rpRing, rpHead, rpCount, n, rpBest, sizeof(RpSnap) * RP_SLOTS);
    rpBestN = n;
  }
  rpSave[0] = car;
  for (int k = 1; k < rpCars; k++) rpSave[k] = bots[k - 1];
  rpOn = true;
  phOn = false;
  rpT = 0;
  rpCutT = 0;
  rpCuts = 0;
  rpCamType = 3;  // the first cut goes to the trackside
  for (int i = 0; i < MAX_SMOKE; i++) smoke[i].life = 0;
  rpApply(0);
  rpCamera();
  wipeT = 0.45f;
  return true;
}

void Game::replayStop() {
  if (!rpOn) return;
  car = rpSave[0];
  for (int k = 1; k < rpCars; k++) bots[k - 1] = rpSave[k];
  rpOn = phOn = false;
  camOv = false;
  for (int i = 0; i < MAX_SMOKE; i++) smoke[i].life = 0;
  wipeT = 0.45f;
}

void Game::photo(bool on) {
  if (on == phOn) return;
  if (on) {
    if (!rpOn && !replayStart()) return;  // the photo is taken of the replay scene
    phOn = true;
    phYaw = car.heading + 2.4f;  // a three-quarter front view
    phDist = 38;
  } else {
    phOn = false;
  }
}

// the cars at replay time t (s): the samples around t, blended
void Game::rpApply(float t) {
  float f = t * RP_HZ;
  int i0 = (int)f;
  if (i0 >= rpBestN - 1) i0 = rpBestN - 2;
  if (i0 < 0) i0 = 0;
  float u = rclamp(f - i0, 0, 1);
  const RpSnap* a = rpBest + i0 * RP_SLOTS;
  const RpSnap* b = rpBest + (i0 + 1) * RP_SLOTS;
  for (int k = 0; k < rpCars; k++) {
    Car& c = k == 0 ? car : bots[k - 1];
    const RpSnap &p = a[k], &q = b[k];
    float ha = p.hd / 10000.0f, hb = q.hd / 10000.0f;
    V2 np(p.x + (q.x - p.x) * u, p.y + (q.y - p.y) * u);
    V2 dv = np - c.pos;
    c.pos = np;
    c.heading = rwrap(ha + rwrap(hb - ha) * u);
    c.seg = u < 0.5f ? p.seg : q.seg;
    c.steerVis = (p.steer + (q.steer - p.steer) * u) / 100.0f;
    c.pitch = (p.pitch + (q.pitch - p.pitch) * u) / 1000.0f;
    c.slip = (p.slip + (q.slip - p.slip) * u) / 57.3f;
    c.speed = (p.spd + (q.spd - p.spd) * u) * 2.0f;
    float ch = cosf(c.heading), sh = sinf(c.heading);
    float dl = sqrtf(dv.x * dv.x + dv.y * dv.y);
    c.vel = dl > 0.01f && dl < 40 ? dv * (c.speed / dl) : V2(ch * c.speed, sh * c.speed);
    c.drifting = p.fl & RF_DRIFT;
    c.braking = p.fl & RF_BRAKE;
    c.boost = p.fl & RF_BOOST;
    c.onGrass = p.fl & RF_GRASS;
    c.onDirt = p.fl & RF_DIRT;
  }
}

// TV direction: a cut every 3 s between a trackside camera that pans with
// the car, a helicopter above it and a low chase on its flank
void Game::rpCamera() {
  const float carH = groundAt(car.pos, car.seg);
  float x, z, h, zoom = 1;
  if (phOn) {  // photo: orbit the car
    float pitch = 0.12f + (phDist - 18) * 0.006f;
    x = car.pos.x + cosf(phYaw) * phDist;
    z = car.pos.y + sinf(phYaw) * phDist;
    h = carH + 3 + phDist * tanf(pitch);
  } else if (rpCamType <= 1) {  // trackside, fixed where the car is going to be
    x = rpCamX;
    z = rpCamY;
    h = rpCamH;
    float dx = car.pos.x - x, dz = car.pos.y - z;
    zoom = rclamp(sqrtf(dx * dx + dz * dz) / 55.0f, 1.0f, 3.2f);  // the cameraman zooms in on the car far away
  } else if (rpCamType == 2) {  // helicopter: high, behind and to the side
    float yw = atan2f(car.vel.y, car.vel.x) + 0.7f * rpSide;
    x = car.pos.x - cosf(yw) * 46;
    z = car.pos.y - sinf(yw) * 46;
    h = carH + 52;
  } else {  // low chase on the flank (the side the car slides out)
    float yw = car.heading + 2.5f * rpSide;
    x = car.pos.x + cosf(yw) * 17;
    z = car.pos.y + sinf(yw) * 17;
    h = carH + 3.2f;
  }
  float dx = car.pos.x - x, dz = car.pos.y - z;
  float d = sqrtf(dx * dx + dz * dz);
  camOv = true;
  camOvX = x;
  camOvY = h;
  camOvZ = z;
  camOvYaw = atan2f(dz, dx);
  camOvPitch = atan2f(h - (carH + 2.5f), d > 1 ? d : 1);
  camOvZoom = zoom;
}

// one replay step: the clock, the cut, the cars, their smoke
void Game::rpStep(float dt, const Input& in) {
  if (phOn) {  // photo: frozen scene, the phone's wheel orbits, the pedals zoom
    phYaw = rwrap(phYaw - in.steer * 1.6f * dt);
    phDist = rclamp(phDist + (in.brake - in.throttle) * 40 * dt, 16, 120);
    rpCamera();
    return;
  }
  float len = (rpBestN - 1) / (float)RP_HZ;
  rpT += dt;
  if (rpT >= len) {  // loop, from a new camera
    rpT = 0;
    rpCutT = 0;
    for (int i = 0; i < MAX_SMOKE; i++) smoke[i].life = 0;
  }
  rpApply(rpT);
  rpCutT -= dt;
  if (rpCutT <= 0) {  // the director cuts
    rpCutT = RP_CUT;
    rpCuts++;
    rpCamType = (rpCamType + 1) % 4;
    rpSide = -rpSide;
    if (rpCamType <= 1) {
      // a camera on the side of the road where the car will be in 1.5 s
      int fi = (int)((rpT + 1.5f) * RP_HZ);
      if (fi > rpBestN - 1) fi = rpBestN - 1;
      int s = rpBest[fi * RP_SLOTS].seg;
      if (s < 0 || s >= track.n) s = car.seg;
      float off = track.wallAt(s) + 10;
      float side = rpCamType == 0 ? 1.0f : -1.0f;
      rpCamX = track.c[s].x + track.nrm[s].x * off * side;
      rpCamY = track.c[s].y + track.nrm[s].y * off * side;
      rpCamH = track.h[s] + 9 + 5 * rpCamType;
    }
  }
  // smoke for the drifting cars (the same rates as the race)
  for (int k = 0; k < rpCars; k++) {
    Car& c = k == 0 ? car : bots[k - 1];
    c.spinF = rwrap(c.spinF + c.speed * dt * 0.25f);
    c.spinR = rwrap(c.spinR + c.speed * dt * 0.25f);
    if (!c.drifting || c.onGrass || c.speed < 30) continue;
    smokeAcc += (k == 0 ? 1.0f : 0.35f) * dt * (12.0f + c.speed * 0.12f);
    float ch = cosf(c.heading), sh = sinf(c.heading);
    while (smokeAcc > 1) {
      smokeAcc -= 1;
      V2 rr(c.pos.x - ch * 6 + (-sh) * ((frand() - 0.5f) * 8), c.pos.y - sh * 6 + ch * ((frand() - 0.5f) * 8));
      spawnSmoke(rr, c.vel * 0.15f, c.onDirt);
    }
  }
  for (int i = 0; i < MAX_SMOKE; i++) {
    Smoke& s = smoke[i];
    if (s.life <= 0) continue;
    s.life -= dt * 1.3f;
    s.x += s.vx * dt;
    s.y += s.vy * dt;
    s.vx *= 0.96f;
    s.vy *= 0.96f;
    s.r += dt * 7.0f;
  }
  rpCamera();
}
