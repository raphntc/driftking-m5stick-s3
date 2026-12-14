// DriftKing - software 3D toolkit (see render3d.h).
#include "render3d.h"
#include <string.h>
#include <stdlib.h>
#ifndef DK_HOST_SIM
#include <esp_heap_caps.h>
#endif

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

void fillCircleDither(Canvas& g, int cx, int cy, int r, uint16_t col, float alpha) { fillCircleDitherPh(g, cx, cy, r, col, alpha, 0); }

void fillCircleDitherPh(Canvas& g, int cx, int cy, int r, uint16_t col, float alpha, int ph) {
  if (r < 1 || alpha <= 0) return;
  const int px = ph & 3, py = ph >> 2 & 3;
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
    const uint8_t* row = BAYER4[(y + py) & 3];
    uint16_t* line = buf + y * W;
    for (int x = a; x <= b; x++)
      if (row[(x + px) & 3] < lvl) line[x] = pc;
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

// G10: the depth buffer and the depth plane of the polygon being filled
uint16_t* g_zbuf = nullptr;
float g_zConst = 0;
static uint16_t* zMem = nullptr;
static int zW = 0, zH = 0;
static bool zPlane = false;
static float zA = 0, zB = 0, zC = 0;  // 1/z = zA*x + zB*y + zC on the screen
bool zbufAlloc(int w, int h) {
  if (zMem) return true;
#ifdef DK_HOST_SIM
  zMem = (uint16_t*)malloc((size_t)w * h * 2);
#else
  zMem = (uint16_t*)heap_caps_malloc((size_t)w * h * 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!zMem) zMem = (uint16_t*)heap_caps_malloc((size_t)w * h * 2, MALLOC_CAP_8BIT);
#endif
  zW = w; zH = h;
  return zMem != nullptr;
}
void zbufFree() {
  free(zMem);
  zMem = nullptr;
  g_zbuf = nullptr;
}
void zbufClear(int w, int h) {
  if (!zMem || w != zW || h != zH) { g_zbuf = nullptr; return; }
  memset(zMem, 0, (size_t)w * h * 2);
  g_zbuf = zMem;
}
static inline uint16_t zq(float iz) {  // 1/z (nearZ = 1 -> 1) to 16 bits, a bit nearer: decals on the road pass
  float v = iz * 1.012f * 65000.0f + 3.0f;
  return v > 65535.0f ? 65535 : (v < 0 ? 0 : (uint16_t)v);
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
    if (a >= b) continue;
    if (g_zbuf && fillMode == 0) {  // G10: test and write the depth
      uint16_t* zl = g_zbuf + y * W;
      uint16_t* line = buf + y * W;
      if (zPlane) {
        // fixed point 16.16 of 1/z * 65000, stepped along the span; the test
        // is 1.6% nearer (decals on the road pass)
        float iz0 = zA * (a + 0.5f) + zB * yc + zC;
        int32_t q = (int32_t)fminf(fmaxf(iz0 * 65000.0f, 0.0f), 65535.0f) << 16;
        int32_t dq = (int32_t)(zA * 65000.0f * 65536.0f);
        for (int x = a; x < b; x++, q += dq) {
          int32_t qi = q >> 16;
          if (qi < 0) qi = 0;
          if (qi + (qi >> 6) + 3 >= zl[x]) { line[x] = pc; if (qi > zl[x]) zl[x] = (uint16_t)(qi > 65535 ? 65535 : qi); }
        }
      } else {
        float izc = g_zConst > 0 ? 1.0f / g_zConst : 1.0f;
        uint16_t qt = zq(izc), qw = (uint16_t)fminf(65535.0f, izc * 65000.0f);
        for (int x = a; x < b; x++)
          if (qt >= zl[x]) { line[x] = pc; if (qw > zl[x]) zl[x] = qw; }
      }
      continue;
    }
    span(buf + y * W, a, b, y, pc);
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
  Vec3 tmp[12];
  int m = 0;
  bool anyFront = false;
  for (int i = 0; i < n; i++) {
    const Vec3& a = in[i];
    const Vec3& b = in[(i + 1) % n];
    bool ina = a.z >= cam.nearZ, inb = b.z >= cam.nearZ;
    if (ina) { tmp[m++] = a; anyFront = true; }
    if (ina != inb && m < 12) {
      float t = (cam.nearZ - a.z) / (b.z - a.z);
      tmp[m++] = {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, cam.nearZ};
    }
  }
  if (!anyFront || m < 3) return false;
  float sx[12], sy[12];
  float minx = 1e9f, maxx = -1e9f, miny = 1e9f, maxy = -1e9f;
  for (int i = 0; i < m; i++) {
    cam.project(tmp[i], sx[i], sy[i]);
    if (sx[i] < minx) minx = sx[i];
    if (sx[i] > maxx) maxx = sx[i];
    if (sy[i] < miny) miny = sy[i];
    if (sy[i] > maxy) maxy = sy[i];
  }
  if (maxx < 0 || minx >= gfx.width() || maxy < 0 || miny >= gfx.height()) return false;
  if (g_zbuf) {  // G10: the plane of 1/z on the screen, from the largest triangle of the polygon
    float best = 0;
    int bi = 1;
    for (int i = 1; i + 1 < m; i++) {
      float ar = fabsf((sx[i] - sx[0]) * (sy[i + 1] - sy[0]) - (sx[i + 1] - sx[0]) * (sy[i] - sy[0]));
      if (ar > best) { best = ar; bi = i; }
    }
    float z0 = 1.0f / tmp[0].z, z1 = 1.0f / tmp[bi].z, z2 = 1.0f / tmp[bi + 1].z;
    float x1 = sx[bi] - sx[0], y1 = sy[bi] - sy[0], x2 = sx[bi + 1] - sx[0], y2 = sy[bi + 1] - sy[0];
    float det = x1 * y2 - x2 * y1;
    if (fabsf(det) > 0.05f) {
      zA = ((z1 - z0) * y2 - (z2 - z0) * y1) / det;
      zB = ((z2 - z0) * x1 - (z1 - z0) * x2) / det;
      zC = z0 - zA * sx[0] - zB * sy[0];
      zPlane = true;
    } else {
      float zmax = 0;
      for (int i = 0; i < m; i++) zmax = fmaxf(zmax, tmp[i].z);
      g_zConst = zmax;  // a sliver: its far end
    }
  }
  fillConvex(gfx, sx, sy, m, col);
  zPlane = false;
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
