// DriftKing - 3D view of the race: chase camera, dusk sky with parallax
// mountains/city, striped grass, track with curbs and tyre walls, lamp
// posts, skid marks, tyre smoke and the low-poly car (render3d).
//
// The physics stays 2D (top-down plane); this file only draws it in 3D.
#include "game.h"
#include "scenery.h"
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

enum ItemKind : uint8_t { IT_WALL_L, IT_WALL_R, IT_LAMP_L, IT_LAMP_R, IT_CAR, IT_PROP, IT_CLIP, IT_GATE, IT_GHOST, IT_BOT, IT_TRAFFIC, IT_BWALL_L, IT_BWALL_R, IT_SIGNAL, IT_DECK, IT_LIVE };
struct Item { float z; int16_t idx; uint8_t kind; };
const int MAX_ITEMS = Track::MAXP * 2 + 96;
const int MAX_PROP_ITEMS = 56;  // MAPAS.md: up to ~40-50 visible objects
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
  const Theme& th = live;
  const Col SKY_TOP = th.skyTop, SKY_MID = th.skyMid, SKY_LOW = th.skyLow;
  const Col GRASS_A = th.grassA, GRASS_B = th.grassB;
  auto rgb = [](const Col& k) { return RGB(c8(k.r), c8(k.g), c8(k.b)); };
  // screen x of a world direction (or -1000 if behind)
  auto dirX = [&](float a) -> float {
    float da = a - c.yaw;
    while (da > 3.14159f) da -= 6.28318f;
    while (da < -3.14159f) da += 6.28318f;
    if (fabsf(da) > 1.3f) return -1000;
    return c.cx + c.focal * tanf(da);
  };
  // gradient sky (dithered, no banding)
  for (int y = 0; y < horizon && y < scrH; y++) {
    float f = (float)y / (horizon > 1 ? horizon : 1);
    Col a = f < 0.55f ? SKY_TOP : SKY_MID, b = f < 0.55f ? SKY_MID : SKY_LOW;
    float k = f < 0.55f ? f / 0.55f : (f - 0.55f) / 0.45f;
    hlineDither(g, y, 0, scrW, a.r + (b.r - a.r) * k, a.g + (b.g - a.g) * k, a.b + (b.b - a.b) * k);
  }
  // stars, fixed to the world, twinkling
  if (th.stars) {
    for (int k = 0; k < 70; k++) {
      uint32_t h = hash32(k * 7919u + 13);
      float a = (h % 6283) / 1000.0f;
      float x = dirX(a);
      if (x < 0 || x >= scrW) continue;
      int y = (int)((h >> 13) % (uint32_t)(horizon > 20 ? horizon - 16 : 4));
      bool tw = ((h >> 7) + (uint32_t)(time * 3)) % 9 == 0;
      g.drawPixel((int)x, y, tw ? RGB(120, 120, 160) : RGB(230, 230, 255));
    }
  }
  // sun at a fixed world direction (hidden by rain clouds and fog)
  if (weatherSel == 0 && th.sky != SKY_ROOM) {
    float sx = dirX(th.sunAngle);
    if (sx > -40 && sx < scrW + 40) {
      bool big = th.sky == SKY_NEON;
      int R = big ? 22 : 13, Ri = big ? 18 : 9, sy = horizon - (big ? 6 : 9);
      g.fillCircle((int)sx, sy, R, rgb(th.sunOuter));
      g.fillCircle((int)sx, sy, Ri, rgb(th.sunInner));
      if (big)  // synthwave sun: dark stripes on the lower half
        for (int k = 0; k < 5; k++) g.fillRect((int)sx - R, sy - 2 + k * 4, 2 * R + 1, 1 + k / 2, rgb(SKY_LOW));
    }
  }
  // clouds: two layers drifting at different speeds, see-through
  for (int k = 0; k < th.clouds; k++) {
    uint32_t h = hash32(k * 104729u + 7);
    int layer = k & 1;
    float a = (h % 6283) / 1000.0f + time * (layer ? 0.004f : 0.0025f);
    float x = dirX(a);
    if (x < -60 || x > scrW + 60) continue;
    int y = horizon - 14 - (int)((h >> 12) % 26) - layer * 6;
    if (y < 2) y = 2;
    int w = 10 + (int)((h >> 20) % 12) + layer * 6;
    float al = layer ? 0.55f : 0.4f;
    uint16_t cc = rgb(th.cloud);
    fillCircleDither(g, (int)x, y, w / 2, cc, al);
    fillCircleDither(g, (int)x + w / 2, y + 2, w / 3, cc, al);
    fillCircleDither(g, (int)x - w / 2, y + 2, w / 3, cc, al);
  }
  // far silhouettes, locked to the world direction -> parallax when turning
  switch (th.sky) {
    case SKY_NEON: {  // wireframe mountains
      int lastY = -1;
      for (int x = 0; x < scrW; x += 4) {
        float a = c.yaw + atanf((x + 2.0f - c.cx) / c.focal);
        float hm = 6 + 10 * fabsf(sinf(a * 3.0f)) * fabsf(sinf(a * 7.0f + 1.3f)) + 3 * fabsf(sinf(a * 17.0f));
        int y = horizon - (int)hm;
        if (lastY >= 0) g.drawLine(x - 4, lastY, x, y, rgb(th.mountains));
        g.drawFastVLine(x, y + 1, horizon - y - 1, rgb(th.city));
        lastY = y;
      }
      break;
    }
    case SKY_PORT: {  // container stacks and crane silhouettes
      for (int x = 0; x < scrW; x += 2) {
        float a = c.yaw + atanf((x + 1.0f - c.cx) / c.focal);
        int bucket = (int)floorf(a * 30.0f);
        uint32_t h = hash32((uint32_t)bucket * 2654435761u);
        int hb = 3 + (int)(h >> 8) % 6;
        g.fillRect(x, horizon - hb, 2, hb, rgb(th.city));
      }
      for (int k = 0; k < 9; k++) {
        float x = dirX(k * 0.7f + 0.3f);
        if (x < -30 || x > scrW + 30) continue;
        int X = (int)x, H = 26 + (k * 7) % 12;
        uint16_t cc = rgb(th.mountains);
        g.fillRect(X - 6, horizon - H, 2, H, cc);
        g.fillRect(X + 4, horizon - H, 2, H, cc);
        g.fillRect(X - 7, horizon - H, 14, 2, cc);
        g.fillRect(X - 22, horizon - H - 3, 30, 2, cc);  // jib
        g.drawLine(X, horizon - H - 8, X - 20, horizon - H - 3, cc);
        g.drawPixel(X, horizon - H - 9, rgb(th.cityLight));
      }
      break;
    }
    case SKY_MOUNTAIN: {  // two ranges of peaks (far pale, near dark) with cedar tips
      const uint16_t farC = rgb(th.mountains), nearC = rgb(th.city);
      for (int x = 0; x < scrW; x += 2) {
        float a = c.yaw + atanf((x + 1.0f - c.cx) / c.focal);
        int hf = (int)(22 + 14 * fabsf(sinf(a * 2.0f + 0.4f)) + 7 * sinf(a * 5.0f + 1.0f));
        int hn = (int)(9 + 6 * sinf(a * 4.0f + 2.0f) + 3 * fabsf(sinf(a * 11.0f)));
        if ((hash32((uint32_t)floorf(a * 120.0f)) & 3) == 0) hn += 3;  // tree tops
        if (hf > hn) g.fillRect(x, horizon - hf, 2, hf - hn, farC);  // far range only where it shows
        g.fillRect(x, horizon - hn, 2, hn, nearC);
      }
      break;
    }
    case SKY_GARAGE: {  // the city at night seen from the parking decks
      for (int x = 0; x < scrW; x += 2) {
        float a = c.yaw + atanf((x + 1.0f - c.cx) / c.focal);
        int bucket = (int)floorf(a * 28.0f);
        uint32_t h = hash32((uint32_t)bucket * 2654435761u + 77);
        int hb = 8 + (int)(h >> 8) % 34;
        g.fillRect(x, horizon - hb, 2, hb, rgb(th.city));
        for (int yy = horizon - hb + 3; yy < horizon - 2; yy += 4)
          if (((h >> ((yy & 15) + 4)) & 3) == 0) g.drawPixel(x, yy, rgb(th.cityLight));
      }
      break;
    }
    case SKY_ROOM: {  // Parte 15: the walls of a bedroom, seen from the floor
      const uint16_t wood = rgb(th.mountains), dark = rgb(th.city);
      // a window with the sky outside and its cross bars, two posters
      for (int k = 0; k < 3; k++) {
        static const float A[3] = {0.4f, 2.4f, 4.3f};
        float x = dirX(A[k]);
        if (x < -60 || x > scrW + 60) continue;
        int X = (int)x;
        if (k == 0) {
          g.fillRect(X - 34, horizon - 92, 68, 58, RGB(236, 236, 230));
          g.fillRect(X - 31, horizon - 89, 62, 52, rgb(th.cityLight));
          g.fillRect(X - 31, horizon - 52, 62, 15, RGB(120, 190, 110));  // the garden
          g.fillRect(X - 1, horizon - 89, 3, 52, RGB(236, 236, 230));
          g.fillRect(X - 31, horizon - 64, 62, 3, RGB(236, 236, 230));
        } else {  // posters: a car and a sun
          uint16_t pc = k == 1 ? RGB(30, 40, 90) : RGB(250, 120, 60);
          g.fillRect(X - 14, horizon - 84, 28, 38, pc);
          g.fillRect(X - 11, horizon - 81, 22, 32, k == 1 ? RGB(250, 200, 40) : RGB(255, 220, 120));
          g.fillRect(X - 8, horizon - 62, 16, 5, k == 1 ? RGB(220, 40, 40) : RGB(250, 120, 60));
        }
      }
      // furniture against the walls: the bed, the desk on its legs, a
      // bookshelf with coloured spines (locked to the world: parallax)
      for (int x = 0; x < scrW; x += 2) {
        float a = c.yaw + atanf((x + 1.0f - c.cx) / c.focal);
        float u = a * 0.954929f;  // 6 pieces around the room
        int piece = (int)floorf(u);
        float f = u - piece;
        uint32_t h = hash32((uint32_t)(piece * 7 + 11));
        switch (h % 3) {
          case 0:  // bed: mattress on a frame
            if (f > 0.1f && f < 0.8f) {
              g.fillRect(x, horizon - 30, 2, 30, wood);
              g.fillRect(x, horizon - 38, 2, 8, RGB(240, 240, 250));
              if (f < 0.16f) g.fillRect(x, horizon - 54, 2, 24, dark);  // headboard
            }
            break;
          case 1:  // desk: a top and two legs
            if (f > 0.2f && f < 0.7f) {
              g.fillRect(x, horizon - 50, 2, 4, wood);
              if (f < 0.24f || f > 0.66f) g.fillRect(x, horizon - 46, 2, 46, dark);
            }
            break;
          default:  // bookshelf
            if (f > 0.3f && f < 0.6f) {
              g.fillRect(x, horizon - 70, 2, 70, wood);
              for (int sh = 0; sh < 3; sh++) {
                uint32_t b = hash32((uint32_t)(x / 2) * 31u + sh);
                static const uint16_t SP[5] = {RGB(200, 50, 50), RGB(40, 90, 170), RGB(240, 200, 60), RGB(40, 140, 80), RGB(150, 60, 140)};
                g.fillRect(x, horizon - 66 + sh * 22, 2, 14 + (int)(b % 5), SP[b % 5]);
              }
            }
            break;
        }
      }
      g.fillRect(0, horizon - 3, scrW, 3, RGB(240, 240, 236));  // skirting board
      break;
    }
    case SKY_COAST:  // low hills and a skyline of tall buildings
    case SKY_HILLS:
    default: {
      for (int x = 0; x < scrW; x += 3) {
        float a = c.yaw + atanf((x + 1.5f - c.cx) / c.focal);
        float hm = 9 + 6 * sinf(a * 3.0f) + 4 * sinf(a * 7.0f + 1.3f) + 2 * sinf(a * 13.0f + 2.1f);
        if (th.sky == SKY_COAST) hm *= 0.55f;
        g.fillRect(x, horizon - (int)hm, 3, (int)hm, rgb(th.mountains));
      }
      bool coast = th.sky == SKY_COAST;
      for (int x = 0; x < scrW; x += 2) {
        float a = c.yaw + atanf((x + 1.0f - c.cx) / c.focal);
        int bucket = (int)floorf(a * (coast ? 36.0f : 46.0f));
        uint32_t h = hash32((uint32_t)bucket * 2654435761u);
        if (h % 4 == 0) continue;
        if (coast && sinf(a) > 0.2f) continue;  // the city on the land side only
        int hb = coast ? 6 + (int)(h >> 8) % 18 : 2 + (int)(h >> 8) % 9;
        g.fillRect(x, horizon - hb, 2, hb, rgb(th.city));
        if ((h >> 4) % 5 == 0 && hb > 4) g.drawPixel(x, horizon - hb + 2, rgb(th.cityLight));
        if (coast && (h >> 6) % 3 == 0 && hb > 10) g.drawPixel(x, horizon - hb + 6, rgb(th.cityLight));
      }
      break;
    }
  }

  // ground
  float s0 = (c.pos.x * cosf(c.yaw) + c.pos.z * sinf(c.yaw));
  float cp = cosf(c.pitch), sp = sinf(c.pitch);
  const Col EX = th.extra;
  int lastBand = 1 << 30;
  for (int y = horizon < 0 ? 0 : horizon; y < scrH; y++) {
    float v = (y + 0.5f - c.cy) / c.focal;
    float dy = -sp - v * cp;  // world-space vertical component of the ray
    if (dy >= -1e-4f) { g.drawFastHLine(0, y, scrW, fogCol(th.ground == GROUND_SAND ? EX : GRASS_A, FAR)); continue; }
    float t = c.pos.y / -dy;
    float dist = t * (cp - v * sp);
    switch (th.ground) {
      case GROUND_SAND: {  // beach sand near, the sea far away (with glints)
        if (dist > 230) {
          g.drawFastHLine(0, y, scrW, fogCol(EX, dist));
          uint32_t h = hash32((uint32_t)y * 977u + (uint32_t)(time * 4));
          if (h % 3 == 0) g.drawFastHLine((int)(h >> 8) % scrW, y, 3 + (h >> 20) % 6, fogCol(Col{220, 236, 250}, dist));
        } else {
          int band = (int)floorf((dist + s0) / 30.0f);
          g.drawFastHLine(0, y, scrW, fogCol((band & 1) ? GRASS_A : GRASS_B, dist));
        }
        break;
      }
      case GROUND_CONCRETE: {  // slabs with dark joints
        int band = (int)floorf((dist + s0) / 26.0f);
        Col k = band != lastBand && lastBand != (1 << 30) ? Col{GRASS_A.r * 0.7f, GRASS_A.g * 0.7f, GRASS_A.b * 0.7f}
                                                          : ((band & 1) ? GRASS_A : GRASS_B);
        lastBand = band;
        g.drawFastHLine(0, y, scrW, fogCol(k, dist));
        break;
      }
      case GROUND_FOREST: {  // dark forest floor with a little texture
        uint32_t hh = hash32((uint32_t)floorf((dist + s0) / 9.0f));
        g.drawFastHLine(0, y, scrW, fogCol((hh & 3) ? GRASS_A : GRASS_B, dist));
        break;
      }
      case GROUND_CARPET: {  // Parte 15: a rug with a border, woven in fine bands
        int band = (int)floorf((dist + s0) / 7.0f);
        int big = (int)floorf((dist + s0) / 210.0f);
        float in = (dist + s0) - big * 210.0f;
        Col k = in < 14 ? EX : ((band & 1) ? GRASS_A : GRASS_B);
        g.drawFastHLine(0, y, scrW, fogCol(k, dist));
        break;
      }
      case GROUND_GRID: {  // dark floor, light lines drawn below
        g.drawFastHLine(0, y, scrW, fogCol(GRASS_A, dist));
        break;
      }
      default: {  // grass with mowing stripes anchored to the world (speed cue)
        int band = (int)floorf((dist + s0) / 22.0f);
        g.drawFastHLine(0, y, scrW, fogCol((band & 1) ? GRASS_A : GRASS_B, dist));
        break;
      }
    }
  }
  // neon grid: world-aligned lines on the floor
  if (th.ground == GROUND_GRID) {
    const float G = 64.0f, R = 288.0f;  // coarse: each line costs a full scan
    float gx0 = floorf((c.pos.x - R) / G) * G, gz0 = floorf((c.pos.z - R) / G) * G;
    for (float x = gx0; x <= c.pos.x + R; x += G) {
      Vec3 a = c.toCam(Vec3{x, 0, c.pos.z - R}), b = c.toCam(Vec3{x, 0, c.pos.z + R});
      line3D(g, c, a, b, fogCol(EX, 140));
    }
    for (float z = gz0; z <= c.pos.z + R; z += G) {
      Vec3 a = c.toCam(Vec3{c.pos.x - R, 0, z}), b = c.toCam(Vec3{c.pos.x + R, 0, z});
      line3D(g, c, a, b, fogCol(EX, 140));
    }
  }
}

// ------------------------------------------------------------ world
// pose of a car for drawing (G5/K6): lean out of the slide, dive under
// braking, wheels turning and steering, brake and pop-up lights
static CarPose poseOf(const Car& k, float lights) {
  CarPose p;
  p.x = k.pos.x;
  p.z = k.pos.y;
  p.heading = k.heading;
  float lat = -k.vel.x * sinf(k.heading) + k.vel.y * cosf(k.heading);
  p.roll = clampf(-lat * 0.0011f, -0.09f, 0.09f);
  p.pitch = k.pitch;
  p.steer = k.steerVis * 0.45f;
  p.scale = CAR_SCALE;
  p.spinF = k.spinF;
  p.spinR = k.spinR;
  p.brake = k.braking;
  p.lights = lights;
  return p;
}

// shadow of a car: the convex hull of its footprint and the footprint moved
// away from the sun
static void shadowOf(Canvas& g, const Cam3D& c, const Car& k, V2 off, float y) {
  const CarModel& m = CAR_MODELS[k.model];
  float ch = cosf(k.heading), sh = sinf(k.heading);
  float hl = (m.sec[0].x - m.sec[m.nsec - 1].x) * 0.5f * CAR_SCALE * 0.95f;
  float hw = (m.wheelZ + m.wheelHW) * CAR_SCALE;
  V2 Fw(ch * hl, sh * hl), Rt(-sh * hw, ch * hw);
  V2 p[8] = {k.pos + Fw - Rt, k.pos + Fw + Rt, k.pos - Fw + Rt, k.pos - Fw - Rt};
  for (int i = 0; i < 4; i++) p[4 + i] = p[i] + off;
  int np = (off.x * off.x + off.y * off.y) > 0.01f ? 8 : 4;
  // gift wrapping (at most 8 points)
  int hull[8], nh = 0, start = 0;
  for (int i = 1; i < np; i++)
    if (p[i].x < p[start].x || (p[i].x == p[start].x && p[i].y < p[start].y)) start = i;
  int cur = start;
  do {
    hull[nh++] = cur;
    int nx = (cur + 1) % np;
    for (int i = 0; i < np; i++) {
      float cr = (p[nx].x - p[cur].x) * (p[i].y - p[cur].y) - (p[nx].y - p[cur].y) * (p[i].x - p[cur].x);
      if (cr < 0) nx = i;
    }
    cur = nx;
  } while (cur != start && nh < 8);
  Vec3 q[8];
  for (int i = 0; i < nh; i++) q[i] = c.toCam(Vec3{p[hull[i]].x, y, p[hull[i]].y});
  fillPoly3D(g, c, q, nh, RGB(28, 30, 34));
}

void Game::drawWorld3D(Canvas& g) {
  // Mp7: the blackout puts the city's lights out (the theme, for this frame)
  const float bo = track.nlive ? blackout() : 0.0f;
  Theme saved;
  if (bo > 0) {
    saved = live;
    const TCol off{20, 18, 26};
    live.cityLight = off;
    live.lamp = off;
    live.extra = TCol{40, 30, 50};
    live.skyLow = TCol{live.skyLow.r * 0.35f, live.skyLow.g * 0.35f, live.skyLow.b * 0.35f};
    live.skyMid = TCol{live.skyMid.r * 0.5f, live.skyMid.g * 0.5f, live.skyMid.b * 0.5f};
    live.line = TCol{live.line.r * 0.4f, live.line.g * 0.4f, live.line.b * 0.4f};
    live.curbA = TCol{live.curbA.r * 0.35f, live.curbA.g * 0.35f, live.curbA.b * 0.35f};
    for (TCol* t : {&live.asphA, &live.asphB, &live.wallA, &live.wallB, &live.grassA, &live.grassB, &live.city, &live.curbB})
      *t = TCol{t->r * 0.45f, t->g * 0.45f, t->b * 0.5f};
    live.skyTop = TCol{2, 2, 6};
    live.fog = TCol{4, 4, 8};
    live.fogStart = 25;
    live.fogEnd = 190;
    live.light = 2;
  }
  const Theme& th = live;
  static const float FAR_K[3] = {0.62f, 0.8f, 1.0f};
  applyTheme(th, FAR_K[quality > 2 ? 2 : quality]);
  const Col ASPH_A = th.asphA, ASPH_B = th.asphB, LINE_C = th.line;
  const Col CURB_R = th.curbA, CURB_W = th.curbB, WALL_A = th.wallA, WALL_B = th.wallB;
  const int lampEvery = trackDef->lampEvery;  // 0 = no lamp posts
  // ---- camera rig behind the car
  Cam3D c;
  const float speedK = clampf(car.speed / 230.0f, 0, 1);
  const bool bumper = camMode == CAM_BUMPER && !camOv, top = camMode == CAM_TOP && !camOv;
  if (camOv) {  // G11: the replay's TV cameras and the photo orbit
    c.yaw = camOvYaw;
    c.pos = {camOvX, camOvY - groundAt(car.pos, car.seg), camOvZ};
    c.pitch = camOvPitch;
  } else if (bumper) {  // G8: low on the front (or rear) bumper, along the car
    float yw = car.heading + (lookBack ? 3.14159f : 0);
    float hx = cosf(car.heading), hz = sinf(car.heading), d = lookBack ? -7.5f : 6.5f;
    c.yaw = yw;
    c.pos = {car.pos.x + hx * d, 3.4f, car.pos.y + hz * d};
    c.pitch = 0.05f;
  } else if (top) {  // G8: retro view from above, a little behind the car
    float yw = camYaw + (lookBack ? 3.14159f : 0);
    float cyw = cosf(yw), syw = sinf(yw);
    c.yaw = yw;
    c.pos = {car.pos.x - cyw * 26, 78, car.pos.y - syw * 26};
    c.pitch = 1.12f;
  } else {  // chase: swings out with the drift
    float yw = camYaw + (lookBack ? 3.14159f : 0) - camSway * 0.22f;
    float cyw = cosf(yw), syw = sinf(yw);
    float side = camSway * 5.0f;  // slide the camera to the outside of the drift
    c.yaw = yw;
    c.pos = {car.pos.x - cyw * CAM_DIST - syw * side, CAM_H, car.pos.y - syw * CAM_DIST + cyw * side};
    c.pitch = atanf(CAM_H / (CAM_DIST + LOOK_AHEAD));
  }
  // Mp3: heights are drawn relative to the road under the car, and the
  // camera tilts with the slope ahead
  const float hRef = groundAt(car.pos, car.seg);
  if (track.hilly && !top && !camOv) {
    int a = car.seg, b = (car.seg + 4) % track.n;
    V2 dv = track.c[b] - track.c[a];
    float run = sqrtf(dv.x * dv.x + dv.y * dv.y);
    if (run > 1) c.pitch -= atanf((track.h[b] - track.h[a]) / run) * (lookBack ? -0.6f : 0.6f);
  }
  c.focal = scrW * (bumper ? 0.5f : 0.58f) * (top ? 1.0f : 1.0f - 0.14f * speedK);  // G8: wider at speed
  if (camOv) c.focal = scrW * 0.58f * camOvZoom;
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
  const float VFAR = FOG.end + 10 < FAR ? FOG.end + 10 : FAR;  // past the fog end all is fog colour
  const Vec3 up = dirToCam(c, 0, 1, 0);
  for (int i = 0; i < n; i++) {
    CC[i] = c.toCam(Vec3{track.c[i].x, track.h[i] - hRef, track.c[i].y});
    CN[i] = dirToCam(c, track.nrm[i].x, 0, track.nrm[i].y);
    const Vec3& p = CC[i];
    float wo = track.wallAt(i);
    VIS[i] = p.z > -wo && p.z < VFAR && fabsf(p.x) < p.z * tanHalf + wo + 30;
    // stacked decks (garage, bridge): only the deck the car is on and its neighbours
    if (th.sky == SKY_GARAGE && fabsf(track.h[i] - hRef) > 15 && fabsf(p.x) < 400) VIS[i] = VIS[i] && p.z > 160;
  }
  // G10: the viaduct maps draw with the depth buffer (allocated the first
  // time), only while the crossing is in sight: elsewhere the painter's order
  // is right and costs less
  g_zbuf = nullptr;
  if (track.deck && !noDepth) {
    bool cross = false;
    for (int k = 0; k < track.ncross && !cross; k++) {
      int i = track.crossSeg[k];
      cross = VIS[i] && CC[i].z < 380;
    }
    if (cross && zbufAlloc(g.width(), g.height())) zbufClear(g.width(), g.height());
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
  // quad between points i and j, offsets oi/oj across, at height y
  auto quad = [&](int i, int j, float oi0, float oj0, float oi1, float oj1, float y, uint16_t col) {
    q[0] = P(i, oi0, y); q[1] = P(j, oj0, y); q[2] = P(j, oj1, y); q[3] = P(i, oi1, y);
    fillPoly3D(g, c, q, 4, col);
  };
  const bool hilly = track.hilly;
  // Mp7: the open bridge shows the water; the train's rails cross the road
  int brSeg = -1;
  for (int L = 0; L < track.nlive; L++)
    if (track.live[L].kind == LIVE_BRIDGE && bridgeAngle(L) > 0.02f) brSeg = track.live[L].seg;
  for (int k = 0; k < ns; k++) {
    int i = segs[k].i, j = (i + 1) % n;
    float z = segs[k].z;
    if (brSeg >= 0 && ((i - brSeg + 3 + n) % n) < 6) {
      float w = track.wallAt(i) + 2;
      quad(i, j, w, w, -w, -w, -8, fogCol(Col{20, 52, 86}, z));
      continue;
    }
    float hi = track.halfWAt(i), hj = track.halfWAt(j);
    float ci1 = hi + track.curbW, cj1 = hj + track.curbW;
    // a strip of hillside next to the road hides the flat ground plane where the road is off its level
    if (hilly && !track.deck && (fabsf(track.h[i] - hRef) > 2 || fabsf(track.h[j] - hRef) > 2)) {
      float wi = track.wallAt(i) + 26, wj = track.wallAt(j) + 26;
      uint16_t gc = fogCol((i >> 2) & 1 ? th.grassA : th.grassB, z);
      for (int sd = -1; sd <= 1; sd += 2) quad(i, j, sd * ci1, sd * cj1, sd * wi, sd * wj, 0, gc);
    }
    // curbs; on a touge the inside of a curve is a concrete gutter (Mp3b)
    for (int sd = -1; sd <= 1; sd += 2) {
      bool gut = track.gutter && track.bend[i] == sd;
      uint16_t cc = gut ? fogCol(Col{120, 122, 118}, z) : fogCol((i & 1) ? CURB_R : CURB_W, z);
      if (track.gutter && !gut) cc = fogCol(th.asphB, z);
      quad(i, j, sd * (hi - 1), sd * (hj - 1), sd * ci1, sd * cj1, gut ? -0.6f : 0, cc);
    }
    if (track.surf[i]) {  // dirt stretch (F7): brown, no painted line
      quad(i, j, hi, hj, -hi, -hj, 0, fogCol(((i >> 1) & 1) ? dirtA : dirtB, z));
    } else {
      quad(i, j, hi, hj, -hi, -hj, 0, fogCol(((i >> 1) & 1) ? ASPH_A : ASPH_B, z));
    }
    if ((i & 3) < 2 && !track.surf[i]) quad(i, j, 0.7f, 0.7f, -0.7f, -0.7f, 0, fogCol(LINE_C, z));  // dashed centre line
    float h = hi;
    // Mp6: stop line and zebra crossing at the traffic lights
    for (int L = 0; L < track.nlights; L++) {
      if (i == track.lightSeg[L]) {
        Vec3 a0 = P(i, h, 0), a1 = P(i, -h, 0), b0 = P(j, h, 0), b1 = P(j, -h, 0);
        auto lerp = [](const Vec3& a, const Vec3& b, float t) {
          return Vec3{a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t};
        };
        q[0] = lerp(a0, b0, 0.0f); q[1] = lerp(a1, b1, 0.0f); q[2] = lerp(a1, b1, 0.2f); q[3] = lerp(a0, b0, 0.2f);
        fillPoly3D(g, c, q, 4, fogCol(LINE_C, z));
      }
      if (i == (track.lightSeg[L] + 1) % n && z < 200) {
        const int cells = 9;
        float cw = (2 * h) / cells;
        for (int m = 0; m < cells; m += 2) {
          float o0 = -h + m * cw + cw * 0.15f, o1 = o0 + cw * 0.7f;
          q[0] = P(i, o0, 0); q[1] = P(i, o1, 0); q[2] = P(j, o1, 0); q[3] = P(j, o0, 0);
          fillPoly3D(g, c, q, 4, fogCol(Col{236, 236, 230}, z));
        }
      }
    }
    for (int L = 0; L < track.nlive; L++) {
      if (track.live[L].kind != LIVE_TRAIN || i != track.live[L].seg) continue;
      float w = track.wallAt(i) + 170;
      V2 tg = track.c[j] - track.c[i];
      float tl = sqrtf(tg.x * tg.x + tg.y * tg.y);
      if (tl < 1e-3f) continue;
      tg = tg * (1.0f / tl);
      const V2 o = track.c[i], nm = track.nrm[i];
      auto Wp = [&](float across, float along) {
        V2 p = o + nm * across + tg * along;
        return c.toCam(Vec3{p.x, track.h[i] - hRef + 0.05f, p.y});
      };
      q[0] = Wp(w, -5); q[1] = Wp(w, 5); q[2] = Wp(-w, 5); q[3] = Wp(-w, -5);
      fillPoly3D(g, c, q, 4, fogCol(Col{110, 104, 96}, z));  // concrete pad and ballast
      for (int r = -1; r <= 1; r += 2) {
        q[0] = Wp(w, r * 2.6f - 0.5f); q[1] = Wp(w, r * 2.6f + 0.5f); q[2] = Wp(-w, r * 2.6f + 0.5f); q[3] = Wp(-w, r * 2.6f - 0.5f);
        fillPoly3D(g, c, q, 4, fogCol(Col{60, 58, 62}, z));
      }
    }
    if (i == 0 || (sprintOn() && i == track.sprintEnd)) {  // checkered start/finish line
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

  // ---- Mp6: the shortcut's asphalt (flat maps only), drawn over the ground
  if (track.bn) {
    auto W = [&](V2 p, float y) { return c.toCam(Vec3{p.x, y - hRef, p.y}); };
    for (int k = track.bn - 2; k >= 0; k--) {
      V2 a = track.bc[k], b = track.bc[k + 1];
      Vec3 ca = W(a, 0), cb = W(b, 0);
      if ((ca.z < -40 && cb.z < -40) || (ca.z > VFAR && cb.z > VFAR)) continue;
      if (fabsf(ca.x) > fabsf(ca.z) * tanHalf + 80 && fabsf(cb.x) > fabsf(cb.z) * tanHalf + 80) continue;
      float zz = (ca.z + cb.z) * 0.5f;
      V2 na = track.bnrm[k], nb = track.bnrm[k + 1];
      float hw = track.bHalf, cw = track.bHalf + track.curbW;
      for (int sd = -1; sd <= 1; sd += 2) {
        q[0] = W(a + na * (sd * hw), 0); q[1] = W(b + nb * (sd * hw), 0);
        q[2] = W(b + nb * (sd * cw), 0); q[3] = W(a + na * (sd * cw), 0);
        fillPoly3D(g, c, q, 4, fogCol((k & 1) ? CURB_R : CURB_W, zz));
      }
      q[0] = W(a + na * hw, 0); q[1] = W(b + nb * hw, 0); q[2] = W(b - nb * hw, 0); q[3] = W(a - na * hw, 0);
      fillPoly3D(g, c, q, 4, fogCol(((k >> 1) & 1) ? ASPH_A : ASPH_B, zz));
    }
  }

  // ---- skid marks
  {
    int start = (skidHead - skidCount + MAX_SKID) % MAX_SKID;
    for (int k = 0; k < skidCount; k++) {
      const Skid& s = skids[(start + k) % MAX_SKID];
      float dx = s.x1 - c.pos.x, dz = s.y1 - c.pos.z;
      if (dx * dx + dz * dz > 260.0f * 260.0f) continue;
      Vec3 a = c.toCam(Vec3{(float)s.x1, s.h - hRef + 0.05f, (float)s.y1});
      Vec3 b = c.toCam(Vec3{(float)s.x2, s.h - hRef + 0.05f, (float)s.y2});
      // marks fade into the ground as they get old (G4)
      float age = (float)(skidCount - k) / MAX_SKID;
      Col dark = s.grass ? Col{80, 66, 40} : Col{30, 30, 34};
      const Col& base = s.grass ? th.grassA : th.asphA;
      float f = age * age * 0.85f;
      Col col{dark.r + (base.r - dark.r) * f, dark.g + (base.g - dark.g) * f, dark.b + (base.b - dark.b) * f};
      line3D(g, c, a, b, fogCol(col, a.z));
    }
  }

  // ---- car shadows (G5): cast away from the sun, long at dusk, short at
  // noon, just a dark patch under the car at night
  {
    float sl = th.light == 0 ? 2.5f : (th.light == 1 ? 7.0f : 0.0f);
    V2 off(-cosf(th.sunAngle) * sl, -sinf(th.sunAngle) * sl);
    for (int b = -1; b < (hideBots ? 0 : nbots); b++) {
      const Car& k = b < 0 ? car : bots[b];
      float y = 0.02f;
      if (b >= 0) {
        V2 d = k.pos - car.pos;
        if (d.x * d.x + d.y * d.y > 150.0f * 150.0f) continue;
        y = groundAt(k.pos, k.seg) - hRef + 0.02f;
      }
      shadowOf(g, c, k, off, y);
    }
  }

  // ---- G6 night: light pools under the lamps and the headlight beams,
  // added to the road already drawn
  const bool night = th.light == 2;
  const bool rain = weatherSel == 1;
  if (night && lampEvery) {
    for (int k = 0; k < ns; k++) {
      int i = segs[k].i;
      if (i % lampEvery != lampEvery / 2 || segs[k].z > 200) continue;
      for (int sd = -1; sd <= 1; sd += 2) {
        float o = sd * track.wallAt(i);  // pool under the lamp arm, reaching into the road
        int j = (i + 1) % n, h0 = (i + n - 1) % n;
        q[0] = P(h0, o, 0.05f); q[1] = P(j, o, 0.05f); q[2] = P(j, o - sd * 22, 0.05f); q[3] = P(h0, o - sd * 22, 0.05f);
        fillPoly3DAdd(g, c, q, 4, RGB(64, 52, 20));
      }
    }
  }
  if (night) {
    float ch = cosf(car.heading), sh = sinf(car.heading);
    V2 Fw(ch, sh), Rt(-sh, ch);
    auto beam = [&](float d0, float d1, float w0, float w1, uint16_t lc) {
      V2 a = car.pos + Fw * d0, b = car.pos + Fw * d1;
      V2 pts[4] = {a - Rt * w0, a + Rt * w0, b + Rt * w1, b - Rt * w1};
      for (int k = 0; k < 4; k++) q[k] = c.toCam(Vec3{pts[k].x, 0.06f, pts[k].y});
      fillPoly3DAdd(g, c, q, 4, lc);
    };
    beam(8, 70, 3.5f, 20, RGB(64, 60, 34));
  }
  // wet road: lamps shine on it as long wobbly streaks
  if (rain && night && lampEvery) {
    for (int k = 0; k < ns; k++) {
      int i = segs[k].i;
      if (i % lampEvery != lampEvery / 2 || segs[k].z > 220) continue;
      for (int sd = -1; sd <= 1; sd += 2) {
        Vec3 a = P(i, sd * (track.wallAt(i) - 2), 0), t = P(i, sd * track.wallAt(i), 25);
        if (a.z <= c.nearZ || t.z <= c.nearZ) continue;
        float ax, ay, tx, ty;
        c.project(a, ax, ay);
        c.project(t, tx, ty);
        int len = (int)((ay - ty) * 0.8f);
        for (int yy = 0; yy < len; yy += 2) {
          int wob = (int)(1.5f * sinf(time * 9 + yy * 0.7f));
          lineDither(g, (int)ax + wob - 1, (int)ay + yy, (int)ax + wob + 1, (int)ay + yy, fogCol(th.lamp, segs[k].z), 0.5f);
        }
      }
    }
  }

  dkProf.mark(PF_GROUND);

  // a camera moved down by y: draws an object made for flat ground at height y
  auto camAt = [&](float y) { Cam3D k = c; k.pos.y -= y; return k; };

  // ---- pass 2: vertical things + car, sorted far -> near
  int ni = 0;
  for (int k = 0; k < ns && ni < MAX_ITEMS - 6; k++) {
    int i = segs[k].i;
    items[ni++] = {segs[k].z, (int16_t)i, IT_WALL_L};
    items[ni++] = {segs[k].z, (int16_t)i, IT_WALL_R};
    if (track.deck && !hideDeck && (track.h[i] > 3 || track.h[(i + 1) % n] > 3)) items[ni++] = {segs[k].z + 0.5f, (int16_t)i, IT_DECK};
    if (lampEvery && i % lampEvery == lampEvery / 2) {
      items[ni++] = {segs[k].z, (int16_t)i, IT_LAMP_L};
      items[ni++] = {segs[k].z, (int16_t)i, IT_LAMP_R};
    }
  }
  // Mp6: the shortcut's barriers and the traffic lights
  if (track.bn)
    for (int k = 0; k + 1 < track.bn && ni < MAX_ITEMS - 40; k++) {
      Vec3 m = c.toCam(Vec3{(track.bc[k].x + track.bc[k + 1].x) * 0.5f, -hRef, (track.bc[k].y + track.bc[k + 1].y) * 0.5f});
      if (m.z < -track.bWall || m.z > VFAR || fabsf(m.x) > fabsf(m.z) * tanHalf + track.bWall + 20) continue;
      if (!(track.bgap[k] & 1) && !(track.bgap[k + 1] & 1)) items[ni++] = {m.z, (int16_t)k, IT_BWALL_L};
      if (!(track.bgap[k] & 2) && !(track.bgap[k + 1] & 2)) items[ni++] = {m.z, (int16_t)k, IT_BWALL_R};
    }
  for (int L = 0; L < track.nlive && ni < MAX_ITEMS - 30; L++) {  // Mp7
    int i = track.live[L].seg;
    if (track.live[L].kind != LIVE_BLACKOUT && VIS[i] && CC[i].z > -60) items[ni++] = {CC[i].z, (int16_t)L, IT_LIVE};
  }
  for (int L = 0; L < track.nlights && ni < MAX_ITEMS - 30; L++) {
    int i = track.lightSeg[L];
    if (VIS[i] && CC[i].z > 2) items[ni++] = {CC[i].z, (int16_t)L, IT_SIGNAL};
  }
  // scenery objects (culled by distance and view cone)
  g_crowdHype = crowdHype > 0 ? fminf(1.0f, crowdHype) : 0.0f;
  int nprop = 0;
  for (int k = 0; k < track.nprops && ni < MAX_ITEMS - 12 && nprop < MAX_PROP_ITEMS; k++) {
    const PropInst& pr = track.props[k];
    Vec3 pc = c.toCam(Vec3{pr.x, track.h[pr.seg] - hRef, pr.z});
    float rad = propRadius(pr.kind);
    if (pc.z < -rad || pc.z > VFAR + rad) continue;
    if (fabsf(pc.x) > pc.z * tanHalf + rad + 10) continue;
    items[ni++] = {pc.z, (int16_t)k, IT_PROP};
    nprop++;
  }
  // clipping point cones and drift-zone gates
  for (int k = 0; k < track.nclips; k++) {
    Vec3 pc = c.toCam(Vec3{track.clips[k].x, track.h[track.clips[k].seg] - hRef, track.clips[k].z});
    if (pc.z > c.nearZ && pc.z < FAR && fabsf(pc.x) < pc.z * tanHalf + 10) items[ni++] = {pc.z, (int16_t)k, IT_CLIP};
  }
  for (int k = 0; k < track.nzones * 2; k++) {
    int i = k & 1 ? track.zones[k >> 1].to : track.zones[k >> 1].from;
    if (VIS[i] && CC[i].z > 45 && fabsf(track.h[i] - hRef) < 30) items[ni++] = {CC[i].z, (int16_t)k, IT_GATE};
  }
  if (ghostOn) {
    ghostY = groundAt(V2(ghostPose.x, ghostPose.z), ghostSeg) - hRef;
    Vec3 gc = c.toCam(Vec3{ghostPose.x, ghostY, ghostPose.z});
    if (gc.z > 4 && gc.z < FAR) items[ni++] = {gc.z, 0, IT_GHOST};
  }
  Vec3 carC = c.toCam(Vec3{car.pos.x, 0, car.pos.y});
  items[ni++] = {carC.z, 0, IT_CAR};
  for (int k = 0; k < (hideBots ? 0 : nbots); k++) {
    Vec3 bc = c.toCam(Vec3{bots[k].pos.x, groundAt(bots[k].pos, bots[k].seg) - hRef, bots[k].pos.y});
    if (bc.z > 3 && bc.z < VFAR && fabsf(bc.x) < bc.z * tanHalf + 12) items[ni++] = {bc.z, (int16_t)k, IT_BOT};
  }
  for (int k = 0; k < (hideTraffic ? 0 : ntraf); k++) {  // Mp4: civil cars
    const TrafficCar& t = traf[k];
    Vec3 tc = c.toCam(Vec3{t.pos.x, groundAt(t.pos, t.seg) - hRef, t.pos.y});
    if (tc.z > 3 && tc.z < VFAR && fabsf(tc.x) < tc.z * tanHalf + 22 && ni < MAX_ITEMS) items[ni++] = {tc.z, (int16_t)k, IT_TRAFFIC};
  }
  sortFarToNear(items, ni);

  const float lightsOn = th.light >= 1 || weatherSel == 2 ? 1.0f : 0.0f;  // pop-ups up at dusk, night, fog
  CarPose pose = poseOf(car, lightsOn);
  pose.lift = 0.12f * sinf(time * 31.0f) * clampf(car.speed / 200.0f, 0, 1);

  for (int k = 0; k < ni; k++) {
    const Item& it = items[k];
    int i = it.idx, j = (i + 1) % n;
    switch (it.kind) {
      case IT_WALL_L:
      case IT_WALL_R: {
        float sd = it.kind == IT_WALL_L ? 1.0f : -1.0f;
        if (track.gap[i] & (sd > 0 ? 1 : 2)) break;  // Mp6: open where the shortcut leaves
        if (brSeg >= 0 && ((i - brSeg + 3 + n) % n) < 6) break;  // Mp7: on the raised leaves
        float o = sd * track.wallAt(i), oj = sd * track.wallAt(j);
        if (th.wallStyle == WALL_NEON) {  // lines of light instead of a wall
          line3D(g, c, P(i, o, 0.2f), P(j, oj, 0.2f), fogCol(sd > 0 ? WALL_A : WALL_B, it.z));
          line3D(g, c, P(i, o, 3.0f), P(j, oj, 3.0f), fogCol(sd > 0 ? WALL_B : WALL_A, it.z));
          break;
        }
        if (th.wallStyle == WALL_RAIL) {  // touge guard-rail: white band on short posts
          if ((i & 1) == 0) line3D(g, c, P(i, o, 0), P(i, o, 2.6f), fogCol(Col{90, 90, 96}, it.z));
          q[0] = P(i, o, 1.6f); q[1] = P(j, oj, 1.6f); q[2] = P(j, oj, 3.0f); q[3] = P(i, o, 3.0f);
          fillPoly3D(g, c, q, 4, fogCol((i >> 1) & 1 ? WALL_A : WALL_B, it.z));
          break;
        }
        if (th.wallStyle == WALL_PENCIL) {  // Parte 15: pencils lying end to end
          int k = i % 14;  // a pencil is 14 points long: eraser, ferrule, body, wood, graphite tip
          Col pc = k == 0 ? Col{240, 140, 150} : k == 1 ? Col{190, 196, 204} : k == 12 ? Col{232, 196, 150}
                 : k == 13 ? Col{60, 60, 66} : ((i & 1) ? WALL_A : WALL_B);
          float top = k == 13 ? 1.6f : 2.6f;
          q[0] = P(i, o, 0.4f); q[1] = P(j, oj, 0.4f); q[2] = P(j, oj, top); q[3] = P(i, o, top);
          fillPoly3D(g, c, q, 4, fogCol(pc, it.z));
          break;
        }
        float wh = th.wallStyle == WALL_CONCRETE ? 4.0f : WALL_H;
        q[0] = P(i, o, 0); q[1] = P(j, oj, 0); q[2] = P(j, oj, wh); q[3] = P(i, o, wh);
        fillPoly3D(g, c, q, 4, fogCol(((i >> 1) & 1) ? WALL_A : WALL_B, it.z));
        break;
      }
      case IT_PROP: {
        Cam3D k = camAt(track.h[track.props[i].seg] - hRef);
        drawProp(g, k, FOG, track.props[i], th, it.z, time);
        break;
      }
      case IT_CLIP: {
        const ClipInst& cl = track.clips[i];
        Cam3D c = camAt(track.h[cl.seg] - hRef);
        Vec3 b = c.toCam(Vec3{cl.x, 0, cl.z});
        drawSprite(g, c, SPR_CONE, b, 5.5f, FOG);
        // tall flag pole so it is seen from far away
        Vec3 t = c.toCam(Vec3{cl.x, 14, cl.z});
        uint16_t fc = (clipDone >> i) & 1 ? RGB(80, 255, 120) : RGB(255, 140, 30);
        line3D(g, c, b, t, fogCol(Col{220, 220, 220}, it.z));
        Vec3 f2 = c.toCam(Vec3{cl.x, 11, cl.z});
        if (t.z > c.nearZ) {
          float sx, sy, sx2, sy2;
          c.project(t, sx, sy);
          c.project(f2, sx2, sy2);
          int hh = (int)(sy2 - sy) + 1, ww = hh + 2;
          g.fillRect((int)sx, (int)sy, ww, hh, fc);
        }
        break;
      }
      case IT_GATE: {
        // drift zone gate: two posts and a banner over the road
        const ZoneInst& z = track.zones[i >> 1];
        int s0 = i & 1 ? z.to : z.from;
        float o = track.wallAt(s0) - 4;
        uint16_t pc = fogCol(Col{40, 40, 46}, it.z);
        Vec3 l0 = P(s0, o, 0), l1 = P(s0, o, 22), r0 = P(s0, -o, 0), r1 = P(s0, -o, 22);
        line3D(g, c, l0, l1, pc);
        line3D(g, c, r0, r1, pc);
        Col bc = (i & 1) ? Col{240, 240, 240} : (zoneActive == (i >> 1) ? Col{80, 255, 120} : Col{255, 214, 0});
        q[0] = P(s0, o, 22); q[1] = P(s0, -o, 22); q[2] = P(s0, -o, 20); q[3] = P(s0, o, 20);
        fillPoly3D(g, c, q, 4, fogCol(bc, it.z));
        break;
      }
      case IT_GHOST: {
        car3d::build(CAR_MODELS[carIdx]);
        CarPaint gp;
        gp.body[0] = 120; gp.body[1] = 200; gp.body[2] = 255;   // ghost: pale blue
        gp.vinyl[0] = 230; gp.vinyl[1] = 245; gp.vinyl[2] = 255;
        CarPose gpose = ghostPose;
        gpose.scale = CAR_SCALE;
        car3d::draw(g, camAt(ghostY), gpose, gp, false, FOG);
        break;
      }
      case IT_LAMP_L:
      case IT_LAMP_R: {
        float sd = it.kind == IT_LAMP_L ? 1.0f : -1.0f;
        float o = sd * (track.wallAt(i) + 7);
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
          if (night) fillCircleAdd(g, (int)sx, (int)sy, r * 2 + 1, RGB(56, 44, 8));  // glow
          g.fillCircle((int)sx, (int)sy, r, fogCol(th.lamp, it.z));
        }
        break;
      }
      case IT_BWALL_L:
      case IT_BWALL_R: {
        float sd = it.kind == IT_BWALL_L ? 1.0f : -1.0f;
        V2 a = track.bc[i] + track.bnrm[i] * (sd * track.bWall), b = track.bc[i + 1] + track.bnrm[i + 1] * (sd * track.bWall);
        q[0] = c.toCam(Vec3{a.x, -hRef, a.y}); q[1] = c.toCam(Vec3{b.x, -hRef, b.y});
        q[2] = c.toCam(Vec3{b.x, 4.0f - hRef, b.y}); q[3] = c.toCam(Vec3{a.x, 4.0f - hRef, a.y});
        fillPoly3D(g, c, q, 4, fogCol(((i >> 1) & 1) ? WALL_A : WALL_B, it.z));
        break;
      }
      case IT_DECK: {  // G10: the viaduct's slab edges and its pillars
        uint16_t sc = fogCol(Col{150, 148, 140}, it.z), dc = fogCol(Col{96, 94, 90}, it.z);
        for (int sd = -1; sd <= 1; sd += 2) {
          float o = sd * (track.wallAt(i) + 0.5f), oj = sd * (track.wallAt(j) + 0.5f);
          q[0] = P(i, o, 0); q[1] = P(j, oj, 0); q[2] = P(j, oj, -4); q[3] = P(i, o, -4);
          fillPoly3D(g, c, q, 4, sc);
        }
        q[0] = P(i, track.wallAt(i), -4); q[1] = P(j, track.wallAt(j), -4);
        q[2] = P(j, -track.wallAt(j), -4); q[3] = P(i, -track.wallAt(i), -4);
        if (g_zbuf) fillPoly3D(g, c, q, 4, dc);  // underside (only with the depth: it would cover the road)
        // pillars; seen from the deck without the depth buffer they would show through it
        if (i % 5 == 0 && track.h[i] > 12 && (g_zbuf || hRef < 10)) {
          V2 tg = track.c[j] - track.c[i];
          float tl = sqrtf(tg.x * tg.x + tg.y * tg.y);
          if (tl > 0) {
            static const TCol PC{170, 166, 158};
            drawBox(g, camAt(-hRef), FOG, track.c[i].x, track.c[i].y, tg.x / tl, tg.y / tl, 5, 10, 0, track.h[i] - 4, PC, th.sunAngle);
          }
        }
        break;
      }
      case IT_LIVE:
        drawLive(g, c, i, it.z, hRef);
        break;
      case IT_SIGNAL: {  // Mp6: pole on the right, arm over the road, three lamps
        int s0 = track.lightSeg[i];
        float hw = track.halfWAt(s0);
        uint16_t pc = fogCol(Col{44, 46, 52}, it.z);
        Vec3 b0 = P(s0, -(hw + track.curbW + 2), 0), b1 = P(s0, -(hw + track.curbW + 2), 19);
        line3D(g, c, b0, b1, pc);
        Vec3 arm = P(s0, -hw * 0.25f, 19);
        line3D(g, c, b1, arm, pc);
        Vec3 hd = P(s0, -hw * 0.35f, 16.5f);
        if (hd.z > c.nearZ + 1) {
          float sx, sy;
          c.project(hd, sx, sy);
          float s = c.focal * 1.6f / hd.z;
          if (s < 1) s = 1;
          int w = (int)(s * 1.6f) + 1, hh = (int)(s * 4.2f) + 2;
          g.fillRect((int)sx - w / 2, (int)sy - hh / 2, w, hh, fogCol(Col{24, 24, 28}, it.z));
          int ph = lightPhase(i);
          static const uint16_t LC[3] = {RGB(40, 255, 90), RGB(255, 200, 20), RGB(255, 40, 30)};
          int slot = 2 - ph;  // red on top
          int ly = (int)(sy - hh / 2 + (slot + 0.5f) * hh / 3.0f);
          int r = (int)(s * 0.55f);
          if (r < 1) r = 1;
          g.fillCircle((int)sx, ly, r, LC[ph]);
          if (night && it.z < 160) fillCircleAdd(g, (int)sx, ly, r * 3 + 1, ph == 2 ? RGB(60, 8, 4) : ph == 1 ? RGB(60, 44, 4) : RGB(6, 50, 14));
        }
        break;
      }
      case IT_TRAFFIC: {
        const TrafficCar& t = traf[i];
        drawTraffic(g, camAt(groundAt(t.pos, t.seg) - hRef), FOG, i, it.z, night);
        break;
      }
      case IT_BOT: {
        const Car& b = bots[i];
        Cam3D bc = camAt(groundAt(b.pos, b.seg) - hRef);
        CarPose bp = poseOf(b, lightsOn);
        int lod = car3d::lodFor(it.z);
        if (lod < 1) lod = 1;  // bots: detailed meshes are kept for the player (RAM)
        if (it.z > 42) lod = 2;  // and the far ones are boxes: 6 cars in view stay cheap
        car3d::drawModel(g, bc, CAR_MODELS[b.model], lod, bp, botPaint[i], false, FOG);
        if ((night || rain) && it.z < 140) {
          float sx, sy, dz;
          for (int sd = -1; sd <= 1; sd += 2)
            if (car3d::projectLocal(bc, bp, -2.15f, 0.62f, sd * 0.62f, sx, sy, dz) && dz > 2)
              fillCircleAdd(g, (int)sx, (int)sy, (int)(60 / dz) + 1, b.braking ? RGB(140, 10, 6) : RGB(70, 6, 3));
        }
        break;
      }
      case IT_CAR: {
        if (bumper) break;  // the camera is on the car
        car3d::build(CAR_MODELS[carIdx]);
        // mirrored in the wet road (flat maps, best quality: the auto quality drops it)
        if (rain && quality >= 2 && !track.hilly) car3d::draw(g, c, pose, paint, true, FOG);
        car3d::draw(g, c, pose, paint, false, FOG);
        if (night || rain) {  // glow of the head and tail lights
          float sx, sy, dz;
          for (int sd = -1; sd <= 1; sd += 2) {
            if (car3d::projectLocal(c, pose, -2.15f, 0.62f, sd * 0.62f, sx, sy, dz) && dz > 2)
              fillCircleAdd(g, (int)sx, (int)sy, (int)(60 / dz) + 1, car.braking ? RGB(150, 12, 6) : RGB(90, 8, 4));
            if (car3d::projectLocal(c, pose, 2.2f, 0.55f, sd * 0.6f, sx, sy, dz) && dz > 2)
              fillCircleAdd(g, (int)sx, (int)sy, (int)(50 / dz) + 1, RGB(60, 56, 30));
          }
        }
        break;
      }
    }
  }

  dkProf.mark(PF_ITEMS);

  g_zbuf = nullptr;  // G10: the rest (smoke, HUD) draws on top
  // ---- tyre smoke / dust (on top): dithered, so it is see-through (G4).
  // Each puff is a soft ball: a thin wide edge, a denser core and a lit top
  // (the light comes from above), each layer on other dither pixels so the
  // overlaps thicken the cloud. It rises and spreads as it ages, and it is
  // thin when it leaves the tyre so it does not hide the car
  for (int k = 0; k < MAX_SMOKE; k++) {
    const Smoke& s = smoke[k];
    if (s.life <= 0) continue;
    float age = 1 - s.life;
    Vec3 p = c.toCam(Vec3{s.x, s.g - hRef + 2.0f + age * 10.0f, s.y});
    if (p.z < 10) continue;  // don't fill the screen with puffs right at the lens
    float sx, sy;
    c.project(p, sx, sy);
    int r = (int)(s.r * c.focal / p.z + 0.5f);
    if (r < 1) r = 1;
    if (r > 18) r = 18;
    Col col, lit;
    float alpha;
    if (s.dirt == 1) { col = {150, 128, 92}; lit = {190, 168, 128}; alpha = 0.6f; }
    else if (s.dirt == 2) { col = {176, 184, 196}; lit = col; alpha = 0.22f; }
    else if (s.dirt == 3) {  // the vinyl colour, a bit smoky, lit to a pastel on top
      col = {(uint8_t)(paint.vinyl[0] * 3 / 4 + 40), (uint8_t)(paint.vinyl[1] * 3 / 4 + 40), (uint8_t)(paint.vinyl[2] * 3 / 4 + 40)};
      lit = {(uint8_t)(paint.vinyl[0] / 2 + 120), (uint8_t)(paint.vinyl[1] / 2 + 120), (uint8_t)(paint.vinyl[2] / 2 + 120)};
      alpha = night ? 0.85f : 0.95f;
    }
    else if (night) { col = {120, 122, 138}; lit = {170, 172, 190}; alpha = 0.8f; }
    else { col = {196, 196, 204}; lit = {245, 245, 250}; alpha = 0.95f; }
    alpha *= fminf(1.0f, s.life * 1.5f) * fminf(1.0f, 0.35f + age * 5.0f) * fminf(1.0f, (p.z - 10) / 30.0f);
    int x = (int)sx, y = (int)sy;
    if (r < 3) {
      fillCircleDitherPh(g, x, y, r, fogCol(col, p.z), alpha, s.ph);
      continue;
    }
    fillCircleDitherPh(g, x, y, r, fogCol(col, p.z), alpha * 0.6f, s.ph);
    fillCircleDitherPh(g, x, y - r / 6, r * 5 / 8, fogCol(col, p.z), alpha * 0.75f, s.ph + 5);
    if (s.dirt != 2) fillCircleDitherPh(g, x - r / 5, y - r / 3, r * 3 / 8, fogCol(lit, p.z), alpha * 0.7f, s.ph + 10);
  }

  // ---- sparks from the wall
  for (int k = 0; k < MAX_SPARK; k++) {
    const Spark& s = sparks[k];
    if (s.life <= 0) continue;
    Vec3 a = c.toCam(Vec3{s.x, s.g - hRef + s.h, s.y});
    Vec3 b = c.toCam(Vec3{s.x - s.vx * 0.03f, s.g - hRef + s.h - s.vh * 0.03f, s.y - s.vy * 0.03f});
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
  // ---- rain: streaks across the screen, slanted by the speed
  if (rain) {
    float slant = clampf(car.speed / 400.0f, 0.05f, 0.5f);
    uint16_t rc = night ? RGB(120, 130, 160) : RGB(200, 210, 225);
    for (int k = 0; k < 36; k++) {
      uint32_t h = hash32(k * 2654435761u + 99);
      float sp = 160 + (h >> 24) % 80;
      int x = (int)((h % 997) * scrW / 997 + time * sp * slant * 2) % (scrW + 20) - 10;
      int y = (int)((h >> 10) % 1000 + time * sp) % (scrH + 20) - 10;
      int len = 5 + (h >> 20) % 5;
      lineDither(g, x, y, x - (int)(len * slant * 2), y + len, rc, 0.55f);
    }
  }
  // ---- snow (M6): slow flakes drifting sideways, pushed back by the speed
  if (weatherSel == 3) {
    float push = clampf(car.speed / 300.0f, 0.0f, 0.8f);
    uint16_t sc = night ? RGB(170, 175, 195) : RGB(245, 248, 255);
    for (int k = 0; k < 40; k++) {
      uint32_t h = hash32(k * 2654435761u + 7);
      float sp = 22 + (h >> 24) % 26;
      float sw = sinf(time * (1.0f + (h & 7) * 0.2f) + k) * 6;
      int x = (int)((h % 997) * scrW / 997 + sw + scrW * 4) % scrW;
      int y = (int)((h >> 10) % 1000 + time * sp * (1 + push * 3)) % (scrH + 4) - 2;
      int s = (h >> 20) & 1;
      g.fillRect(x, y, 1 + s, 1 + s, sc);
    }
  }
  dkProf.mark(PF_FX);
  if (bo > 0) live = saved;
}

// ---- Mp7: the live events of a map, drawn as one item at their point
void Game::drawLive(Canvas& g, const Cam3D& c, int k, float depth, float hRef) {
  const Track::LiveInst& L = track.live[k];
  const int i = L.seg, n = track.n, j = (i + 1) % n;
  V2 tg = track.c[j] - track.c[i];
  float tl = sqrtf(tg.x * tg.x + tg.y * tg.y);
  if (tl < 1e-3f) return;
  tg = tg * (1.0f / tl);
  const V2 o = track.c[i], nm = track.nrm[i];
  const float gy = track.h[i] - hRef;  // the road's level in camera units
  const float hw = track.halfWAt(i), wo = track.wallAt(i);
  Cam3D cg = c;
  cg.pos.y -= gy;  // world y = 0 on the road there
  auto W = [&](V2 p, float y) { return c.toCam(Vec3{p.x, gy + y, p.y}); };
  const bool stopping = liveStopping(k);
  const bool blinkOn = fmodf(time * 2.5f, 1.0f) < 0.5f;
  Vec3 q[4];
  if (L.kind == LIVE_TRAIN || L.kind == LIVE_BRIDGE) {
    // gates: a pole on each side, the arm across its half of the road
    float t = liveT(k);
    float down = 0;  // 0 up .. 1 across the road
    if (t >= 0) {
      float tEnd = L.kind == LIVE_TRAIN ? 10.0f : 19.0f;
      down = t < 1.5f ? t / 1.5f : (t < tEnd - 1 ? 1.0f : (t < tEnd ? tEnd - t : 0.0f));
    }
    for (int sd = -1; sd <= 1; sd += 2) {
      int gs = (i + (L.kind == LIVE_TRAIN ? -sd * 2 : -sd * 5) + n) % n;  // before the rails for each direction
      V2 base = track.c[gs] + track.nrm[gs] * (sd * (hw + track.curbW + 2));
      line3D(g, c, W(base, 0), W(base, 8), fogCol(Col{220, 220, 220}, depth));
      if (stopping && depth < 220) {
        Vec3 lp = W(base, 8.5f);
        if (lp.z > c.nearZ) {
          float sx, sy;
          c.project(lp, sx, sy);
          int r = (int)(c.focal * 0.9f / lp.z) + 1;
          g.fillCircle((int)sx, (int)sy, r, ((sd > 0) == blinkOn) ? RGB(255, 30, 20) : RGB(60, 10, 8));
        }
      }
      float ang = down * 1.5708f;
      V2 dirIn = track.nrm[gs] * (-sd);
      float len = hw + 1;
      V2 tip = base + dirIn * (len * sinf(ang));
      float ty = 7 + len * cosf(ang);
      Vec3 a0 = W(base, 7), a1 = W(tip, ty);
      line3D(g, c, a0, a1, fogCol(Col{240, 40, 40}, depth));
      line3D(g, c, W(base, 6.5f), W(tip, ty - 0.5f), fogCol(Col{250, 250, 250}, depth));
    }
  }
  if (L.kind == LIVE_TRAIN) {
    float x = trainPos(k);
    if (x < -1e3f) return;
    static const TCol LOCO{236, 190, 40}, CARR{70, 96, 130};
    for (int m = 0; m < 4; m++) {
      float cx = x + (1.5f - m) * 26;  // the loco leads (+ across)
      V2 p = o + nm * cx;
      drawBox(g, cg, FOG, p.x, p.y, nm.x, nm.y, 24, 10, 0.6f, m == 0 ? 15 : 13, m == 0 ? LOCO : CARR, live.sunAngle);
    }
    return;
  }
  if (L.kind == LIVE_BRIDGE) {
    float a = bridgeAngle(k);
    int s0 = (i - 3 + n) % n, s1 = (i + 3) % n;
    for (int leaf = 0; leaf < 2; leaf++) {
      int hs = leaf ? s1 : s0;
      V2 hinge = track.c[hs], toMid = o - hinge;
      float len = sqrtf(toMid.x * toMid.x + toMid.y * toMid.y);
      if (len < 1e-3f) continue;
      V2 dir = toMid * (1.0f / len);
      V2 nh = track.nrm[hs];
      float w = track.wallAt(hs);
      V2 far = hinge + dir * (len * cosf(a));
      float fy = len * sinf(a);
      q[0] = W(hinge + nh * w, 0); q[1] = W(hinge - nh * w, 0); q[2] = W(far - nh * w, fy); q[3] = W(far + nh * w, fy);
      fillPoly3D(g, c, q, 4, fogCol(leaf ? live.asphA : live.asphB, depth));
      if (a > 0.05f) {  // the leaf's edge, seen from below
        q[0] = W(far + nh * w, fy); q[1] = W(far - nh * w, fy); q[2] = W(far - nh * w, fy - 2); q[3] = W(far + nh * w, fy - 2);
        fillPoly3D(g, c, q, 4, fogCol(Col{180, 60, 40}, depth));
      }
      static const TCol TOWER{150, 60, 44};
      for (int sd = -1; sd <= 1; sd += 2) {
        V2 tp = hinge + nh * (sd * (w + 5));
        drawBox(g, cg, FOG, tp.x, tp.y, dir.x, dir.y, 6, 6, 0, 22, TOWER, live.sunAngle);
      }
    }
    return;
  }
  if (L.kind == LIVE_CRANE) {
    int side;
    float y;
    craneDown(k, side, y);
    static const TCol LEG{230, 180, 30}, BOX{40, 110, 170}, BOX2{200, 80, 40};
    for (int sd = -1; sd <= 1; sd += 2) {
      V2 p = o + nm * (sd * (wo + 7));
      drawBox(g, cg, FOG, p.x, p.y, tg.x, tg.y, 4, 4, 0, 48, LEG, live.sunAngle);
    }
    drawBox(g, cg, FOG, o.x, o.y, nm.x, nm.y, 2 * (wo + 9), 4, 46, 3, LEG, live.sunAngle, true);
    V2 cp = o + nm * (side * hw * 0.5f);
    int cyc = (int)((lightClock - L.start) / (L.period > 0 ? L.period : 1));
    drawBox(g, cg, FOG, cp.x, cp.y, tg.x, tg.y, 26, hw * 0.9f, y, 10, (cyc & 2) ? BOX2 : BOX, live.sunAngle);
    line3D(g, c, W(cp, y + 10), W(cp, 46), fogCol(Col{30, 30, 30}, depth));
  }
}
