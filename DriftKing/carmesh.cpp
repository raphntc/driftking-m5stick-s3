// DriftKing - low-poly car generator and renderer (CARROS.md K1..K6).
//
// One generator builds every car of cars.cpp: a loft of octagonal sections
// plus parts (headlights, taillights, wing, fender flares, kit, wheels).
// Meshes are built once per model and level of detail and kept in a small
// cache (K4). The paint pattern is chosen when drawing (each body triangle
// knows its section and strip), so one mesh serves every paint.
//
// Animated groups: the 4 wheels (spin, camber, steering) and the 2 pop-up
// headlights; the body leans (roll) and dives (pitch) on its suspension
// while the wheels stay on the road (G5, K6).
#include "render3d.h"
#include <string.h>

namespace car3d {
namespace {

inline Vec3 sub(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3 cross(Vec3 a, Vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float dot3(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 norm(Vec3 a) {
  float l = sqrtf(dot3(a, a));
  return l > 1e-6f ? Vec3{a.x / l, a.y / l, a.z / l} : Vec3{0, 1, 0};
}

enum Mat : uint8_t {
  M_BODY, M_VINYL, M_GLASS, M_TIRE, M_RIM, M_DARK, M_HEAD, M_TAIL, M_CARBON, M_WALL, M_RIM2, M_POPLAMP, M_COUNT
};
struct MatDef { float r, g, b; float spec; bool emissive; };
const MatDef MATS[M_COUNT] = {
  {255, 104, 10, 0.55f, false},   // body (CarPaint)
  {10, 210, 255, 0.45f, false},   // vinyl (CarPaint)
  {22, 30, 62, 1.00f, false},     // glass
  {22, 22, 26, 0.10f, false},     // tyre tread
  {205, 210, 222, 0.90f, false},  // rim (CarPaint)
  {14, 14, 18, 0.25f, false},     // grille / underbody / kit
  {225, 245, 255, 0, true},       // headlight
  {170, 16, 34, 0, true},         // taillight (brighter when braking)
  {32, 32, 40, 0.60f, false},     // carbon wing
  {30, 30, 36, 0.20f, false},     // tyre sidewall / spokes
  {120, 124, 132, 0.60f, false},  // rim, darker half (mesh rims)
  {225, 245, 255, 0, true},       // headlight that is body colour when closed (pop-ups, far LOD)
};

// group of a vertex / triangle: 0 body, 1..4 wheels (FL FR RL RR), 5/6 pop-ups (L R)
enum { G_BODY = 0, G_FL, G_FR, G_RL, G_RR, G_POPL, G_POPR, G_COUNT };
const uint8_t NOZONE = 255;
const uint8_t STRIPE = 254;  // racing stripe overlay: vinyl with PT_RACING, hidden otherwise

struct Tri { uint16_t a, b, c; uint8_t mat, grp, zone; int8_t nx, ny, nz; };
// vertex in fixed point (1/4096 mesh unit): half the RAM of floats
struct P16 { int16_t x, y, z; };
const float FIX = 4096.0f, UNFIX = 1.0f / 4096.0f;
inline Vec3 unfix(const P16& p) { return {p.x * UNFIX, p.y * UNFIX, p.z * UNFIX}; }
bool overflowed = false;  // a mesh did not fit its slot (the showroom test checks it)

struct Mesh {
  const CarModel* m = nullptr;
  int8_t lod = -1;
  uint16_t nv = 0, nt = 0, maxv = 0, maxt = 0;
  P16* V = nullptr;
  uint8_t* G = nullptr;
  Tri* T = nullptr;
  float hx[2] = {0, 0}, hy[2] = {0, 0};  // pop-up hinges (left, right)
  uint32_t used = 0;
};

// ---- cache (CARROS.md K4): 2 detailed meshes (the player's car and the
// showroom / loading screen), 5 medium and 5 far (the bots). Sizes are the
// largest car of cars.cpp with a little room; the showroom test fails if a
// mesh does not fit.
const int MAXV0 = 336, MAXT0 = 436, MAXV1 = 144, MAXT1 = 168, MAXV2 = 72, MAXT2 = 62;
const int SLOTS0 = 2, SLOTS1 = 5, SLOTS2 = 5;
P16 V0[SLOTS0][MAXV0]; uint8_t G0[SLOTS0][MAXV0]; Tri T0[SLOTS0][MAXT0];
P16 V1[SLOTS1][MAXV1]; uint8_t G1[SLOTS1][MAXV1]; Tri T1[SLOTS1][MAXT1];
P16 V2b[SLOTS2][MAXV2]; uint8_t G2[SLOTS2][MAXV2]; Tri T2[SLOTS2][MAXT2];
Mesh slots[SLOTS0 + SLOTS1 + SLOTS2];
bool slotsReady = false;
uint32_t clock = 0;

void initSlots() {
  if (slotsReady) return;
  int k = 0;
  for (int i = 0; i < SLOTS0; i++, k++) { slots[k].V = V0[i]; slots[k].G = G0[i]; slots[k].T = T0[i]; slots[k].maxv = MAXV0; slots[k].maxt = MAXT0; slots[k].lod = 0; }
  for (int i = 0; i < SLOTS1; i++, k++) { slots[k].V = V1[i]; slots[k].G = G1[i]; slots[k].T = T1[i]; slots[k].maxv = MAXV1; slots[k].maxt = MAXT1; slots[k].lod = 1; }
  for (int i = 0; i < SLOTS2; i++, k++) { slots[k].V = V2b[i]; slots[k].G = G2[i]; slots[k].T = T2[i]; slots[k].maxv = MAXV2; slots[k].maxt = MAXT2; slots[k].lod = 2; }
  slotsReady = true;
}

// ------------------------------------------------------------ generator
struct Builder {
  Mesh& o;
  const CarModel& M;
  uint8_t grp = G_BODY;
  explicit Builder(Mesh& mesh, const CarModel& model) : o(mesh), M(model) {}

  int v(float x, float y, float z) {
    if (o.nv >= o.maxv) { overflowed = true; return o.maxv - 1; }
    o.V[o.nv] = {(int16_t)lrintf(x * FIX), (int16_t)lrintf(y * FIX), (int16_t)lrintf(z * FIX)};
    o.G[o.nv] = grp;
    return o.nv++;
  }
  void tri(int a, int b, int c, uint8_t m, Vec3 ref, uint8_t zone = NOZONE) {
    if (o.nt >= o.maxt) { overflowed = true; return; }
    const Vec3 V[] = {unfix(o.V[a]), unfix(o.V[b]), unfix(o.V[c])};
    const int ia = a, ib = b, ic = c;
    a = 0; b = 1; c = 2;
    Vec3 n = cross(sub(V[b], V[a]), sub(V[c], V[a]));
    if (dot3(n, n) < 1e-10f) return;
    n = norm(n);
    Vec3 ctr = {(V[a].x + V[b].x + V[c].x) / 3, (V[a].y + V[b].y + V[c].y) / 3, (V[a].z + V[b].z + V[c].z) / 3};
    int tb = ib, tc = ic;
    if (dot3(n, sub(ctr, ref)) < 0) { tb = ic; tc = ib; n = {-n.x, -n.y, -n.z}; }
    o.T[o.nt++] = {(uint16_t)ia, (uint16_t)tb, (uint16_t)tc, m, grp, zone,
                   (int8_t)(n.x * 127), (int8_t)(n.y * 127), (int8_t)(n.z * 127)};
  }
  void quad(int a, int b, int c, int d, uint8_t m, Vec3 ref, uint8_t zone = NOZONE) {
    tri(a, b, c, m, ref, zone);
    tri(a, c, d, m, ref, zone);
  }
  // quad from 4 points (ref = a point behind it)
  void quadP(Vec3 a, Vec3 b, Vec3 c, Vec3 d, uint8_t m, Vec3 ref) {
    int ia = v(a.x, a.y, a.z), ib = v(b.x, b.y, b.z), ic = v(c.x, c.y, c.z), id = v(d.x, d.y, d.z);
    quad(ia, ib, ic, id, m, ref);
  }
  // a flat polygon (disc) in the plane x = const, facing +x (dir 1) or -x (-1)
  void discX(float x, float y, float z, float r, int sides, uint8_t m, float dir) {
    int c = v(x, y, z), first = o.nv;
    for (int i = 0; i < sides; i++) {
      float a = i * 6.2831853f / sides + 0.5236f;
      v(x, y + r * sinf(a), z + r * cosf(a));
    }
    for (int i = 0; i < sides; i++) tri(c, first + i, first + (i + 1) % sides, m, Vec3{x - dir, y, z});
  }

  // body half width at x (from the sections)
  float widthAt(float x) const {
    const CarSection* S = M.sec;
    if (x >= S[0].x) return S[0].w;
    for (int s = 0; s + 1 < M.nsec; s++)
      if (x <= S[s].x && x >= S[s + 1].x) {
        float t = (S[s].x - x) / (S[s].x - S[s + 1].x);
        return S[s].w + (S[s + 1].w - S[s].w) * t;
      }
    return S[M.nsec - 1].w;
  }

  uint8_t stripMat(int s, int k, int lod) const {
    if (k == 7) return M_DARK;
    if (k == 2 || k == 4) return (s >= M.glassA && s <= M.glassB) ? M_GLASS : M_BODY;
    if (k == 3) return lod < 2 && (s == M.glassA || s == M.glassB) ? M_GLASS : M_BODY;
    return M_BODY;
  }

  void loft(int lod) {
    const CarSection* S = M.sec;
    int pick[10], np = 0;
    const int last = M.nsec - 1;
    if (lod == 0) {
      for (int s = 0; s < M.nsec; s++) pick[np++] = s;
    } else {
      int want[6] = {0, M.glassA, M.glassA + 1, M.glassB, M.glassB + 1, last};
      if (lod == 2) { want[1] = M.glassA + 1; want[2] = last; }
      int nw = lod == 2 ? 3 : 6;
      for (int i = 0; i < nw; i++) {
        int s = want[i] > last ? last : want[i];
        if (np == 0 || s > pick[np - 1]) pick[np++] = s;
      }
    }
    int base = o.nv;
    for (int i = 0; i < np; i++) {
      const CarSection& q = S[pick[i]];
      float mid = (q.yb + q.ys) * 0.5f;
      v(q.x, q.yb, -0.94f * q.w);
      v(q.x, mid, -q.w);
      v(q.x, q.ys, -0.93f * q.w);
      v(q.x, q.yr, -q.wr);
      v(q.x, q.yr, q.wr);
      v(q.x, q.ys, 0.93f * q.w);
      v(q.x, mid, q.w);
      v(q.x, q.yb, 0.94f * q.w);
    }
    for (int i = 0; i + 1 < np; i++) {
      int s = pick[i];
      Vec3 ref = {(S[s].x + S[pick[i + 1]].x) * 0.5f, 0.55f, 0};
      for (int k = 0; k < 8; k++) {
        if (k == 7 && lod > 0) continue;  // underside: only seen up close
        int k2 = (k + 1) & 7;
        uint8_t m = stripMat(s, k, lod);
        quad(base + i * 8 + k, base + i * 8 + k2, base + (i + 1) * 8 + k2, base + (i + 1) * 8 + k, m, ref,
             (uint8_t)(s * 8 + k));
      }
    }
    // racing stripes: a narrow band laid on the top strip (only cars that wear them)
    if (lod == 0 && M.pattern == PT_RACING) {
      const float sw = 0.16f, up = 0.012f;
      int sb = o.nv;
      for (int i = 0; i < np; i++) {
        const CarSection& q = S[pick[i]];
        v(q.x, q.yr + up, -sw);
        v(q.x, q.yr + up, sw);
      }
      for (int i = 0; i + 1 < np; i++)
        if (pick[i] != M.glassA && pick[i] != M.glassB)
          quad(sb + i * 2, sb + i * 2 + 1, sb + i * 2 + 3, sb + i * 2 + 2, M_BODY, Vec3{S[pick[i]].x, 0, 0}, STRIPE);
    }
    // nose (grille) and tail caps
    int lastB = base + (np - 1) * 8;
    if (lod == 0) {
      int nose = v(S[0].x + 0.02f, M.noseY, 0);
      int tail = v(S[last].x - 0.02f, M.tailY, 0);
      for (int k = 0; k < 8; k++) {
        tri(nose, base + k, base + ((k + 1) & 7), M_DARK, Vec3{S[0].x - 0.25f, 0.4f, 0});
        tri(tail, lastB + k, lastB + ((k + 1) & 7), M_BODY, Vec3{S[last].x + 0.2f, 0.5f, 0});
      }
    } else {
      Vec3 rn = {S[0].x - 0.25f, 0.4f, 0}, rt = {S[last].x + 0.2f, 0.5f, 0};
      quad(base + 0, base + 2, base + 5, base + 7, M_DARK, rn);
      quad(base + 2, base + 3, base + 4, base + 5, M_BODY, rn);
      quad(lastB + 0, lastB + 2, lastB + 5, lastB + 7, M_BODY, rt);
      quad(lastB + 2, lastB + 3, lastB + 4, lastB + 5, M_BODY, rt);
    }
  }

  void headlights(int lod) {
    const float* H = M.head;
    const CarSection* S = M.sec;
    float x = S[0].x + 0.03f;
    Vec3 ref = {x - 0.35f, (H[0] + H[1]) * 0.5f, 0};
    int style = M.lights;
    if (lod > 0 && style == L_ROUND2) style = L_FIXED;
    if (style == L_POPUP && lod > 0) {  // far: a lamp that only lights when open
      for (int sd = -1; sd <= 1; sd += 2) {
        int a = v(x, H[0], sd * H[2]), b = v(x, H[0], sd * H[3]), c = v(x, H[1], sd * H[4]), d = v(x, H[1], sd * H[5]);
        quad(a, b, c, d, M_POPLAMP, Vec3{ref.x, ref.y, sd * 0.5f});
      }
      return;
    }
    switch (style) {
      case L_BAR: {
        int a = v(x, H[0], -H[2]), b = v(x, H[0], H[2]), c = v(x, H[1], H[5]), d = v(x, H[1], -H[5]);
        quad(a, b, c, d, M_HEAD, ref);
        break;
      }
      case L_ROUND2: {
        float y = (H[0] + H[1]) * 0.5f, d = (H[2] - H[3]) * 0.25f, r = fminf((H[1] - H[0]) * 0.62f, d * 0.95f);
        for (int sd = -1; sd <= 1; sd += 2)
          for (int k = 0; k < 2; k++) discX(x, y, sd * ((H[2] + H[3]) * 0.5f + (k ? d : -d)), r, 6, M_HEAD, 1);
        break;
      }
      case L_POPUP: {  // a box on the hood, hinged at its rear edge (K6)
        const float L = 0.24f, D = 0.09f;
        float xf = S[1].x - 0.02f, yh = S[1].yr + 0.01f;
        for (int sd = -1; sd <= 1; sd += 2) {
          grp = sd < 0 ? G_POPL : G_POPR;
          o.hx[sd < 0 ? 0 : 1] = xf - L;
          o.hy[sd < 0 ? 0 : 1] = yh;
          float zi = sd * H[3] * 0.95f, zo = sd * fminf(H[2], S[1].wr * 0.98f);
          Vec3 c = {xf - L * 0.5f, yh - D * 0.5f, (zi + zo) * 0.5f};
          int p[8];
          for (int k = 0; k < 8; k++)
            p[k] = v(k & 1 ? xf : xf - L, k & 2 ? yh : yh - D, k & 4 ? zo : zi);
          quad(p[2], p[3], p[7], p[6], M_BODY, c);   // lid (top)
          quad(p[0], p[1], p[5], p[4], M_HEAD, c);   // lamp (bottom, faces forward when open)
          quad(p[1], p[3], p[7], p[5], M_DARK, c);   // front
          quad(p[0], p[2], p[6], p[4], M_DARK, c);   // back
          quad(p[0], p[1], p[3], p[2], M_BODY, c);   // sides
          quad(p[4], p[5], p[7], p[6], M_BODY, c);
          grp = G_BODY;
        }
        break;
      }
      default:
        for (int sd = -1; sd <= 1; sd += 2) {
          int a = v(x, H[0], sd * H[2]), b = v(x, H[0], sd * H[3]), c = v(x, H[1], sd * H[4]), d = v(x, H[1], sd * H[5]);
          quad(a, b, c, d, M_HEAD, Vec3{ref.x, ref.y, sd * 0.5f});
        }
    }
  }

  void taillights(int lod) {
    const float* L = M.tail;
    const CarSection& t = M.sec[M.nsec - 1];
    float x = t.x - 0.03f;
    Vec3 ref = {x + 0.2f, (L[0] + L[1]) * 0.5f, 0};
    int style = lod > 0 && (M.tails == T_ROUND2 || M.tails == T_VBARS) ? T_STRIP : M.tails;
    switch (style) {
      case T_FULL: {
        int a = v(x, L[0], -L[2]), b = v(x, L[0], L[2]), c = v(x, L[1], L[5]), d = v(x, L[1], -L[5]);
        quad(a, b, c, d, M_TAIL, ref);
        break;
      }
      case T_ROUND2: {
        float y = (L[0] + L[1]) * 0.5f, d = (L[2] - L[3]) * 0.25f, r = fminf((L[1] - L[0]) * 0.62f, d * 0.95f);
        for (int sd = -1; sd <= 1; sd += 2)
          for (int k = 0; k < 2; k++) discX(x, y, sd * ((L[2] + L[3]) * 0.5f + (k ? d : -d)), r, 6, M_TAIL, -1);
        break;
      }
      case T_VBARS: {
        float w = (L[2] - L[3]) / 5;
        for (int sd = -1; sd <= 1; sd += 2)
          for (int k = 0; k < 3; k++) {
            float z0 = L[3] + w * 2 * k, z1 = z0 + w;
            int a = v(x, L[0], sd * z0), b = v(x, L[0], sd * z1), c = v(x, L[1], sd * z1), d = v(x, L[1], sd * z0);
            quad(a, b, c, d, M_TAIL, Vec3{ref.x, ref.y, sd * 0.5f});
          }
        break;
      }
      default:
        for (int sd = -1; sd <= 1; sd += 2) {
          int a = v(x, L[0], sd * L[2]), b = v(x, L[0], sd * L[3]), c = v(x, L[1], sd * L[4]), d = v(x, L[1], sd * L[5]);
          quad(a, b, c, d, M_TAIL, Vec3{ref.x, ref.y, sd * 0.5f});
        }
    }
  }

  void wing(int lod) {
    const float* W = M.wingBox;
    const float* S = M.wingStand;
    float x0 = W[0], x1 = W[1], y0 = W[2], y1 = W[3], z = W[4];
    if (M.wing == W_GT) {
      int b0 = v(x0, y0, -z), b1 = v(x1, y0, -z), b2 = v(x1, y0, z), b3 = v(x0, y0, z);
      int t0 = v(x0, y1, -z), t1 = v(x1, y1 + 0.03f, -z), t2 = v(x1, y1 + 0.03f, z), t3 = v(x0, y1, z);
      Vec3 c = {(x0 + x1) / 2, (y0 + y1) / 2, 0};
      quad(t0, t1, t2, t3, M_CARBON, c);
      quad(b0, b1, b2, b3, M_CARBON, c);
      if (lod == 0) {
        quad(b1, b2, t2, t1, M_CARBON, c);
        quad(b0, b3, t3, t0, M_CARBON, c);
        quad(b0, b1, t1, t0, M_VINYL, c);
        quad(b3, b2, t2, t3, M_VINYL, c);
      }
      if (lod == 0)
        for (int sd = -1; sd <= 1; sd += 2) {
          int s0 = v(S[0], S[2], sd * S[3]), s1 = v(S[1], S[2], sd * S[3]);
          int s2 = v(S[1], y0, sd * S[3]), s3 = v(S[0], y0, sd * S[3]);
          float cx = (S[0] + S[1]) * 0.5f, cy = (S[2] + y0) * 0.5f;
          quad(s0, s1, s2, s3, M_CARBON, Vec3{cx, cy, sd * (S[3] - 0.15f)});
          quad(s0, s1, s2, s3, M_CARBON, Vec3{cx, cy, sd * (S[3] + 0.15f)});
        }
    } else if (M.wing == W_HOOP) {  // body-colour arch: centre plate, bent ends, two legs
      float zc = z * 0.55f, ye = y1 - 0.10f, deck = S[2];
      Vec3 up = {(x0 + x1) / 2, y1 - 1, 0}, dn = {(x0 + x1) / 2, y1 + 1, 0};
      quadP({x0, y1, -zc}, {x1, y1 + 0.02f, -zc}, {x1, y1 + 0.02f, zc}, {x0, y1, zc}, M_BODY, up);
      if (lod == 0) quadP({x0, y1, -zc}, {x1, y1 + 0.02f, -zc}, {x1, y1 + 0.02f, zc}, {x0, y1, zc}, M_CARBON, dn);
      if (lod == 2) return;
      for (int sd = -1; sd <= 1; sd += 2) {
        Vec3 in = {(x0 + x1) / 2, ye - 0.8f, sd * (zc - 0.4f)};
        quadP({x0, y1, sd * zc}, {x1, y1 + 0.02f, sd * zc}, {x1, ye, sd * z}, {x0, ye, sd * z}, M_BODY, in);
        float lx0 = x0 + 0.06f, lx1 = x1 - 0.04f;
        quadP({lx0, ye, sd * z}, {lx1, ye, sd * z}, {lx1, deck, sd * z * 0.97f}, {lx0, deck, sd * z * 0.97f}, M_BODY,
              Vec3{(x0 + x1) / 2, (ye + deck) / 2, sd * (z - 0.3f)});
        if (lod == 0)
          quadP({lx0, ye, sd * z}, {lx1, ye, sd * z}, {lx1, deck, sd * z * 0.97f}, {lx0, deck, sd * z * 0.97f}, M_CARBON,
                Vec3{(x0 + x1) / 2, (ye + deck) / 2, sd * (z + 0.3f)});
      }
    }
  }

  // fender flares: a box over each wheel arch, body colour
  void flares() {
    const float R = M.wheelR;
    const float axles[2] = {M.axleF, M.axleR};
    for (float ax : axles)
      for (int sd = -1; sd <= 1; sd += 2) {
        float x0 = ax - R * 1.3f, x1 = ax + R * 1.3f;
        float zi = sd * widthAt(ax) * 0.9f, zo = sd * (M.wheelZ + M.wheelHW * 0.5f + M.flare);
        float yt = 2 * R + 0.05f, yb = R * 1.05f;
        Vec3 in = {ax, R, sd * (fabsf(zi) - 0.3f)};
        quadP({x0, yt - 0.05f, zi}, {x1, yt - 0.05f, zi}, {x1 - 0.1f, yt, zo}, {x0 + 0.1f, yt, zo}, M_BODY, in);
        quadP({x0 + 0.1f, yt, zo}, {x1 - 0.1f, yt, zo}, {x1, yb, zo}, {x0, yb, zo}, M_BODY, in);
        quadP({x1, yt - 0.05f, zi}, {x1 - 0.1f, yt, zo}, {x1, yb, zo}, {x1 + 0.05f, yb, zi}, M_BODY, in);
        quadP({x0, yt - 0.05f, zi}, {x0 + 0.1f, yt, zo}, {x0, yb, zo}, {x0 - 0.05f, yb, zi}, M_BODY, in);
      }
  }

  void kit() {
    const CarSection* S = M.sec;
    const CarSection& n = S[0];
    const CarSection& t = S[M.nsec - 1];
    if (M.kit & KIT_SPLITTER) {
      float w = n.w + 0.08f, y = n.yb - 0.02f;
      quadP({n.x + 0.16f, y, -w}, {n.x + 0.16f, y, w}, {n.x - 0.3f, y, w}, {n.x - 0.3f, y, -w}, M_DARK, Vec3{n.x, y - 1, 0});
      quadP({n.x + 0.16f, y, -w}, {n.x + 0.16f, y, w}, {n.x + 0.16f, y + 0.05f, w}, {n.x + 0.16f, y + 0.05f, -w}, M_DARK,
            Vec3{n.x - 1, y, 0});
    }
    if (M.kit & KIT_SKIRTS)
      for (int sd = -1; sd <= 1; sd += 2) {
        float x0 = M.axleF - M.wheelR * 1.2f, x1 = M.axleR + M.wheelR * 1.2f;
        float z0 = sd * (widthAt(x0) * 0.96f + 0.02f), z1 = sd * (widthAt(x1) * 0.96f + 0.02f);
        float yb = S[M.nsec / 2].yb - 0.03f;
        quadP({x0, yb, z0}, {x1, yb, z1}, {x1, yb + 0.14f, z1}, {x0, yb + 0.14f, z0}, M_DARK, Vec3{(x0 + x1) / 2, yb, 0});
      }
    if (M.kit & KIT_DIFFUSER) {
      float w = t.w * 0.72f;
      quadP({t.x + 0.30f, t.yb - 0.02f, -w}, {t.x + 0.30f, t.yb - 0.02f, w}, {t.x - 0.06f, t.yb + 0.16f, w},
            {t.x - 0.06f, t.yb + 0.16f, -w}, M_DARK, Vec3{t.x + 1, t.yb + 0.8f, 0});
    }
    if (M.kit & KIT_4DOORS)
      for (int sd = -1; sd <= 1; sd += 2) {
        float x = (S[M.glassA].x + S[M.glassB].x) * 0.5f, z = sd * (widthAt(x) + 0.008f);
        float y0 = S[M.glassA].yb + 0.08f, y1 = S[M.glassA].ys - 0.02f;
        quadP({x - 0.018f, y0, z}, {x + 0.018f, y0, z}, {x + 0.018f, y1, z}, {x - 0.018f, y1, z}, M_DARK,
              Vec3{x, (y0 + y1) / 2, 0});
      }
  }

  void wheel(float cx, float cz, uint8_t id, int lod) {
    const float R = M.wheelR, RIM = M.rimR, HW = M.wheelHW;
    float side = cz > 0 ? 1.0f : -1.0f;
    grp = id;
    Vec3 ctr = {cx, R, cz};
    Vec3 inside = {cx, R, cz - side * 0.2f};
    if (lod == 2) {  // one dark square on the outside
      float r = R * 0.9f, z = cz + side * HW;
      quadP({cx - r, 0.02f, z}, {cx + r, 0.02f, z}, {cx + r, 2 * R, z}, {cx - r, 2 * R, z}, M_TIRE, inside);
      grp = G_BODY;
      return;
    }
    const int N = lod == 0 ? 10 : 6;
    int inner = o.nv;
    for (int i = 0; i < N; i++) { float a = i * 6.2831853f / N; v(cx + R * cosf(a), R + R * sinf(a), cz - side * HW); }
    int outer = o.nv;
    for (int i = 0; i < N; i++) { float a = i * 6.2831853f / N; v(cx + R * cosf(a), R + R * sinf(a), cz + side * HW); }
    if (lod == 1) {
      for (int i = 0; i < N; i++) {
        int j = (i + 1) % N;
        quad(inner + i, inner + j, outer + j, outer + i, M_TIRE, ctr);
        if (i >= 1 && i + 1 < N) tri(outer, outer + i, outer + j, M_RIM2, inside);  // flat dark face
      }
      grp = G_BODY;
      return;
    }
    int rim = o.nv;
    for (int i = 0; i < N; i++) { float a = i * 6.2831853f / N + 0.31f; v(cx + RIM * cosf(a), R + RIM * sinf(a), cz + side * (HW + 0.01f)); }
    int hub = v(cx, R, cz + side * (HW + 0.03f));
    for (int i = 0; i < N; i++) {
      int j = (i + 1) % N;
      quad(inner + i, inner + j, outer + j, outer + i, M_TIRE, ctr);
      quad(outer + i, outer + j, rim + j, rim + i, M_WALL, inside);
      uint8_t m = M.rim == RIM_DISC ? M_RIM : (M.rim == RIM_MESH ? ((i & 1) ? M_RIM2 : M_RIM) : ((i & 1) ? M_WALL : M_RIM));
      tri(hub, rim + i, rim + j, m, inside);
    }
    grp = G_BODY;
  }

  void build(int lod) {
    o.nv = o.nt = 0;
    o.m = &M;
    o.lod = (int8_t)lod;
    loft(lod);
    headlights(lod);
    taillights(lod);
    if (M.wing) wing(lod);
    if (lod == 0) {
      if (M.flare > 0) flares();
      if (M.kit) kit();
    }
    wheel(M.axleF, -M.wheelZ, G_FL, lod);
    wheel(M.axleF, M.wheelZ, G_FR, lod);
    wheel(M.axleR, -M.wheelZ, G_RL, lod);
    wheel(M.axleR, M.wheelZ, G_RR, lod);
  }
};

Mesh* meshFor(const CarModel& model, int lod) {
  initSlots();
  clock++;
  Mesh* best = nullptr;
  for (Mesh& m : slots) {
    if (m.lod != lod) continue;
    if (m.m == &model) { m.used = clock; return &m; }
    if (!best || m.used < best->used) best = &m;
  }
  Builder b(*best, model);
  b.build(lod);
  best->used = clock;
  return best;
}

const CarModel* current = nullptr;

// per-frame buffers (sized for the detailed mesh)
Vec3 CV[MAXV0];  // camera space
float SX[MAXV0], SY[MAXV0];
struct Draw { float z; uint16_t t; int8_t n[3]; };  // depth, triangle, world normal
Draw order[MAXT0];

void sortDraw(Draw* d, int n) {
  for (int i = 1; i < n; i++) {
    Draw k = d[i];
    int j = i - 1;
    while (j >= 0 && d[j].z < k.z) { d[j + 1] = d[j]; j--; }
    d[j + 1] = k;
  }
}

// 3x3 rotation + translation in mesh space: p' = R p + t
struct Xf { float m[9]; Vec3 t; };
inline Vec3 apply(const Xf& x, const Vec3& p) {
  return {x.m[0] * p.x + x.m[1] * p.y + x.m[2] * p.z + x.t.x, x.m[3] * p.x + x.m[4] * p.y + x.m[5] * p.z + x.t.y,
          x.m[6] * p.x + x.m[7] * p.y + x.m[8] * p.z + x.t.z};
}
inline Vec3 rotate(const Xf& x, const Vec3& p) {
  return {x.m[0] * p.x + x.m[1] * p.y + x.m[2] * p.z, x.m[3] * p.x + x.m[4] * p.y + x.m[5] * p.z,
          x.m[6] * p.x + x.m[7] * p.y + x.m[8] * p.z};
}
Xf mul(const Xf& a, const Xf& b) {  // a after b
  Xf r;
  for (int i = 0; i < 3; i++)
    for (int j = 0; j < 3; j++) r.m[i * 3 + j] = a.m[i * 3] * b.m[j] + a.m[i * 3 + 1] * b.m[3 + j] + a.m[i * 3 + 2] * b.m[6 + j];
  Vec3 t = rotate(a, b.t);
  r.t = {t.x + a.t.x, t.y + a.t.y, t.z + a.t.z};
  return r;
}
// rotation about an axis through pivot p: 0 = x, 1 = y, 2 = z
Xf rot(int axis, float ang, Vec3 p) {
  float c = cosf(ang), s = sinf(ang);
  Xf r = {{1, 0, 0, 0, 1, 0, 0, 0, 1}, {0, 0, 0}};
  if (axis == 0) { r.m[4] = c; r.m[5] = -s; r.m[7] = s; r.m[8] = c; }        // y,z
  else if (axis == 1) { r.m[0] = c; r.m[2] = -s; r.m[6] = s; r.m[8] = c; }   // x,z (steering)
  else { r.m[0] = c; r.m[1] = -s; r.m[3] = s; r.m[4] = c; }                  // x,y
  Vec3 rp = rotate(r, p);
  r.t = {p.x - rp.x, p.y - rp.y, p.z - rp.z};
  return r;
}

}  // namespace

bool meshOverflow() { return overflowed; }

int lodFor(float depth) { return depth < 30 ? 0 : (depth < 90 ? 1 : 2); }

void build() { build(CAR_MODELS[0]); }
void build(const CarModel& model) { current = &model; }
int triangles(int lod) { return meshFor(current ? *current : CAR_MODELS[0], lod)->nt; }
int vertices(int lod) { return meshFor(current ? *current : CAR_MODELS[0], lod)->nv; }

void paintOf(const CarModel& m, CarPaint& p) {
  for (int i = 0; i < 3; i++) { p.body[i] = m.body[i]; p.vinyl[i] = m.vinyl[i]; p.rim[i] = m.rimCol[i]; }
  p.pattern = m.pattern;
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
  drawModel(g, cam, current ? *current : CAR_MODELS[0], 0, pose, paint, reflection, fog);
}

void drawModel(Canvas& g, const Cam3D& cam, const CarModel& model, int lod, const CarPose& pose,
               const CarPaint& paint, bool reflection, const Fog& fog) {
  if (lod < 0) lod = 0;
  if (lod > 2) lod = 2;
  const Mesh& me = *meshFor(model, lod);
  const float ch = cosf(pose.heading), sh = sinf(pose.heading);
  const float s = pose.scale;

  // ---- group transforms in mesh space
  Xf X[G_COUNT];
  const Xf body = mul(rot(0, pose.roll, Vec3{0, 0.3f, 0}), rot(2, -pose.pitch, Vec3{0, 0.3f, 0}));
  X[G_BODY] = body;
  for (int w = 0; w < 4; w++) {
    bool front = w < 2;
    float sd = (w & 1) ? 1.0f : -1.0f;
    Vec3 c = {front ? model.axleF : model.axleR, model.wheelR, sd * model.wheelZ};
    Xf x = rot(2, -(front ? pose.spinF : pose.spinR), c);
    if (front) {
      x = mul(rot(0, -sd * model.camber, c), x);
      x = mul(rot(1, pose.steer, c), x);
    }
    X[G_FL + w] = x;
  }
  for (int k = 0; k < 2; k++) {
    float a = fminf(fmaxf(pose.lights, 0.0f), 1.0f) * 1.45f;
    X[G_POPL + k] = mul(body, rot(2, a, Vec3{me.hx[k], me.hy[k], 0}));
  }

  for (int i = 0; i < me.nv; i++) {
    Vec3 p = apply(X[me.G[i]], unfix(me.V[i]));
    Vec3 w = {pose.x + (p.x * ch - p.z * sh) * s, p.y * s + pose.lift, pose.z + (p.x * sh + p.z * ch) * s};
    if (reflection) w.y = -w.y;
    CV[i] = cam.toCam(w);
    if (CV[i].z < cam.nearZ) return;  // car straddles the camera: skip it
    cam.project(CV[i], SX[i], SY[i]);
  }

  // camera-relative lights so the car always reads well
  const Vec3 L = norm(Vec3{-cam.r.x * 0.45f + cam.u.x * 0.85f - cam.f.x * 0.55f,
                           -cam.r.y * 0.45f + cam.u.y * 0.85f - cam.f.y * 0.55f,
                           -cam.r.z * 0.45f + cam.u.z * 0.85f - cam.f.z * 0.55f});
  const Vec3 L2 = norm(Vec3{cam.r.x * 0.7f + cam.f.x * 0.75f, 0.15f + cam.r.y * 0.7f + cam.f.y * 0.75f,
                            cam.r.z * 0.7f + cam.f.z * 0.75f});
  const Vec3 H = norm(Vec3{L.x - cam.f.x, L.y - cam.f.y, L.z - cam.f.z});

  int cnt = 0;
  for (int i = 0; i < me.nt; i++) {
    const Tri& tr = me.T[i];
    Vec3 n = rotate(X[tr.grp], Vec3{tr.nx * (1 / 127.0f), tr.ny * (1 / 127.0f), tr.nz * (1 / 127.0f)});
    n = {n.x * ch - n.z * sh, n.y, n.x * sh + n.z * ch};
    if (reflection) n.y = -n.y;
    Vec3 nc = {dot3(n, cam.r), dot3(n, cam.u), dot3(n, cam.f)};
    if (dot3(nc, CV[tr.a]) >= 0) continue;  // back face
    float bias = (tr.mat == M_RIM || tr.mat == M_RIM2 || tr.mat == M_WALL) ? 0.35f * s
                 : (tr.mat == M_HEAD || tr.mat == M_TAIL || tr.mat == M_POPLAMP || tr.zone == STRIPE) ? 0.3f * s : 0;
    order[cnt].z = CV[tr.a].z + CV[tr.b].z + CV[tr.c].z - bias;
    order[cnt].t = (uint16_t)i;
    order[cnt].n[0] = (int8_t)(n.x * 127);
    order[cnt].n[1] = (int8_t)(n.y * 127);
    order[cnt].n[2] = (int8_t)(n.z * 127);
    cnt++;
  }
  sortDraw(order, cnt);

  const bool open = pose.lights > 0.5f;
  for (int k = 0; k < cnt; k++) {
    const Tri& tr = me.T[order[k].t];
    uint8_t mi = tr.mat;
    if (mi == M_POPLAMP && !open) mi = M_BODY;
    if (tr.zone == STRIPE) {
      if (paint.pattern != PT_RACING) continue;
      mi = M_VINYL;
    } else if (mi == M_BODY && tr.zone != NOZONE) {  // paint pattern
      int sec = tr.zone >> 3, st = tr.zone & 7;
      bool side = st == 0 || st == 6, top = st == 2 || st == 3 || st == 4, upper = st == 1 || st == 5;
      bool vin = false;
      switch (paint.pattern) {
        case PT_TWOTONE: vin = side; break;
        case PT_HOODROOF: vin = top; break;
        case PT_RACING: vin = st == 3 && !(model.pattern == PT_RACING); break;
        case PT_FRONT: vin = sec <= 1; break;
        case PT_DOOR: vin = (side || upper) && sec >= model.glassA && sec < model.glassB; break;
        default: vin = side && sec >= model.vinylA && sec <= model.vinylB; break;
      }
      if (vin) mi = M_VINYL;
    }
    MatDef m = MATS[mi];
    if (mi == M_BODY) { m.r = paint.body[0]; m.g = paint.body[1]; m.b = paint.body[2]; }
    else if (mi == M_VINYL) { m.r = paint.vinyl[0]; m.g = paint.vinyl[1]; m.b = paint.vinyl[2]; }
    else if (mi == M_RIM) { m.r = paint.rim[0]; m.g = paint.rim[1]; m.b = paint.rim[2]; }
    else if (mi == M_RIM2) { m.r = paint.rim[0] * 0.55f; m.g = paint.rim[1] * 0.55f; m.b = paint.rim[2] * 0.55f; }
    else if (mi == M_TAIL && pose.brake) { m.r = 255; m.g = 50; m.b = 70; }
    const Vec3 n = {order[k].n[0] * (1 / 127.0f), order[k].n[1] * (1 / 127.0f), order[k].n[2] * (1 / 127.0f)};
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
    g_zConst = depth;  // G10: the triangle's depth, for the viaduct maps
    fillConvex(g, tx, ty, 3, shadeFog(r, gg, b, depth, fog));
  }
}

}  // namespace car3d
