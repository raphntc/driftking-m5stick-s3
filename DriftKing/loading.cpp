// DriftKing - 3D loading screen (see loading.h).
#include "loading.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

namespace {

// ============================================================ math
struct P3 { float x, y, z; };
inline P3 sub(P3 a, P3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline P3 cross(P3 a, P3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float dot3(P3 a, P3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline P3 norm(P3 a) {
  float l = sqrtf(dot3(a, a));
  return l > 1e-6f ? P3{a.x / l, a.y / l, a.z / l} : P3{0, 1, 0};
}
inline float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
inline uint8_t c8(float v) { return (uint8_t)(v < 0 ? 0 : (v > 255 ? 255 : v)); }
inline uint32_t hash(uint32_t x) {
  x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
  return x;
}

// ============================================================ mesh
enum Mat : uint8_t { M_BODY, M_VINYL, M_GLASS, M_TIRE, M_RIM, M_DARK, M_HEAD, M_TAIL, M_CARBON, M_WALL, M_COUNT };
struct MatDef { float r, g, b; float spec; bool emissive; };
const MatDef MATS[M_COUNT] = {
  {255, 104, 10, 0.55f, false},   // body: street orange
  {10, 210, 255, 0.45f, false},   // vinyl: neon cyan
  {22, 30, 62, 1.00f, false},     // glass
  {22, 22, 26, 0.10f, false},     // tyre
  {205, 210, 222, 0.90f, false},  // rim
  {14, 14, 18, 0.25f, false},     // grille / underbody
  {225, 245, 255, 0, true},       // headlight
  {255, 24, 48, 0, true},         // taillight
  {32, 32, 40, 0.60f, false},     // carbon wing
  {30, 30, 36, 0.20f, false},     // tyre sidewall / rim spokes (drawn over the body)
};

struct Tri { uint16_t a, b, c; uint8_t mat; P3 n; };
const int MAXV = 300, MAXT = 480;
P3 V[MAXV];
int nv = 0;
Tri T[MAXT];
int nt = 0;

int addV(float x, float y, float z) {
  if (nv >= MAXV) return MAXV - 1;
  V[nv] = {x, y, z};
  return nv++;
}

// Adds a triangle whose normal points away from `ref` (a point inside).
void addTri(int a, int b, int c, uint8_t m, P3 ref) {
  if (nt >= MAXT) return;
  P3 n = cross(sub(V[b], V[a]), sub(V[c], V[a]));
  if (dot3(n, n) < 1e-10f) return;  // degenerate
  n = norm(n);
  P3 ctr = {(V[a].x + V[b].x + V[c].x) / 3, (V[a].y + V[b].y + V[c].y) / 3, (V[a].z + V[b].z + V[c].z) / 3};
  if (dot3(n, sub(ctr, ref)) < 0) { int t = b; b = c; c = t; n = {-n.x, -n.y, -n.z}; }
  T[nt++] = {(uint16_t)a, (uint16_t)b, (uint16_t)c, m, n};
}
void addQuad(int a, int b, int c, int d, uint8_t m, P3 ref) {
  addTri(a, b, c, m, ref);
  addTri(a, c, d, m, ref);
}

// Body = loft of cross sections along the car (x = forward, y = up).
struct Sec { float x, w, ys, yr, wr, yb; };
const Sec SEC[] = {
  {2.15f, 0.70f, 0.42f, 0.45f, 0.46f, 0.28f},   // nose
  {1.90f, 0.86f, 0.55f, 0.58f, 0.62f, 0.25f},
  {1.20f, 0.90f, 0.62f, 0.65f, 0.66f, 0.24f},   // front axle
  {0.55f, 0.90f, 0.66f, 0.69f, 0.66f, 0.24f},   // windshield base
  {0.00f, 0.88f, 0.68f, 1.08f, 0.56f, 0.24f},   // roof front
  {-0.85f, 0.88f, 0.70f, 1.06f, 0.58f, 0.24f},  // roof rear
  {-1.45f, 0.90f, 0.72f, 0.77f, 0.66f, 0.25f},  // rear deck
  {-2.00f, 0.84f, 0.70f, 0.73f, 0.62f, 0.30f},  // tail
};
const int NSEC = sizeof(SEC) / sizeof(SEC[0]);

uint8_t stripMat(int s, int k) {
  if (k == 7) return M_DARK;                                   // underbody
  if (k == 0 || k == 6) return (s >= 1 && s <= 6) ? M_VINYL : M_BODY;  // side skirt vinyl
  if (k == 2 || k == 4) return (s >= 3 && s <= 5) ? M_GLASS : M_BODY;  // side windows
  if (k == 3) return (s == 3 || s == 5) ? M_GLASS : M_BODY;    // windshield / rear glass
  return M_BODY;
}

void addWheel(float cx, float cz, float steer) {
  const int N = 10;
  const float R = 0.34f, RIM = 0.23f, HW = 0.12f;
  float side = cz > 0 ? 1.0f : -1.0f;
  float cs = cosf(steer), sn = sinf(steer);
  auto place = [&](float lx, float ly, float lz) {
    return addV(cx + lx * cs - lz * sn, ly, cz + lx * sn + lz * cs);
  };
  int inner = nv;
  for (int i = 0; i < N; i++) { float a = i * 6.2831853f / N; place(R * cosf(a), R + R * sinf(a), -side * HW); }
  int outer = nv;
  for (int i = 0; i < N; i++) { float a = i * 6.2831853f / N; place(R * cosf(a), R + R * sinf(a), side * HW); }
  int rim = nv;
  for (int i = 0; i < N; i++) { float a = i * 6.2831853f / N + 0.31f; place(RIM * cosf(a), R + RIM * sinf(a), side * (HW + 0.01f)); }
  int hub = place(0, R, side * (HW + 0.03f));
  P3 ctr = {cx, R, cz};
  P3 inside = {cx - side * sn * 0.2f, R, cz - side * cs * 0.2f};
  for (int i = 0; i < N; i++) {
    int j = (i + 1) % N;
    addQuad(inner + i, inner + j, outer + j, outer + i, M_TIRE, ctr);         // tread
    addQuad(outer + i, outer + j, rim + j, rim + i, M_WALL, inside);          // sidewall
    addTri(hub, rim + i, rim + j, (i & 1) ? M_WALL : M_RIM, inside);          // 5-spoke rim
  }
}

void buildCar() {
  nv = nt = 0;
  // --- body loft
  for (int s = 0; s < NSEC; s++) {
    const Sec& q = SEC[s];
    float mid = (q.yb + q.ys) * 0.5f;
    addV(q.x, q.yb, -0.94f * q.w);
    addV(q.x, mid, -q.w);
    addV(q.x, q.ys, -0.93f * q.w);
    addV(q.x, q.yr, -q.wr);
    addV(q.x, q.yr, q.wr);
    addV(q.x, q.ys, 0.93f * q.w);
    addV(q.x, mid, q.w);
    addV(q.x, q.yb, 0.94f * q.w);
  }
  for (int s = 0; s + 1 < NSEC; s++) {
    P3 ref = {(SEC[s].x + SEC[s + 1].x) * 0.5f, 0.55f, 0};
    for (int k = 0; k < 8; k++) {
      int k2 = (k + 1) & 7;
      addQuad(s * 8 + k, s * 8 + k2, (s + 1) * 8 + k2, (s + 1) * 8 + k, stripMat(s, k), ref);
    }
  }
  // --- nose and tail caps
  int nose = addV(SEC[0].x + 0.02f, 0.36f, 0);
  int tail = addV(SEC[NSEC - 1].x - 0.02f, 0.50f, 0);
  int last = (NSEC - 1) * 8;
  for (int k = 0; k < 8; k++) {
    addTri(nose, k, (k + 1) & 7, M_DARK, P3{1.9f, 0.4f, 0});
    addTri(tail, last + k, last + ((k + 1) & 7), M_BODY, P3{-1.8f, 0.5f, 0});
  }
  // --- lights
  for (int sd = -1; sd <= 1; sd += 2) {
    float x = SEC[0].x + 0.03f;
    int a = addV(x, 0.36f, sd * 0.62f), b = addV(x, 0.36f, sd * 0.36f);
    int c = addV(x, 0.43f, sd * 0.38f), d = addV(x, 0.43f, sd * 0.60f);
    addQuad(a, b, c, d, M_HEAD, P3{1.8f, 0.4f, sd * 0.5f});
    x = SEC[NSEC - 1].x - 0.03f;
    a = addV(x, 0.55f, sd * 0.74f); b = addV(x, 0.55f, sd * 0.30f);
    c = addV(x, 0.65f, sd * 0.30f); d = addV(x, 0.65f, sd * 0.72f);
    addQuad(a, b, c, d, M_TAIL, P3{-1.8f, 0.6f, sd * 0.5f});
  }
  // --- rear wing (box) + struts
  {
    float x0 = -1.98f, x1 = -1.66f, y0 = 0.97f, y1 = 1.02f, z = 0.88f;
    int b0 = addV(x0, y0, -z), b1 = addV(x1, y0, -z), b2 = addV(x1, y0, z), b3 = addV(x0, y0, z);
    int t0 = addV(x0, y1, -z), t1 = addV(x1, y1 + 0.03f, -z), t2 = addV(x1, y1 + 0.03f, z), t3 = addV(x0, y1, z);
    P3 c = {(x0 + x1) / 2, (y0 + y1) / 2, 0};
    addQuad(t0, t1, t2, t3, M_CARBON, c);
    addQuad(b0, b1, b2, b3, M_CARBON, c);
    addQuad(b1, b2, t2, t1, M_CARBON, c);
    addQuad(b0, b3, t3, t0, M_CARBON, c);
    addQuad(b0, b1, t1, t0, M_VINYL, c);  // end plates
    addQuad(b3, b2, t2, t3, M_VINYL, c);
    for (int sd = -1; sd <= 1; sd += 2) {
      int s0 = addV(-1.86f, 0.72f, sd * 0.45f), s1 = addV(-1.76f, 0.72f, sd * 0.45f);
      int s2 = addV(-1.76f, 0.97f, sd * 0.45f), s3 = addV(-1.86f, 0.97f, sd * 0.45f);
      addQuad(s0, s1, s2, s3, M_CARBON, P3{-1.8f, 0.85f, sd * 0.30f});
      addQuad(s0, s1, s2, s3, M_CARBON, P3{-1.8f, 0.85f, sd * 0.60f});
    }
  }
  // --- wheels (front ones counter-steered, like holding a drift)
  const float steer = 0.40f;
  addWheel(1.30f, -0.84f, steer);
  addWheel(1.30f, 0.84f, steer);
  addWheel(-1.30f, -0.84f, 0);
  addWheel(-1.30f, 0.84f, 0);
}

// per-frame buffers
struct SV { float x, y, z; };      // camera-space / screen
SV PV[MAXV];                       // projected vertices (x, y screen, z depth)
P3 WN[MAXT];                       // world-space normals
struct Draw { float z; uint16_t t; };
Draw order[MAXT];

void sortDraw(Draw* d, int n) {   // insertion sort: far -> near (almost sorted frame to frame)
  for (int i = 1; i < n; i++) {
    Draw k = d[i];
    int j = i - 1;
    while (j >= 0 && d[j].z < k.z) { d[j + 1] = d[j]; j--; }
    d[j + 1] = k;
  }
}

// palette
const uint16_t C_BLACK = RGB(0, 0, 0);
const uint16_t C_WHITE = RGB(255, 255, 255);
const uint16_t C_ORANGE = RGB(255, 110, 10);
const uint16_t C_CYAN = RGB(0, 220, 255);
const uint16_t C_MAGENTA = RGB(255, 40, 170);
const uint16_t C_GREY = RGB(150, 150, 170);

void fillEllipse(Canvas& g, int cx, int cy, int rx, int ry, uint16_t col) {
  if (rx <= 0 || ry <= 0) return;
  for (int y = -ry; y <= ry; y++) {
    float f = 1.0f - (float)(y * y) / (float)(ry * ry);
    int dx = (int)(rx * sqrtf(f > 0 ? f : 0));
    g.drawFastHLine(cx - dx, cy + y, 2 * dx + 1, col);
  }
}

void slantRect(Canvas& g, int x, int y, int w, int h, int slant, uint16_t col) {
  // parallelogram leaning right (top edge shifted by +slant)
  g.fillTriangle(x + slant, y, x + w + slant, y, x + w, y + h - 1, col);
  g.fillTriangle(x + slant, y, x + w, y + h - 1, x, y + h - 1, col);
}

}  // namespace

// ============================================================ public
void LoadingScreen::begin() {
  buildCar();
  for (int i = 0; i < MAX_PUFF; i++) puff[i].life = 0;
  lastT = 0;
}

// ------------------------------------------------------------ background
void LoadingScreen::drawBackground(Canvas& g, float t, int horizon) {
  // sky gradient: deep night blue -> purple -> sodium-orange haze
  for (int y = 0; y < horizon; y++) {
    float f = (float)y / horizon;
    float r, gg, b;
    if (f < 0.6f) { float k = f / 0.6f; r = 6 + 50 * k; gg = 6 + 10 * k; b = 26 + 70 * k; }
    else { float k = (f - 0.6f) / 0.4f; r = 56 + 180 * k; gg = 16 + 70 * k; b = 96 - 40 * k; }
    g.drawFastHLine(0, y, w, RGB(c8(r), c8(gg), c8(b)));
  }
  // wet asphalt
  for (int y = horizon; y < h; y++) {
    float f = (float)(y - horizon) / (h - horizon);
    g.drawFastHLine(0, y, w, RGB(c8(34 - 22 * f), c8(14 - 6 * f), c8(44 - 26 * f)));
  }

  // skyline: two parallax layers scrolling slowly
  for (int layer = 0; layer < 2; layer++) {
    const int bw = layer ? 23 : 15;
    float scroll = t * (layer ? 14.0f : 6.0f);
    int first = (int)floorf(scroll / bw);
    int off = (int)(scroll - first * (float)bw);
    uint16_t body = layer ? RGB(14, 9, 30) : RGB(36, 18, 66);
    for (int i = 0; i * bw - off < w + bw; i++) {
      uint32_t id = (uint32_t)(first + i) * 2654435761u + layer * 977;
      uint32_t hsh = hash(id);
      int bh = layer ? 16 + (hsh % 30) : 22 + (hsh % 26);
      int x = i * bw - off;
      int top = horizon - bh;
      g.fillRect(x, top, bw - 2, bh, body);
      // lit windows
      for (int wy = top + 3; wy < horizon - 2; wy += 4)
        for (int wx = x + 2; wx < x + bw - 4; wx += 4) {
          uint32_t hw = hash(id ^ (uint32_t)(wx * 31 + wy * 131));
          if (hw % (layer ? 3 : 4)) continue;
          uint16_t wc = layer ? ((hw >> 8) % 3 ? RGB(255, 196, 90) : RGB(110, 220, 255)) : RGB(150, 90, 140);
          g.fillRect(wx, wy, layer ? 2 : 1, layer ? 2 : 1, wc);
        }
      // neon signs on some near buildings + their reflection on the wet street
      if (layer && (hsh >> 12) % 4 == 0) {
        uint16_t nc = (hsh >> 16) & 1 ? C_MAGENTA : C_CYAN;
        int sy = top + 4 + (hsh >> 20) % 6;
        g.fillRect(x + 3, sy, bw - 8, 3, nc);
        uint16_t rc = (hsh >> 16) & 1 ? RGB(120, 20, 90) : RGB(0, 100, 130);
        for (int ry = horizon + 2; ry < horizon + 34; ry += 3)
          g.drawFastHLine(x + 4 + (ry & 2), ry, bw - 10, rc);
      }
    }
  }
  // street lamps glow line on the horizon
  g.drawFastHLine(0, horizon, w, RGB(255, 140, 60));

  // speed lines streaking across the background
  for (int i = 0; i < 14; i++) {
    uint32_t hs = hash(i * 7919 + 13);
    float speed = 180 + (hs % 220);
    int len = 14 + (hs >> 8) % 40;
    int y = 8 + (hs >> 16) % (h - 16);
    float x = w + 60 - fmodf(t * speed + (hs % 400), (float)(w + 120));
    uint16_t c = (hs >> 24) & 1 ? RGB(90, 200, 255) : RGB(200, 200, 230);
    if (y > horizon) c = (hs >> 24) & 1 ? RGB(40, 80, 120) : RGB(70, 60, 90);
    g.drawFastHLine((int)x, y, len, c);
  }
}

// ------------------------------------------------------------ car
void LoadingScreen::drawCar(Canvas& g, float t, bool reflection) {
  float cyw = cosf(yaw), syw = sinf(yaw);
  float cr = cosf(roll), sr = sinf(roll);
  float bob = 0.012f * sinf(t * 23.0f);
  P3 cam = {0, camH, -camD};

  // vertices: model -> world (roll, yaw) -> camera -> screen
  for (int i = 0; i < nv; i++) {
    P3 p = V[i];
    float y = p.y * cr - p.z * sr, z = p.y * sr + p.z * cr;
    p.y = y + bob; p.z = z;
    float x = p.x * cyw + p.z * syw;
    z = -p.x * syw + p.z * cyw;
    p.x = x; p.z = z;
    if (reflection) p.y = -p.y;
    P3 d = sub(p, cam);
    float Y = d.y * pitchC + d.z * pitchS;
    float Z = -d.y * pitchS + d.z * pitchC;
    if (Z < 0.5f) Z = 0.5f;
    PV[i].x = cx + focal * d.x / Z;
    PV[i].y = cy - focal * Y / Z;
    PV[i].z = Z;
  }

  // lights (world space)
  const P3 L = norm(P3{-0.45f, 0.85f, -0.55f});   // key light, above the camera
  const P3 L2 = norm(P3{0.70f, 0.15f, 0.75f});    // magenta neon rim from behind
  const P3 H = norm(P3{L.x, L.y + 0.2f, L.z - 1.0f});

  int cnt = 0;
  for (int i = 0; i < nt; i++) {
    const Tri& tr = T[i];
    P3 n = tr.n;
    float y = n.y * cr - n.z * sr, z = n.y * sr + n.z * cr;
    n.y = y; n.z = z;
    float x = n.x * cyw + n.z * syw;
    z = -n.x * syw + n.z * cyw;
    n.x = x; n.z = z;
    if (reflection) n.y = -n.y;
    WN[i] = n;
    // back-face culling in screen space (winding after projection)
    const SV &a = PV[tr.a], &b = PV[tr.b], &c = PV[tr.c];
    float area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    if (reflection ? area > 0 : area < 0) continue;
    // wheel faces sit almost flush with the body sides: bias them forward
    float bias = (tr.mat == M_RIM || tr.mat == M_WALL) ? 1.2f : 0;
    order[cnt].z = (a.z + b.z + c.z) - bias;
    order[cnt].t = (uint16_t)i;
    cnt++;
  }
  sortDraw(order, cnt);

  for (int k = 0; k < cnt; k++) {
    const Tri& tr = T[order[k].t];
    const MatDef& m = MATS[tr.mat];
    P3 n = WN[order[k].t];
    float r, gg, b;
    if (m.emissive) {
      r = m.r; gg = m.g; b = m.b;
    } else {
      float dif = dot3(n, L); if (dif < 0) dif = 0;
      float rim = dot3(n, L2); if (rim < 0) rim = 0;
      float under = n.y < 0 ? -n.y : 0;
      float sp = dot3(n, H); sp = sp > 0 ? sp : 0;
      sp = sp * sp; sp = sp * sp; sp = sp * sp;  // ^8
      sp *= m.spec * 230;
      float amb = 0.20f + 0.80f * dif;
      r = m.r * amb + 255 * rim * 0.55f + sp;
      gg = m.g * amb + 40 * rim * 0.55f + 60 * under + sp;
      b = m.b * amb + 170 * rim * 0.55f + 140 * under + sp;
    }
    if (reflection) { r = r * 0.30f + 8; gg = gg * 0.30f + 4; b = b * 0.34f + 16; }
    const SV &A = PV[tr.a], &B = PV[tr.b], &C = PV[tr.c];
    g.fillTriangle((int)A.x, (int)A.y, (int)B.x, (int)B.y, (int)C.x, (int)C.y, RGB(c8(r), c8(gg), c8(b)));
  }

  if (!reflection) {
    // rear tyre contact points (for smoke) and the car's "backwards" screen direction
    auto proj = [&](float mx, float mz, float* out) {
      float x = mx * cyw + mz * syw, z = -mx * syw + mz * cyw;
      P3 d = sub(P3{x, 0.05f, z}, cam);
      float Y = d.y * pitchC + d.z * pitchS;
      float Z = -d.y * pitchS + d.z * pitchC;
      out[0] = cx + focal * d.x / Z;
      out[1] = cy - focal * Y / Z;
    };
    proj(-1.30f, -0.84f, rearL);
    proj(-1.30f, 0.84f, rearR);
    float back[2], front[2];
    proj(-2.2f, 0, back);
    proj(2.2f, 0, front);
    float dx = back[0] - front[0], dy = back[1] - front[1];
    float l = sqrtf(dx * dx + dy * dy);
    backDir[0] = l > 0 ? dx / l : -1;
    backDir[1] = l > 0 ? dy / l : 0;
    float c0[2];
    proj(0, 0, c0);
    glowX = c0[0]; glowY = c0[1];
    glowRx = fabsf(front[0] - back[0]) * 0.55f + 12;
    glowRy = fabsf(front[1] - back[1]) * 0.45f + 6;
  }
}

void LoadingScreen::drawGlow(Canvas& g) {
  // neon underglow pool on the wet street
  const uint8_t ring[5][3] = {{38, 10, 70}, {60, 16, 120}, {80, 30, 170}, {40, 90, 210}, {0, 170, 255}};
  for (int i = 0; i < 5; i++) {
    float k = 1.0f - i * 0.17f;
    fillEllipse(g, (int)glowX, (int)glowY, (int)(glowRx * k), (int)(glowRy * k), RGB(ring[i][0], ring[i][1], ring[i][2]));
  }
}

void LoadingScreen::updateSmoke(float t) {
  float dt = t - lastT;
  if (dt < 0 || dt > 0.2f) dt = 0.03f;
  lastT = t;
  puffAcc += dt * 28;
  while (puffAcc > 1) {
    puffAcc -= 1;
    Puff& p = puff[puffHead];
    puffHead = (puffHead + 1) % MAX_PUFF;
    const float* src = (puffHead & 1) ? rearL : rearR;
    uint32_t hs = hash(puffHead * 131 + (uint32_t)(t * 1000));
    p.x = src[0]; p.y = src[1] - 2;
    float sp = 40 + (hs % 40);
    p.vx = backDir[0] * sp + ((int)(hs >> 8) % 30 - 15);
    p.vy = backDir[1] * sp - 12 - (hs >> 16) % 14;
    p.r = 2;
    p.life = 1;
  }
  for (int i = 0; i < MAX_PUFF; i++) {
    Puff& p = puff[i];
    if (p.life <= 0) continue;
    p.life -= dt * 0.9f;
    p.x += p.vx * dt; p.y += p.vy * dt;
    p.vx *= 0.97f; p.vy *= 0.97f;
    p.r += dt * 16;
  }
}

void LoadingScreen::drawSmoke(Canvas& g) {
  for (int k = 0; k < MAX_PUFF; k++) {
    // oldest first so newer puffs are on top
    const Puff& p = puff[(puffHead + k) % MAX_PUFF];
    if (p.life <= 0) continue;
    float l = p.life;
    g.fillCircle((int)p.x, (int)p.y, (int)p.r,
                 RGB(c8(70 + 120 * l), c8(60 + 110 * l), c8(95 + 120 * l)));
  }
}

// ------------------------------------------------------------ UI
void LoadingScreen::drawUi(Canvas& g, float t, float progress, const char* status) {
  char buf[32];
  // title plate
  slantRect(g, -10, 3, 122, 46, -10, C_BLACK);
  slantRect(g, -10, 34, 116, 2, -1, C_ORANGE);
  dkFont(g, DK_FONT_BIG);
  g.setTextDatum(textdatum_t::top_left);
  g.setTextColor(RGB(120, 30, 0));
  g.drawString("DRIFT", 7, 7);
  g.setTextColor(C_ORANGE);
  g.drawString("DRIFT", 5, 5);
  dkFont(g, DK_FONT_MED);
  bool flick = (hash((uint32_t)(t * 12)) % 9) == 0;  // neon flicker
  g.setTextColor(flick ? RGB(0, 70, 90) : C_CYAN);
  g.drawString("KING", 78, 13);
  dkFont(g, DK_FONT_SMALL);
  g.setTextColor(C_GREY);
  g.drawString("M5 STREET DRIFT", 6, 39);

  // loading plate: status + percentage, then the segmented bar
  int py = h - 21;
  slantRect(g, -10, py, 184, 21, 8, C_BLACK);
  dkFont(g, DK_FONT_SMALL);
  g.setTextDatum(textdatum_t::top_left);
  g.setTextColor(C_CYAN);
  if (status) g.drawString(status, 8, py + 3);
  snprintf(buf, sizeof buf, "%d%%", (int)(clamp01(progress) * 100 + 0.5f));
  g.setTextDatum(textdatum_t::top_right);
  g.setTextColor(C_ORANGE);
  g.drawString(buf, 168, py + 3);

  const int SEG = 16, sw = 9, gap = 1;
  float filled = clamp01(progress) * SEG;
  for (int i = 0; i < SEG; i++) {
    int x = 6 + i * (sw + gap);
    float f = (float)i / (SEG - 1);
    uint16_t on = RGB(c8(255 * (0.1f + 0.9f * f)), c8(220 - 120 * f), c8(255 - 200 * f));
    uint16_t col = RGB(40, 36, 56);
    if (i < (int)filled) col = on;
    else if (i == (int)filled && ((int)(t * 8) & 1)) col = RGB(90, 70, 50);
    slantRect(g, x, py + 13, sw, 6, 3, col);
  }

  // "CARREGANDO..." over the street, bottom-right
  int dots = ((int)(t * 3)) % 4;
  snprintf(buf, sizeof buf, "CARREGANDO%.*s", dots, "...");
  g.setTextDatum(textdatum_t::bottom_left);
  g.setTextColor(C_BLACK);
  g.drawString(buf, 179, h - 2);
  g.setTextColor(C_WHITE);
  g.drawString(buf, 178, h - 3);
}

// ------------------------------------------------------------ frame
void LoadingScreen::render(Canvas& g, float t, float progress, const char* status) {
  w = g.width();
  h = g.height();
  // dramatic 3/4 front view, slowly swinging like a held drift
  yaw = 2.15f + 0.30f * sinf(t * 0.55f);
  roll = -0.06f + 0.015f * sinf(t * 1.7f);
  cx = w * 0.58f;
  cy = h * 0.55f;
  focal = w * 0.72f;
  float pitch = atan2f(camH - 0.45f, camD);
  pitchS = sinf(pitch);
  pitchC = cosf(pitch);
  groundY = (int)(cy - focal * pitchS / pitchC);

  drawBackground(g, t, groundY);
  drawCar(g, t, true);   // reflection on the wet street
  // ripple the reflection like water
  for (int y = groundY + 1; y < h; y += 3) g.drawFastHLine((int)(glowX - glowRx * 1.5f), y, (int)(glowRx * 3), RGB(16, 8, 26));
  drawGlow(g);
  updateSmoke(t);
  drawSmoke(g);
  drawCar(g, t, false);
  if (progress >= 0) drawUi(g, t, progress, status);  // progress < 0: car only (previews)
}
