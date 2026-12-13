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
    if (a < b) hspan(buf + y * W + a, b - a, pc);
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
  if ((x0 < -400 && x1 < -400) || (x0 > 640 && x1 > 640)) return;
  gfx.drawLine((int)x0, (int)y0, (int)x1, (int)y1, col);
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
bool built = false;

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
  if (k == 7) return M_DARK;
  if (k == 0 || k == 6) return (s >= 1 && s <= 6) ? M_VINYL : M_BODY;
  if (k == 2 || k == 4) return (s >= 3 && s <= 5) ? M_GLASS : M_BODY;
  if (k == 3) return (s == 3 || s == 5) ? M_GLASS : M_BODY;
  return M_BODY;
}

void addWheel(float cx, float cz, uint8_t id) {
  const int N = 10;
  const float R = 0.34f, RIM = 0.23f, HW = 0.12f;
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

void build() {
  if (built) return;
  built = true;
  nv = nt = 0;
  curWheel = 0;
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
    Vec3 ref = {(SEC[s].x + SEC[s + 1].x) * 0.5f, 0.55f, 0};
    for (int k = 0; k < 8; k++) {
      int k2 = (k + 1) & 7;
      addQuad(s * 8 + k, s * 8 + k2, (s + 1) * 8 + k2, (s + 1) * 8 + k, stripMat(s, k), ref);
    }
  }
  int nose = addV(SEC[0].x + 0.02f, 0.36f, 0);
  int tail = addV(SEC[NSEC - 1].x - 0.02f, 0.50f, 0);
  int last = (NSEC - 1) * 8;
  for (int k = 0; k < 8; k++) {
    addTri(nose, k, (k + 1) & 7, M_DARK, Vec3{1.9f, 0.4f, 0});
    addTri(tail, last + k, last + ((k + 1) & 7), M_BODY, Vec3{-1.8f, 0.5f, 0});
  }
  for (int sd = -1; sd <= 1; sd += 2) {
    float x = SEC[0].x + 0.03f;
    int a = addV(x, 0.36f, sd * 0.62f), b = addV(x, 0.36f, sd * 0.36f);
    int c = addV(x, 0.43f, sd * 0.38f), d = addV(x, 0.43f, sd * 0.60f);
    addQuad(a, b, c, d, M_HEAD, Vec3{1.8f, 0.4f, sd * 0.5f});
    x = SEC[NSEC - 1].x - 0.03f;
    a = addV(x, 0.55f, sd * 0.74f); b = addV(x, 0.55f, sd * 0.30f);
    c = addV(x, 0.65f, sd * 0.30f); d = addV(x, 0.65f, sd * 0.72f);
    addQuad(a, b, c, d, M_TAIL, Vec3{-1.8f, 0.6f, sd * 0.5f});
  }
  {
    float x0 = -1.98f, x1 = -1.66f, y0 = 0.97f, y1 = 1.02f, z = 0.88f;
    int b0 = addV(x0, y0, -z), b1 = addV(x1, y0, -z), b2 = addV(x1, y0, z), b3 = addV(x0, y0, z);
    int t0 = addV(x0, y1, -z), t1 = addV(x1, y1 + 0.03f, -z), t2 = addV(x1, y1 + 0.03f, z), t3 = addV(x0, y1, z);
    Vec3 c = {(x0 + x1) / 2, (y0 + y1) / 2, 0};
    addQuad(t0, t1, t2, t3, M_CARBON, c);
    addQuad(b0, b1, b2, b3, M_CARBON, c);
    addQuad(b1, b2, t2, t1, M_CARBON, c);
    addQuad(b0, b3, t3, t0, M_CARBON, c);
    addQuad(b0, b1, t1, t0, M_VINYL, c);
    addQuad(b3, b2, t2, t3, M_VINYL, c);
    for (int sd = -1; sd <= 1; sd += 2) {
      int s0 = addV(-1.86f, 0.72f, sd * 0.45f), s1 = addV(-1.76f, 0.72f, sd * 0.45f);
      int s2 = addV(-1.76f, 0.97f, sd * 0.45f), s3 = addV(-1.86f, 0.97f, sd * 0.45f);
      addQuad(s0, s1, s2, s3, M_CARBON, Vec3{-1.8f, 0.85f, sd * 0.30f});
      addQuad(s0, s1, s2, s3, M_CARBON, Vec3{-1.8f, 0.85f, sd * 0.60f});
    }
  }
  addWheel(1.30f, -0.84f, 1);
  addWheel(1.30f, 0.84f, 2);
  addWheel(-1.30f, -0.84f, 0);
  addWheel(-1.30f, 0.84f, 0);
}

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
