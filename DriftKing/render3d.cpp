// DriftKing - software 3D toolkit (see render3d.h).
#include "render3d.h"
#include <string.h>

namespace {

inline Vec3 sub(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3 cross(Vec3 a, Vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float dot3(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 norm(Vec3 a) {
  float l = sqrtf(dot3(a, a));
  return l > 1e-6f ? Vec3{a.x / l, a.y / l, a.z / l} : Vec3{0, 1, 0};
}
inline uint8_t c8(float v) { return (uint8_t)(v < 0 ? 0 : (v > 255 ? 255 : v)); }

}  // namespace

Prof dkProf;

// ------------------------------------------------------------ rasterizer
// Fills a convex polygon straight into the sprite buffer. Pixel centres are
// sampled at (x + 0.5, y + 0.5) so polygons that share an edge never leave
// gaps or overlap. Spans are written two pixels at a time.
typedef uint32_t __attribute__((__may_alias__)) u32a;

static inline void hspan(uint16_t* p, int n, uint16_t c) {
  if (n <= 0) return;
  if ((uintptr_t)p & 2) { *p++ = c; n--; }
  u32a* q = (u32a*)p;
  uint32_t cc = (uint32_t)c | ((uint32_t)c << 16);
  int pairs = n >> 1;
  for (int i = 0; i < pairs; i++) q[i] = cc;
  if (n & 1) p[n - 1] = c;
}

namespace {
const uint8_t BAYER4[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
}

void fillCircleDither(Canvas& g, int cx, int cy, int r, uint16_t col, float alpha) {
  if (r < 1 || alpha <= 0) return;
  int lvl = (int)(alpha * 16.0f + 0.5f);
  if (lvl <= 0) return;
  const int W = g.width(), H = g.height();
  if (cx + r < 0 || cx - r >= W || cy + r < 0 || cy - r >= H) return;
  uint16_t* buf = dkBuf(g);
  const uint16_t pc = dkPix(col);
  int y0 = cy - r < 0 ? 0 : cy - r, y1 = cy + r >= H ? H - 1 : cy + r;
  for (int y = y0; y <= y1; y++) {
    int dy = y - cy;
    int hw = (int)sqrtf((float)(r * r - dy * dy) + 0.5f);
    int a = cx - hw < 0 ? 0 : cx - hw, b = cx + hw >= W ? W - 1 : cx + hw;
    const uint8_t* row = BAYER4[y & 3];
    uint16_t* line = buf + y * W;
    for (int x = a; x <= b; x++)
      if (row[x & 3] < lvl) line[x] = pc;
  }
}

void hlineDither(Canvas& g, int y, int x0, int x1, float r, float gg, float b) {
  const int W = g.width();
  if (y < 0 || y >= g.height()) return;
  if (x0 < 0) x0 = 0;
  if (x1 > W) x1 = W;
  // 5/6/5-bit levels with the fraction turned into a dither threshold
  float fr = r * (31.0f / 255.0f), fg = gg * (63.0f / 255.0f), fb = b * (31.0f / 255.0f);
  int ir = (int)fr, ig = (int)fg, ib = (int)fb;
  int tr = (int)((fr - ir) * 16), tg = (int)((fg - ig) * 16), tb = (int)((fb - ib) * 16);
  int ir1 = ir < 31 ? ir + 1 : 31, ig1 = ig < 63 ? ig + 1 : 63, ib1 = ib < 31 ? ib + 1 : 31;
  const uint8_t* row = BAYER4[y & 3];
  uint16_t pal[4];
  for (int k = 0; k < 4; k++) {
    int t = row[k];
    uint16_t c = (uint16_t)(((t < tr ? ir1 : ir) << 11) | ((t < tg ? ig1 : ig) << 5) | (t < tb ? ib1 : ib));
    pal[k] = dkPix(c);
  }
  uint16_t* line = dkBuf(g) + y * W;
  for (int x = x0; x < x1; x++) line[x] = pal[x & 3];
}

void scanlines(Canvas& g) {
  const int W = g.width(), H = g.height();
  uint16_t* buf = dkBuf(g);
  for (int y = 1; y < H; y += 2) {
    uint16_t* line = buf + y * W;
    for (int x = 0; x < W; x++) {
      uint16_t c = dkPix(line[x]);
      c = (uint16_t)(((c >> 1) & 0x7BEF) + ((c >> 2) & 0x39E7));  // ~75%
      line[x] = dkPix(c);
    }
  }
}

void lineDither(Canvas& g, int x0, int y0, int x1, int y1, uint16_t col, float alpha) {
  int lvl = (int)(alpha * 16.0f + 0.5f);
  if (lvl <= 0) return;
  const int W = g.width(), H = g.height();
  uint16_t* buf = dkBuf(g);
  const uint16_t pc = dkPix(col);
  int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx + dy;
  for (int i = 0; i < 400; i++) {
    if (x0 >= 0 && x0 < W && y0 >= 0 && y0 < H && BAYER4[y0 & 3][x0 & 3] < lvl) buf[y0 * W + x0] = pc;
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}

// G6: how fillConvex writes a span (solid, dithered see-through, or light added)
namespace {
int fillMode = 0;      // 0 solid, 1 dither, 2 add
int fillLvl = 16;      // dither level 0..16
int addR = 0, addG = 0, addB = 0;
inline uint16_t addPix(uint16_t p) {
  uint16_t c = dkPix(p);
  int r = (c >> 11) + addR, g = ((c >> 5) & 63) + addG, b = (c & 31) + addB;
  return dkPix((uint16_t)((r > 31 ? 31 : r) << 11 | (g > 63 ? 63 : g) << 5 | (b > 31 ? 31 : b)));
}
void setAdd(uint16_t col) {
  addR = (col >> 11) * 2; addG = ((col >> 5) & 63) * 2; addB = (col & 31) * 2;
}
}  // namespace

static void span(uint16_t* line, int a, int b, int y, uint16_t pc) {
  if (fillMode == 0) { hspan(line + a, b - a, pc); return; }
  if (fillMode == 1) {
    const uint8_t* row = BAYER4[y & 3];
    for (int x = a; x < b; x++) if (row[x & 3] < fillLvl) line[x] = pc;
    return;
  }
  // light is added on a checkerboard (half the pixels, twice the light): the
  // dithered look of the game at half the cost
  for (int x = a + ((a + y) & 1); x < b; x += 2) line[x] = addPix(line[x]);
}

bool fillPoly3DDither(Canvas& g, const Cam3D& cam, const Vec3* pts, int n, uint16_t col, float alpha) {
  fillLvl = (int)(alpha * 16.0f + 0.5f);
  if (fillLvl <= 0) return false;
  fillMode = fillLvl >= 16 ? 0 : 1;
  bool r = fillPoly3D(g, cam, pts, n, col);
  fillMode = 0;
  return r;
}

bool fillPoly3DAdd(Canvas& g, const Cam3D& cam, const Vec3* pts, int n, uint16_t light) {
  setAdd(light);
  fillMode = 2;
  bool r = fillPoly3D(g, cam, pts, n, 0);
  fillMode = 0;
  return r;
}

void fillCircleAdd(Canvas& g, int cx, int cy, int r, uint16_t light) {
  if (r < 1) return;
  const int W = g.width(), H = g.height();
  if (cx + r < 0 || cx - r >= W || cy + r < 0 || cy - r >= H) return;
  setAdd(light);
  uint16_t* buf = dkBuf(g);
  int y0 = cy - r < 0 ? 0 : cy - r, y1 = cy + r >= H ? H - 1 : cy + r;
  for (int y = y0; y <= y1; y++) {
    int dy = y - cy;
    int hw = (int)sqrtf((float)(r * r - dy * dy) + 0.5f);
    int a = cx - hw < 0 ? 0 : cx - hw, b = cx + hw >= W ? W - 1 : cx + hw;
    uint16_t* line = buf + y * W;
    for (int x = a + ((a + y) & 1); x <= b; x += 2) line[x] = addPix(line[x]);
  }
}

void fillConvex(Canvas& g, const float* sx, const float* sy, int n, uint16_t col) {
  if (n < 3) return;
  const int W = g.width(), H = g.height();
  float miny = sy[0], maxy = sy[0];
  for (int i = 1; i < n; i++) {
    if (sy[i] < miny) miny = sy[i];
    if (sy[i] > maxy) maxy = sy[i];
  }
  int y0 = (int)ceilf(miny - 0.5f), y1 = (int)ceilf(maxy - 0.5f);  // [y0, y1)
  if (y0 < 0) y0 = 0;
  if (y1 > H) y1 = H;
  if (y0 >= y1) return;
  // per-edge setup: x(y) = ex + (y - ey) * slope, valid for ya <= y < yb
  float ex[8], ey[8], sl[8], ya[8], yb[8];
  int m = 0;
  for (int i = 0; i < n && m < 8; i++) {
    int j = (i + 1 == n) ? 0 : i + 1;
    float ax = sx[i], ay = sy[i], bx = sx[j], by = sy[j];
    if (ay == by) continue;
    if (ay > by) { float t = ax; ax = bx; bx = t; t = ay; ay = by; by = t; }
    ex[m] = ax; ey[m] = ay; sl[m] = (bx - ax) / (by - ay); ya[m] = ay; yb[m] = by;
    m++;
  }
  uint16_t* buf = dkBuf(g);
  const uint16_t pc = dkPix(col);
  for (int y = y0; y < y1; y++) {
    float yc = y + 0.5f, xl = 1e9f, xr = -1e9f;
    for (int e = 0; e < m; e++) {
      if (yc < ya[e] || yc >= yb[e]) continue;
      float x = ex[e] + (yc - ey[e]) * sl[e];
      if (x < xl) xl = x;
      if (x > xr) xr = x;
    }
    if (xr < xl) continue;
    int a = (int)ceilf(xl - 0.5f), b = (int)ceilf(xr - 0.5f);  // [a, b)
    if (a < 0) a = 0;
    if (b > W) b = W;
    if (a < b) span(buf + y * W, a, b, y, pc);
  }
}

uint16_t shadeFog(float r, float g, float b, float depth, const Fog& fog) {
  if (depth > fog.start) {
    float k = (depth - fog.start) / (fog.end - fog.start);
    if (k > 1) k = 1;
    r += (fog.r - r) * k;
    g += (fog.g - g) * k;
    b += (fog.b - b) * k;
  }
  return RGB(c8(r), c8(g), c8(b));
}

bool fillPoly3D(Canvas& gfx, const Cam3D& cam, const Vec3* in, int n, uint16_t col) {
  // Sutherland-Hodgman against z = nearZ
  Vec3 tmp[8];
  int m = 0;
  bool anyFront = false;
  for (int i = 0; i < n; i++) {
    const Vec3& a = in[i];
    const Vec3& b = in[(i + 1) % n];
    bool ina = a.z >= cam.nearZ, inb = b.z >= cam.nearZ;
    if (ina) { tmp[m++] = a; anyFront = true; }
    if (ina != inb && m < 8) {
      float t = (cam.nearZ - a.z) / (b.z - a.z);
      tmp[m++] = {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, cam.nearZ};
    }
  }
  if (!anyFront || m < 3) return false;
  float sx[8], sy[8];
  float minx = 1e9f, maxx = -1e9f, miny = 1e9f, maxy = -1e9f;
  for (int i = 0; i < m; i++) {
    cam.project(tmp[i], sx[i], sy[i]);
    if (sx[i] < minx) minx = sx[i];
    if (sx[i] > maxx) maxx = sx[i];
    if (sy[i] < miny) miny = sy[i];
    if (sy[i] > maxy) maxy = sy[i];
  }
  if (maxx < 0 || minx >= gfx.width() || maxy < 0 || miny >= gfx.height()) return false;
  fillConvex(gfx, sx, sy, m, col);
  return true;
}

void line3D(Canvas& gfx, const Cam3D& cam, Vec3 a, Vec3 b, uint16_t col) {
  if (a.z < cam.nearZ && b.z < cam.nearZ) return;
  if (a.z < cam.nearZ) { float t = (cam.nearZ - a.z) / (b.z - a.z); a = {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, cam.nearZ}; }
  if (b.z < cam.nearZ) { float t = (cam.nearZ - b.z) / (a.z - b.z); b = {b.x + (a.x - b.x) * t, b.y + (a.y - b.y) * t, cam.nearZ}; }
  float x0, y0, x1, y1;
  cam.project(a, x0, y0);
  cam.project(b, x1, y1);
  // Liang-Barsky clip to the screen: lines crossing the near plane project far
  // outside it, and walking those pixels is what made long floor lines costly
  float W = gfx.width() - 1, H = gfx.height() - 1;
  float dx = x1 - x0, dy = y1 - y0, t0 = 0, t1 = 1;
  const float pp[4] = {-dx, dx, -dy, dy}, qq[4] = {x0, W - x0, y0, H - y0};
  for (int k = 0; k < 4; k++) {
    if (pp[k] == 0) {
      if (qq[k] < 0) return;
      continue;
    }
    float r = qq[k] / pp[k];
    if (pp[k] < 0) {
      if (r > t1) return;
      if (r > t0) t0 = r;
    } else {
      if (r < t0) return;
      if (r < t1) t1 = r;
    }
  }
  gfx.drawLine((int)(x0 + dx * t0), (int)(y0 + dy * t0), (int)(x0 + dx * t1), (int)(y0 + dy * t1), col);
}

// ============================================================ car mesh
namespace car3d {
namespace {

enum Mat : uint8_t { M_BODY, M_VINYL, M_GLASS, M_TIRE, M_RIM, M_DARK, M_HEAD, M_TAIL, M_CARBON, M_WALL, M_COUNT };
struct MatDef { float r, g, b; float spec; bool emissive; };
const MatDef MATS[M_COUNT] = {
  {255, 104, 10, 0.55f, false},   // body (overridden by CarPaint)
  {10, 210, 255, 0.45f, false},   // vinyl (overridden by CarPaint)
  {22, 30, 62, 1.00f, false},     // glass
  {22, 22, 26, 0.10f, false},     // tyre tread
  {205, 210, 222, 0.90f, false},  // rim
  {14, 14, 18, 0.25f, false},     // grille / underbody
  {225, 245, 255, 0, true},       // headlight
  {255, 24, 48, 0, true},         // taillight
  {32, 32, 40, 0.60f, false},     // carbon wing
  {30, 30, 36, 0.20f, false},     // tyre sidewall / spokes
};

struct Tri { uint16_t a, b, c; uint8_t mat, wheel; Vec3 n; };
const int MAXV = 300, MAXT = 480;
Vec3 V[MAXV];
uint8_t VW[MAXV];  // 0 = body, 1/2 = front wheel index + 1
int nv = 0;
Tri T[MAXT];
int nt = 0;
uint8_t curWheel = 0;
Vec3 wheelCtr[3];

int addV(float x, float y, float z) {
  if (nv >= MAXV) return MAXV - 1;
  V[nv] = {x, y, z};
  VW[nv] = curWheel;
  return nv++;
}
void addTri(int a, int b, int c, uint8_t m, Vec3 ref) {
  if (nt >= MAXT) return;
  Vec3 n = cross(sub(V[b], V[a]), sub(V[c], V[a]));
  if (dot3(n, n) < 1e-10f) return;
  n = norm(n);
  Vec3 ctr = {(V[a].x + V[b].x + V[c].x) / 3, (V[a].y + V[b].y + V[c].y) / 3, (V[a].z + V[b].z + V[c].z) / 3};
  if (dot3(n, sub(ctr, ref)) < 0) { int t = b; b = c; c = t; n = {-n.x, -n.y, -n.z}; }
  T[nt++] = {(uint16_t)a, (uint16_t)b, (uint16_t)c, m, curWheel, n};
}
void addQuad(int a, int b, int c, int d, uint8_t m, Vec3 ref) {
  addTri(a, b, c, m, ref);
  addTri(a, c, d, m, ref);
}

const CarModel* M = nullptr;  // model the mesh was built from

uint8_t stripMat(int s, int k) {
  if (k == 7) return M_DARK;
  if (k == 0 || k == 6) return (s >= M->vinylA && s <= M->vinylB) ? M_VINYL : M_BODY;
  if (k == 2 || k == 4) return (s >= M->glassA && s <= M->glassB) ? M_GLASS : M_BODY;
  if (k == 3) return (s == M->glassA || s == M->glassB) ? M_GLASS : M_BODY;
  return M_BODY;
}

void addWheel(float cx, float cz, uint8_t id) {
  const int N = 10;
  const float R = M->wheelR, RIM = M->rimR, HW = M->wheelHW;
  float side = cz > 0 ? 1.0f : -1.0f;
  curWheel = id;
  if (id) wheelCtr[id] = {cx, R, cz};
  int inner = nv;
  for (int i = 0; i < N; i++) { float a = i * 6.2831853f / N; addV(cx + R * cosf(a), R + R * sinf(a), cz - side * HW); }
  int outer = nv;
  for (int i = 0; i < N; i++) { float a = i * 6.2831853f / N; addV(cx + R * cosf(a), R + R * sinf(a), cz + side * HW); }
  int rim = nv;
  for (int i = 0; i < N; i++) { float a = i * 6.2831853f / N + 0.31f; addV(cx + RIM * cosf(a), R + RIM * sinf(a), cz + side * (HW + 0.01f)); }
  int hub = addV(cx, R, cz + side * (HW + 0.03f));
  Vec3 ctr = {cx, R, cz};
  Vec3 inside = {cx, R, cz - side * 0.2f};
  for (int i = 0; i < N; i++) {
    int j = (i + 1) % N;
    addQuad(inner + i, inner + j, outer + j, outer + i, M_TIRE, ctr);
    addQuad(outer + i, outer + j, rim + j, rim + i, M_WALL, inside);
    addTri(hub, rim + i, rim + j, (i & 1) ? M_WALL : M_RIM, inside);
  }
  curWheel = 0;
}

// per-frame buffers
Vec3 WV[MAXV];  // world
Vec3 CV[MAXV];  // camera
float SX[MAXV], SY[MAXV];
struct Draw { float z; uint16_t t; };
Draw order[MAXT];
Vec3 WN[MAXT];

void sortDraw(Draw* d, int n) {
  for (int i = 1; i < n; i++) {
    Draw k = d[i];
    int j = i - 1;
    while (j >= 0 && d[j].z < k.z) { d[j + 1] = d[j]; j--; }
    d[j + 1] = k;
  }
}

}  // namespace

void build() { build(CAR_MODELS[0]); }

void build(const CarModel& model) {
  if (M == &model) return;
  M = &model;
  const CarSection* SEC = model.sec;
  const int NSEC = model.nsec;
  nv = nt = 0;
  curWheel = 0;
  for (int s = 0; s < NSEC; s++) {
    const CarSection& q = SEC[s];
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
    Vec3 ref = {(SEC[s].x + SEC[s + 1].x) * 0.5f, 0.55f, 0};
    for (int k = 0; k < 8; k++) {
      int k2 = (k + 1) & 7;
      addQuad(s * 8 + k, s * 8 + k2, (s + 1) * 8 + k2, (s + 1) * 8 + k, stripMat(s, k), ref);
    }
  }
  int nose = addV(SEC[0].x + 0.02f, model.noseY, 0);
  int tail = addV(SEC[NSEC - 1].x - 0.02f, model.tailY, 0);
  int last = (NSEC - 1) * 8;
  for (int k = 0; k < 8; k++) {
    addTri(nose, k, (k + 1) & 7, M_DARK, Vec3{SEC[0].x - 0.25f, 0.4f, 0});
    addTri(tail, last + k, last + ((k + 1) & 7), M_BODY, Vec3{SEC[NSEC - 1].x + 0.2f, 0.5f, 0});
  }
  const float* H = model.head;
  const float* L = model.tail;
  for (int sd = -1; sd <= 1; sd += 2) {
    float x = SEC[0].x + 0.03f;
    int a = addV(x, H[0], sd * H[2]), b = addV(x, H[0], sd * H[3]);
    int c = addV(x, H[1], sd * H[4]), d = addV(x, H[1], sd * H[5]);
    addQuad(a, b, c, d, M_HEAD, Vec3{x - 0.35f, (H[0] + H[1]) * 0.5f, sd * 0.5f});
    x = SEC[NSEC - 1].x - 0.03f;
    a = addV(x, L[0], sd * L[2]); b = addV(x, L[0], sd * L[3]);
    c = addV(x, L[1], sd * L[4]); d = addV(x, L[1], sd * L[5]);
    addQuad(a, b, c, d, M_TAIL, Vec3{x + 0.2f, (L[0] + L[1]) * 0.5f + 0.0f, sd * 0.5f});
  }
  if (model.wing) {
    const float* W = model.wingBox;
    float x0 = W[0], x1 = W[1], y0 = W[2], y1 = W[3], z = W[4];
    int b0 = addV(x0, y0, -z), b1 = addV(x1, y0, -z), b2 = addV(x1, y0, z), b3 = addV(x0, y0, z);
    int t0 = addV(x0, y1, -z), t1 = addV(x1, y1 + 0.03f, -z), t2 = addV(x1, y1 + 0.03f, z), t3 = addV(x0, y1, z);
    Vec3 c = {(x0 + x1) / 2, (y0 + y1) / 2, 0};
    addQuad(t0, t1, t2, t3, M_CARBON, c);
    addQuad(b0, b1, b2, b3, M_CARBON, c);
    addQuad(b1, b2, t2, t1, M_CARBON, c);
    addQuad(b0, b3, t3, t0, M_CARBON, c);
    addQuad(b0, b1, t1, t0, M_VINYL, c);
    addQuad(b3, b2, t2, t3, M_VINYL, c);
    const float* S = model.wingStand;
    for (int sd = -1; sd <= 1; sd += 2) {
      int s0 = addV(S[0], S[2], sd * S[3]), s1 = addV(S[1], S[2], sd * S[3]);
      int s2 = addV(S[1], y0, sd * S[3]), s3 = addV(S[0], y0, sd * S[3]);
      float cx = (S[0] + S[1]) * 0.5f, cy = (S[2] + y0) * 0.5f;
      addQuad(s0, s1, s2, s3, M_CARBON, Vec3{cx, cy, sd * (S[3] - 0.15f)});
      addQuad(s0, s1, s2, s3, M_CARBON, Vec3{cx, cy, sd * (S[3] + 0.15f)});
    }
  }
  addWheel(model.axleF, -model.wheelZ, 1);
  addWheel(model.axleF, model.wheelZ, 2);
  addWheel(model.axleR, -model.wheelZ, 0);
  addWheel(model.axleR, model.wheelZ, 0);
}

int triangles() { return nt; }
int vertices() { return nv; }

static inline Vec3 localToWorld(const CarPose& p, float mx, float my, float mz, float cr, float sr, float ch, float sh) {
  float y = my * cr - mz * sr, z = my * sr + mz * cr;
  float s = p.scale;
  return {p.x + (mx * ch - z * sh) * s, y * s + p.lift, p.z + (mx * sh + z * ch) * s};
}

bool projectLocal(const Cam3D& cam, const CarPose& pose, float mx, float my, float mz, float& sx, float& sy, float& depth) {
  Vec3 w = localToWorld(pose, mx, my, mz, cosf(pose.roll), sinf(pose.roll), cosf(pose.heading), sinf(pose.heading));
  Vec3 c = cam.toCam(w);
  depth = c.z;
  if (c.z < cam.nearZ) return false;
  cam.project(c, sx, sy);
  return true;
}

void draw(Canvas& g, const Cam3D& cam, const CarPose& pose, const CarPaint& paint, bool reflection, const Fog& fog) {
  build();
  const float cr = cosf(pose.roll), sr = sinf(pose.roll);
  const float ch = cosf(pose.heading), sh = sinf(pose.heading);
  const float cs = cosf(pose.steer), ss = sinf(pose.steer);
  const float s = pose.scale;

  for (int i = 0; i < nv; i++) {
    float mx = V[i].x, my = V[i].y, mz = V[i].z;
    if (VW[i]) {  // steer front wheels about their centre
      const Vec3& c = wheelCtr[VW[i]];
      float dx = mx - c.x, dz = mz - c.z;
      mx = c.x + dx * cs - dz * ss;
      mz = c.z + dx * ss + dz * cs;
    }
    Vec3 w = localToWorld(pose, mx, my, mz, cr, sr, ch, sh);
    if (reflection) w.y = -w.y;
    WV[i] = w;
    CV[i] = cam.toCam(w);
    if (CV[i].z < cam.nearZ) return;  // car straddles the camera: skip it
    cam.project(CV[i], SX[i], SY[i]);
  }
  (void)s;

  // camera-relative lights so the car always reads well
  const Vec3 L = norm(Vec3{-cam.r.x * 0.45f + cam.u.x * 0.85f - cam.f.x * 0.55f,
                           -cam.r.y * 0.45f + cam.u.y * 0.85f - cam.f.y * 0.55f,
                           -cam.r.z * 0.45f + cam.u.z * 0.85f - cam.f.z * 0.55f});
  const Vec3 L2 = norm(Vec3{cam.r.x * 0.7f + cam.f.x * 0.75f, 0.15f + cam.r.y * 0.7f + cam.f.y * 0.75f,
                            cam.r.z * 0.7f + cam.f.z * 0.75f});
  const Vec3 H = norm(Vec3{L.x - cam.f.x, L.y - cam.f.y, L.z - cam.f.z});

  int cnt = 0;
  for (int i = 0; i < nt; i++) {
    const Tri& tr = T[i];
    float nx = tr.n.x, ny = tr.n.y, nz = tr.n.z;
    if (tr.wheel) { float x = nx * cs - nz * ss; nz = nx * ss + nz * cs; nx = x; }
    float y = ny * cr - nz * sr; nz = ny * sr + nz * cr; ny = y;
    Vec3 n = {nx * ch - nz * sh, ny, nx * sh + nz * ch};
    if (reflection) n.y = -n.y;
    if (dot3(n, sub(WV[tr.a], cam.pos)) >= 0) continue;  // back face
    WN[i] = n;
    float bias = (tr.mat == M_RIM || tr.mat == M_WALL) ? 0.35f * s : 0;
    order[cnt].z = CV[tr.a].z + CV[tr.b].z + CV[tr.c].z - bias;
    order[cnt].t = (uint16_t)i;
    cnt++;
  }
  sortDraw(order, cnt);

  for (int k = 0; k < cnt; k++) {
    const Tri& tr = T[order[k].t];
    MatDef m = MATS[tr.mat];
    if (tr.mat == M_BODY) { m.r = paint.body[0]; m.g = paint.body[1]; m.b = paint.body[2]; }
    else if (tr.mat == M_VINYL) { m.r = paint.vinyl[0]; m.g = paint.vinyl[1]; m.b = paint.vinyl[2]; }
    const Vec3& n = WN[order[k].t];
    float r, gg, b;
    if (m.emissive) {
      r = m.r; gg = m.g; b = m.b;
    } else {
      float dif = dot3(n, L); if (dif < 0) dif = 0;
      float rim = dot3(n, L2); if (rim < 0) rim = 0;
      float under = n.y < 0 ? -n.y : 0;
      float sp = dot3(n, H); sp = sp > 0 ? sp : 0;
      sp = sp * sp; sp = sp * sp; sp = sp * sp;
      sp *= m.spec * 230;
      float amb = 0.22f + 0.78f * dif;
      r = m.r * amb + 255 * rim * 0.50f + sp;
      gg = m.g * amb + 40 * rim * 0.50f + 60 * under + sp;
      b = m.b * amb + 170 * rim * 0.50f + 140 * under + sp;
    }
    if (reflection) { r = r * 0.30f + 8; gg = gg * 0.30f + 4; b = b * 0.34f + 16; }
    float depth = order[k].z * (1.0f / 3);
    const float tx[3] = {SX[tr.a], SX[tr.b], SX[tr.c]}, ty[3] = {SY[tr.a], SY[tr.b], SY[tr.c]};
    fillConvex(g, tx, ty, 3, shadeFog(r, gg, b, depth, fog));
  }
}

}  // namespace car3d
