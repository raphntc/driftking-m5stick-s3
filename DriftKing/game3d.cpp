// DriftKing - 3D view of the race: chase camera, dusk sky with parallax
// mountains/city, striped grass, track with curbs and tyre walls, lamp
// posts, skid marks, tyre smoke and the low-poly car (render3d).
//
// The physics stays 2D (top-down plane); this file only draws it in 3D.
#include "game.h"
#include <math.h>

namespace {

// camera rig (world units = 2D game pixels; the car is ~16 long)
const float CAM_DIST = 30.0f;
const float CAM_H = 11.0f;
const float LOOK_AHEAD = 26.0f;
float FAR = 430.0f;  // view distance, set by the quality level
const float WALL_H = 5.0f;
const float CAR_SCALE = 3.85f;  // mesh (~4.2 long) -> 16 world units

inline uint8_t c8(float v) { return (uint8_t)(v < 0 ? 0 : (v > 255 ? 255 : v)); }
inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline uint32_t hash32(uint32_t x) {
  x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
  return x;
}

using Col = TCol;

// fog of the current map (set from the theme every frame)
Fog FOG;
void applyTheme(const Theme& th, float farK) {
  FAR = 430.0f * farK;
  FOG.start = th.fogStart * farK;
  FOG.end = th.fogEnd * farK;
  FOG.r = (uint8_t)th.fog.r; FOG.g = (uint8_t)th.fog.g; FOG.b = (uint8_t)th.fog.b;
}

inline uint16_t fogCol(const Col& c, float depth) { return shadeFog(c.r, c.g, c.b, depth, FOG); }

// per-frame buffers
Vec3 CC[Track::MAXP];   // camera-space track centre points
Vec3 CN[Track::MAXP];   // camera-space left normals (directions)
uint8_t VIS[Track::MAXP];

struct Seg { float z; int16_t i; };
Seg segs[Track::MAXP];

enum ItemKind : uint8_t { IT_WALL_L, IT_WALL_R, IT_LAMP_L, IT_LAMP_R, IT_CAR };
struct Item { float z; int16_t idx; uint8_t kind; };
const int MAX_ITEMS = Track::MAXP * 2 + 8;
Item items[MAX_ITEMS];

template <typename T>
void sortFarToNear(T* d, int n) {
  for (int i = 1; i < n; i++) {
    T k = d[i];
    int j = i - 1;
    while (j >= 0 && d[j].z < k.z) { d[j + 1] = d[j]; j--; }
    d[j + 1] = k;
  }
}

inline Vec3 dirToCam(const Cam3D& c, float x, float y, float z) {
  return {x * c.r.x + y * c.r.y + z * c.r.z, x * c.u.x + y * c.u.y + z * c.u.z, x * c.f.x + y * c.f.y + z * c.f.z};
}

}  // namespace

// ------------------------------------------------------------ sky + ground
void Game::drawSky(Canvas& g, const Cam3D& c, int horizon) {
  const Theme& th = *trackDef->theme;
  const Col SKY_TOP = th.skyTop, SKY_MID = th.skyMid, SKY_LOW = th.skyLow;
  const Col GRASS_A = th.grassA, GRASS_B = th.grassB;
  auto rgb = [](const Col& k) { return RGB(c8(k.r), c8(k.g), c8(k.b)); };
  // gradient sky
  for (int y = 0; y < horizon && y < scrH; y++) {
    float f = (float)y / (horizon > 1 ? horizon : 1);
    Col a = f < 0.55f ? SKY_TOP : SKY_MID, b = f < 0.55f ? SKY_MID : SKY_LOW;
    float k = f < 0.55f ? f / 0.55f : (f - 0.55f) / 0.45f;
    hlineDither(g, y, 0, scrW, a.r + (b.r - a.r) * k, a.g + (b.g - a.g) * k, a.b + (b.b - a.b) * k);
  }
  // setting sun at a fixed world direction
  const float SUN = th.sunAngle;
  float da = SUN - c.yaw;
  while (da > 3.14159f) da -= 6.28318f;
  while (da < -3.14159f) da += 6.28318f;
  if (fabsf(da) < 1.2f) {
    int sx = (int)(c.cx + c.focal * tanf(da));
    g.fillCircle(sx, horizon - 9, 13, rgb(th.sunOuter));
    g.fillCircle(sx, horizon - 9, 9, rgb(th.sunInner));
  }
  // far mountains (smooth) and near city/tree line (blocky), both locked to
  // the world direction -> parallax when the camera turns
  for (int x = 0; x < scrW; x += 3) {
    float a = c.yaw + atanf((x + 1.5f - c.cx) / c.focal);
    float hm = 9 + 6 * sinf(a * 3.0f) + 4 * sinf(a * 7.0f + 1.3f) + 2 * sinf(a * 13.0f + 2.1f);
    g.fillRect(x, horizon - (int)hm, 3, (int)hm, rgb(th.mountains));
  }
  for (int x = 0; x < scrW; x += 2) {
    float a = c.yaw + atanf((x + 1.0f - c.cx) / c.focal);
    int bucket = (int)floorf(a * 46.0f);
    uint32_t h = hash32((uint32_t)bucket * 2654435761u);
    if (h % 4 == 0) continue;
    int hb = 2 + (int)(h >> 8) % 9;
    g.fillRect(x, horizon - hb, 2, hb, rgb(th.city));
    if ((h >> 4) % 5 == 0 && hb > 4) g.drawPixel(x, horizon - hb + 2, rgb(th.cityLight));
  }

  // ground: grass with mowing stripes anchored to the world (speed cue)
  float s0 = (c.pos.x * cosf(c.yaw) + c.pos.z * sinf(c.yaw));
  float cp = cosf(c.pitch), sp = sinf(c.pitch);
  for (int y = horizon < 0 ? 0 : horizon; y < scrH; y++) {
    float v = (y + 0.5f - c.cy) / c.focal;
    float dy = -sp - v * cp;  // world-space vertical component of the ray
    if (dy >= -1e-4f) { g.drawFastHLine(0, y, scrW, fogCol(GRASS_A, FAR)); continue; }
    float t = c.pos.y / -dy;
    float dist = t * (cp - v * sp);
    int band = (int)floorf((dist + s0) / 22.0f);
    g.drawFastHLine(0, y, scrW, fogCol((band & 1) ? GRASS_A : GRASS_B, dist));
  }
}

// ------------------------------------------------------------ world
void Game::drawWorld3D(Canvas& g) {
  const Theme& th = *trackDef->theme;
  static const float FAR_K[3] = {0.62f, 0.8f, 1.0f};
  applyTheme(th, FAR_K[quality > 2 ? 2 : quality]);
  const Col ASPH_A = th.asphA, ASPH_B = th.asphB, LINE_C = th.line;
  const Col CURB_R = th.curbA, CURB_W = th.curbB, WALL_A = th.wallA, WALL_B = th.wallB;
  const int lampEvery = trackDef->lampEvery ? trackDef->lampEvery : 8;
  // ---- camera rig behind the car
  Cam3D c;
  c.yaw = camYaw;
  float cyw = cosf(camYaw), syw = sinf(camYaw);
  c.pos = {car.pos.x - cyw * CAM_DIST, CAM_H, car.pos.y - syw * CAM_DIST};
  c.pitch = atanf(CAM_H / (CAM_DIST + LOOK_AHEAD));
  c.focal = scrW * 0.58f;
  c.cx = scrW * 0.5f;
  c.cy = scrH * 0.50f;
  c.nearZ = 1.5f;
  c.setup();
  int horizon = (int)c.horizonY();

  drawSky(g, c, horizon);
  dkProf.mark(PF_SKY);

  // ---- transform track points
  const int n = track.n;
  const float tanHalf = c.cx / c.focal + 0.1f;
  const Vec3 up = dirToCam(c, 0, 1, 0);
  for (int i = 0; i < n; i++) {
    CC[i] = c.toCam(Vec3{track.c[i].x, 0, track.c[i].y});
    CN[i] = dirToCam(c, track.nrm[i].x, 0, track.nrm[i].y);
    const Vec3& p = CC[i];
    VIS[i] = p.z > -track.wallOff && p.z < FAR && fabsf(p.x) < p.z * tanHalf + track.wallOff + 30;
  }
  auto P = [&](int i, float off, float y) {
    return Vec3{CC[i].x + CN[i].x * off + up.x * y, CC[i].y + CN[i].y * off + up.y * y,
                CC[i].z + CN[i].z * off + up.z * y};
  };

  int ns = 0;
  for (int i = 0; i < n; i++) {
    int j = (i + 1) % n;
    if (!VIS[i] && !VIS[j]) continue;
    segs[ns].z = (CC[i].z + CC[j].z) * 0.5f;
    segs[ns].i = (int16_t)i;
    ns++;
  }
  sortFarToNear(segs, ns);

  // ---- pass 1: flat ground pieces (far -> near)
  Vec3 q[4];
  for (int k = 0; k < ns; k++) {
    int i = segs[k].i, j = (i + 1) % n;
    float z = segs[k].z;
    float h = track.halfW, c0 = h - 1, c1 = h + track.curbW;
    uint16_t cc = fogCol((i & 1) ? CURB_R : CURB_W, z);
    for (int sd = -1; sd <= 1; sd += 2) {
      q[0] = P(i, sd * c0, 0); q[1] = P(j, sd * c0, 0); q[2] = P(j, sd * c1, 0); q[3] = P(i, sd * c1, 0);
      fillPoly3D(g, c, q, 4, cc);
    }
    q[0] = P(i, h, 0); q[1] = P(j, h, 0); q[2] = P(j, -h, 0); q[3] = P(i, -h, 0);
    fillPoly3D(g, c, q, 4, fogCol(((i >> 1) & 1) ? ASPH_A : ASPH_B, z));
    if ((i & 3) < 2) {  // dashed centre line
      q[0] = P(i, 0.7f, 0); q[1] = P(j, 0.7f, 0); q[2] = P(j, -0.7f, 0); q[3] = P(i, -0.7f, 0);
      fillPoly3D(g, c, q, 4, fogCol(LINE_C, z));
    }
    if (i == 0) {  // checkered start/finish line
      const int cells = 8;
      float cw = (2 * h) / cells;
      for (int r = 0; r < 2; r++)
        for (int m = 0; m < cells; m++) {
          float o0 = -h + m * cw, o1 = o0 + cw;
          float t0 = r * 0.5f, t1 = t0 + 0.5f;  // fraction along the segment
          Vec3 a0 = P(i, o0, 0), a1 = P(i, o1, 0), b0 = P(j, o0, 0), b1 = P(j, o1, 0);
          auto lerp = [](const Vec3& a, const Vec3& b, float t) {
            return Vec3{a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t};
          };
          q[0] = lerp(a0, b0, t0); q[1] = lerp(a1, b1, t0); q[2] = lerp(a1, b1, t1); q[3] = lerp(a0, b0, t1);
          Col col = ((m + r) & 1) ? Col{20, 20, 20} : Col{245, 245, 245};
          fillPoly3D(g, c, q, 4, fogCol(col, z));
        }
    }
  }

  // ---- skid marks
  {
    int start = (skidHead - skidCount + MAX_SKID) % MAX_SKID;
    for (int k = 0; k < skidCount; k++) {
      const Skid& s = skids[(start + k) % MAX_SKID];
      float dx = s.x1 - c.pos.x, dz = s.y1 - c.pos.z;
      if (dx * dx + dz * dz > 260.0f * 260.0f) continue;
      Vec3 a = c.toCam(Vec3{(float)s.x1, 0.05f, (float)s.y1});
      Vec3 b = c.toCam(Vec3{(float)s.x2, 0.05f, (float)s.y2});
      // marks fade into the ground as they get old (G4)
      float age = (float)(skidCount - k) / MAX_SKID;
      Col dark = s.grass ? Col{80, 66, 40} : Col{30, 30, 34};
      const Col& base = s.grass ? th.grassA : th.asphA;
      float f = age * age * 0.85f;
      Col col{dark.r + (base.r - dark.r) * f, dark.g + (base.g - dark.g) * f, dark.b + (base.b - dark.b) * f};
      line3D(g, c, a, b, fogCol(col, a.z));
    }
  }

  // ---- car shadow
  {
    float ch = cosf(car.heading), sh = sinf(car.heading);
    float hl = 8.2f, hw = 4.0f;
    V2 Fw(ch * hl, sh * hl), Rt(-sh * hw, ch * hw);
    V2 pts[4] = {car.pos + Fw - Rt, car.pos + Fw + Rt, car.pos - Fw + Rt, car.pos - Fw - Rt};
    for (int k = 0; k < 4; k++) q[k] = c.toCam(Vec3{pts[k].x, 0.02f, pts[k].y});
    fillPoly3D(g, c, q, 4, RGB(28, 30, 34));
  }

  dkProf.mark(PF_GROUND);

  // ---- pass 2: vertical things + car, sorted far -> near
  int ni = 0;
  for (int k = 0; k < ns && ni < MAX_ITEMS - 6; k++) {
    int i = segs[k].i;
    items[ni++] = {segs[k].z, (int16_t)i, IT_WALL_L};
    items[ni++] = {segs[k].z, (int16_t)i, IT_WALL_R};
    if (i % lampEvery == lampEvery / 2) {
      items[ni++] = {segs[k].z, (int16_t)i, IT_LAMP_L};
      items[ni++] = {segs[k].z, (int16_t)i, IT_LAMP_R};
    }
  }
  Vec3 carC = c.toCam(Vec3{car.pos.x, 0, car.pos.y});
  items[ni++] = {carC.z, 0, IT_CAR};
  sortFarToNear(items, ni);

  CarPose pose;
  pose.x = car.pos.x;
  pose.z = car.pos.y;
  pose.heading = car.heading;
  {
    float lat = -car.vel.x * sinf(car.heading) + car.vel.y * cosf(car.heading);
    pose.roll = clampf(-lat * 0.0011f, -0.09f, 0.09f);  // lean out of the slide
  }
  pose.steer = car.steerVis * 0.45f;
  pose.scale = CAR_SCALE;
  pose.lift = 0.12f * sinf(time * 31.0f) * clampf(car.speed / 200.0f, 0, 1);

  for (int k = 0; k < ni; k++) {
    const Item& it = items[k];
    int i = it.idx, j = (i + 1) % n;
    switch (it.kind) {
      case IT_WALL_L:
      case IT_WALL_R: {
        float sd = it.kind == IT_WALL_L ? 1.0f : -1.0f;
        float o = sd * track.wallOff;
        q[0] = P(i, o, 0); q[1] = P(j, o, 0); q[2] = P(j, o, WALL_H); q[3] = P(i, o, WALL_H);
        fillPoly3D(g, c, q, 4, fogCol(((i >> 1) & 1) ? WALL_A : WALL_B, it.z));
        break;
      }
      case IT_LAMP_L:
      case IT_LAMP_R: {
        float sd = it.kind == IT_LAMP_L ? 1.0f : -1.0f;
        float o = sd * (track.wallOff + 7);
        Vec3 base = P(i, o, 0), top = P(i, o, 26), arm = P(i, o - sd * 7, 25);
        uint16_t pc = fogCol(th.pole, it.z);
        line3D(g, c, base, top, pc);
        line3D(g, c, top, arm, pc);
        if (arm.z > c.nearZ) {
          float sx, sy;
          c.project(arm, sx, sy);
          int r = (int)(1.6f * c.focal / arm.z);
          if (r < 1) r = 1;
          if (r > 5) r = 5;
          g.fillCircle((int)sx, (int)sy, r, fogCol(th.lamp, it.z));
        }
        break;
      }
      case IT_CAR:
        car3d::build(CAR_MODELS[carIdx]);
        car3d::draw(g, c, pose, paint, false, FOG);
        break;
    }
  }

  dkProf.mark(PF_ITEMS);

  // ---- tyre smoke / dust (on top): dithered, so it is see-through (G4)
  for (int k = 0; k < MAX_SMOKE; k++) {
    const Smoke& s = smoke[k];
    if (s.life <= 0) continue;
    Vec3 p = c.toCam(Vec3{s.x, 2.0f + (1 - s.life) * 6.0f, s.y});
    if (p.z < 14) continue;  // don't fill the screen with puffs right at the lens
    float sx, sy;
    c.project(p, sx, sy);
    int r = (int)(s.r * 0.8f * c.focal / p.z);
    if (r < 1) r = 1;
    if (r > 12) r = 12;
    Col col = s.dirt ? Col{150, 128, 92} : Col{215, 215, 222};
    float alpha = (s.dirt ? 0.45f : 0.65f) * fminf(1.0f, s.life * 1.3f);
    fillCircleDither(g, (int)sx, (int)sy, r, fogCol(col, p.z), alpha);
  }

  // ---- sparks from the wall
  for (int k = 0; k < MAX_SPARK; k++) {
    const Spark& s = sparks[k];
    if (s.life <= 0) continue;
    Vec3 a = c.toCam(Vec3{s.x, s.h, s.y});
    Vec3 b = c.toCam(Vec3{s.x - s.vx * 0.03f, s.h - s.vh * 0.03f, s.y - s.vy * 0.03f});
    line3D(g, c, a, b, s.life > 0.25f ? RGB(255, 240, 160) : RGB(255, 150, 40));
  }

  // ---- speed lines at the screen edges above ~170 km/h
  float fast = clampf((speedKmh() - 165) / 45.0f, 0, 1);
  if (fast > 0 && st == ST_RACE) {
    uint32_t seed = (uint32_t)(raceTime * 30) * 2654435761u;
    float cx = scrW * 0.5f, cy = scrH * 0.45f;
    for (int i = 0; i < 10; i++) {
      seed = seed * 1103515245u + 12345u;
      float ang = (seed >> 8) % 6283 / 1000.0f;
      float dx = cosf(ang), dy = sinf(ang) * 0.6f;
      float r0 = 70 + (seed >> 20) % 30, r1 = r0 + 18 + 25 * fast;
      lineDither(g, (int)(cx + dx * r0), (int)(cy + dy * r0), (int)(cx + dx * r1), (int)(cy + dy * r1),
                 RGB(235, 240, 255), 0.35f + 0.4f * fast);
    }
  }
  dkProf.mark(PF_FX);
}
