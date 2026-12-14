#include "scenery.h"
#include "game.h"

// ---------------------------------------------------------------- sprites
static const TCol CEDAR_COLS[] = {{24, 64, 40}, {40, 92, 56}, {70, 50, 34}};
const Sprite SPR_CEDAR = {9, 22,
  "....g...."
  "...gGg..."
  "...gGg..."
  "..gGGGg.."
  "...gGg..."
  "..gGGGg.."
  ".gGGgGGg."
  "..gGGGg.."
  ".gGGgGGg."
  "gGGGgGGGg"
  "..gGGGg.."
  ".gGGgGGg."
  "gGGGgGGGg"
  "gGgGgGgGg"
  ".gGGgGGg."
  "gGGGgGGGg"
  "GGgGgGgGG"
  "gGGGgGGGg"
  "....b...."
  "....b...."
  "....b...."
  "....b....",
  "gGb", CEDAR_COLS};
// yellow curve sign with a black chevron (touge)
static const TCol SIGN_COLS[] = {{255, 206, 0}, {20, 20, 20}, {120, 120, 126}};
const Sprite SPR_SIGN = {9, 13,
  "KKKKKKKKK"
  "KyyyyyyyK"
  "KyyKKyyyK"
  "KyyyKKyyK"
  "KyyyyKKyK"
  "KyyyKKyyK"
  "KyyKKyyyK"
  "KyyyyyyyK"
  "KKKKKKKKK"
  "....p...."
  "....p...."
  "....p...."
  "....p....",
  "yKp", SIGN_COLS};

static const TCol PALM_COLS[] = {{46, 140, 70}, {96, 190, 90}, {120, 84, 50}, {84, 58, 36}, {150, 110, 60}};
const Sprite SPR_PALM = {13, 24,
  "...GG....GG.."
  "..GggG..GggG."
  ".Gg..GGGG..gG"
  "Gg..GggbgG..g"
  "g..Gg.bB.gG.."
  "..Gg..bB..gG."
  ".g....bB...g."
  "......bB....."
  "......bB....."
  ".....bB......"
  ".....bB......"
  ".....bB......"
  ".....bB......"
  "....bB......."
  "....bB......."
  "....bB......."
  "....bB......."
  "....bB......."
  "....bB......."
  "....bB......."
  "...bBB......."
  "...bBB......."
  "..ccccc......"
  "..ccccc......",
  "gGbBc", PALM_COLS};

static const TCol CONE_COLS[] = {{255, 120, 20}, {245, 245, 245}, {40, 40, 44}};
const Sprite SPR_CONE = {7, 9,
  "...o..."
  "...o..."
  "..ooo.."
  "..WWW.."
  "..ooo.."
  ".ooooo."
  ".WWWWW."
  "ooooooo"
  "KKKKKKK",
  "oWK", CONE_COLS};

// ---- Parte 13: the Interior and the touges
// a clump of sugar cane (Canavial)
static const TCol CANE_COLS[] = {{120, 170, 60}, {176, 200, 90}, {150, 120, 50}};
static const Sprite SPR_CANE = {11, 16,
  "g...G..g..G"
  ".g.G..g..G."
  "..gG.gGg.G."
  "G.gGgG.gGg."
  ".GgGgG.gGg."
  "..gGgGgGgG."
  ".gbGgbGgbG."
  "..bg.bg.bg."
  "..bG.bG.bG."
  "..bg.bg.bg."
  "..bG.bG.bG."
  "..bg.bg.bg."
  "..bG.bG.bG."
  "..bg.bg.bg."
  "..bG.bG.bG."
  "..bg.bg.bg.",
  "gGb", CANE_COLS};
// cactus (Deserto)
static const TCol CACTUS_COLS[] = {{60, 130, 70}, {96, 170, 90}};
static const Sprite SPR_CACTUS = {9, 16,
  "....g...."
  "...gGg..."
  "...gGg..."
  "g..gGg..."
  "gG.gGg..g"
  "gG.gGg.Gg"
  "gG.gGg.Gg"
  "gGggGg.Gg"
  ".gGgGggGg"
  "...gGgGg."
  "...gGg..."
  "...gGg..."
  "...gGg..."
  "...gGg..."
  "...gGg..."
  "...gGg...",
  "gG", CACTUS_COLS};
// pine under snow (Lago Congelado, Turnpike)
static const TCol PINE_COLS[] = {{30, 70, 56}, {236, 240, 250}, {80, 60, 46}};
static const Sprite SPR_PINE = {11, 22,
  ".....w....."
  "....wgw...."
  "....ggg...."
  "...wgwgw..."
  "...ggggg..."
  "..wgggwgw.."
  "...ggggg..."
  "..wgwgggw.."
  "..ggggggg.."
  ".wgggwgggw."
  "..ggggggg.."
  ".wgwgggwgw."
  ".ggggggggg."
  "wgggwgwgggw"
  "ggggggggggg"
  "wgwgggggwgw"
  "ggggggggggg"
  ".....b....."
  ".....b....."
  ".....b....."
  ".....b....."
  ".....b.....",
  "gwb", PINE_COLS};
// maple in autumn (Iroha Duplo): red or yellow by the variation
static const TCol MAPLE_R[] = {{200, 40, 30}, {240, 90, 40}, {90, 60, 40}};
static const TCol MAPLE_Y[] = {{220, 150, 20}, {250, 200, 60}, {90, 60, 40}};
static const char MAPLE_PX[] =
  "...rRrR...."
  ".rRrRrRrR.."
  "rRrRRrRrRr."
  "RrRrRRrRrRr"
  "rRRrRrRrRRr"
  "RrRrRRrRrRr"
  ".rRrRbRrRr."
  "..rR.bRrR.."
  ".....b....."
  ".....b....."
  ".....b....."
  "....bbb....";
static const Sprite SPR_MAPLE_R = {11, 12, MAPLE_PX, "rRb", MAPLE_R};
static const Sprite SPR_MAPLE_Y = {11, 12, MAPLE_PX, "rRb", MAPLE_Y};
// bamboo (Passo Velho)
static const TCol BAMBOO_COLS[] = {{70, 140, 60}, {130, 190, 90}, {40, 90, 40}};
static const Sprite SPR_BAMBOO = {9, 24,
  "G..g...G."
  ".GgG..Gg."
  "g.gG.gGg."
  ".GgGGg.Gg"
  "..gG.gG.."
  "..gG.gGd."
  "..dd.dd.."
  "..gG.gG.."
  ".dgG.gG.."
  "..gG.dd.."
  "..dd.gG.."
  "..gG.gG.."
  "..gG.gG.."
  "..gG.dd.."
  "..gG.gG.."
  "..dd.gG.."
  "..gG.gG.."
  "..gG.gG.."
  "..gG.dd.."
  "..gG.gG.."
  "..dd.gG.."
  "..gG.gG.."
  "..gG.gG.."
  "..gG.gG..",
  "gGd", BAMBOO_COLS};

void drawSprite(Canvas& g, const Cam3D& c, const Sprite& spr, const Vec3& base, float worldH, const Fog& fog) {
  if (base.z < c.nearZ + 1) return;
  float sx, sy;
  c.project(base, sx, sy);
  float k = c.focal / base.z * worldH / spr.h;  // screen pixels per sprite pixel
  float W = spr.w * k, H = spr.h * k;
  int x0 = (int)(sx - W * 0.5f), y0 = (int)(sy - H), x1 = (int)(sx + W * 0.5f), y1 = (int)sy;
  const int SW = g.width(), SH = g.height();
  if (x1 < 0 || x0 >= SW || y1 < 0 || y0 >= SH || H < 1) return;
  uint16_t pal[8];
  int np = 0;
  for (const char* q = spr.keys; *q && np < 8; q++, np++) {
    const TCol& t = spr.cols[np];
    pal[np] = dkPix(shadeFog(t.r, t.g, t.b, base.z, fog));
  }
  uint8_t map[128];
  for (int i = 0; i < 128; i++) map[i] = 255;
  for (int i = 0; i < np; i++) map[(uint8_t)spr.keys[i]] = (uint8_t)i;
  uint16_t* buf = dkBuf(g);
  float inv = 1.0f / k;
  int ya = y0 < 0 ? 0 : y0, yb = y1 > SH ? SH : y1;
  int xa = x0 < 0 ? 0 : x0, xb = x1 > SW ? SW : x1;
  for (int y = ya; y < yb; y++) {
    int ry = (int)((y - y0) * inv);
    if (ry >= spr.h) ry = spr.h - 1;
    const char* row = spr.px + ry * spr.w;
    uint16_t* line = buf + y * SW;
    for (int x = xa; x < xb; x++) {
      int rx = (int)((x - x0) * inv);
      if (rx >= spr.w) rx = spr.w - 1;
      uint8_t m = map[(uint8_t)row[rx] & 127];
      if (m != 255) line[x] = pal[m];
    }
  }
}

// ---------------------------------------------------------------- boxes
void drawBox(Canvas& g, const Cam3D& c, const Fog& fog, float x, float z, float tx, float tz, float len, float wid,
             float y0, float h, const TCol& col, float sunAngle, bool top) {
  const float nx = -tz, nz = tx;  // across the road
  const float hl = len * 0.5f, hw = wid * 0.5f;
  // corners (bottom), counter-clockwise seen from above
  float cxs[4] = {x + tx * hl + nx * hw, x - tx * hl + nx * hw, x - tx * hl - nx * hw, x + tx * hl - nx * hw};
  float czs[4] = {z + tz * hl + nz * hw, z - tz * hl + nz * hw, z - tz * hl - nz * hw, z + tz * hl - nz * hw};
  Vec3 B[4], T[4];
  for (int i = 0; i < 4; i++) {
    B[i] = c.toCam(Vec3{cxs[i], y0, czs[i]});
    T[i] = c.toCam(Vec3{cxs[i], y0 + h, czs[i]});
  }
  const float sx = cosf(sunAngle), sz = sinf(sunAngle);
  // side faces: between corner i and i+1; outward normal
  for (int i = 0; i < 4; i++) {
    int j = (i + 1) & 3;
    float mx = (cxs[i] + cxs[j]) * 0.5f, mz = (czs[i] + czs[j]) * 0.5f;
    float ox = mx - x, oz = mz - z;  // outward
    float vx = c.pos.x - mx, vz = c.pos.z - mz;
    if (ox * vx + oz * vz <= 0) continue;  // facing away
    float ol = sqrtf(ox * ox + oz * oz);
    float lit = ol > 0 ? (ox * sx + oz * sz) / ol : 0;
    float k = 0.62f + 0.3f * (lit > 0 ? lit : 0) + (i & 1 ? 0.06f : 0);
    Vec3 q[4] = {B[i], B[j], T[j], T[i]};
    float d = (B[i].z + B[j].z) * 0.5f;
    fillPoly3D(g, c, q, 4, shadeFog(col.r * k, col.g * k, col.b * k, d, fog));
  }
  if (top && c.pos.y > y0 + h) {
    Vec3 q[4] = {T[0], T[1], T[2], T[3]};
    float d = (T[0].z + T[2].z) * 0.5f;
    fillPoly3D(g, c, q, 4, shadeFog(col.r * 1.05f, col.g * 1.05f, col.b * 1.05f, d, fog));
  }
}

float g_crowdHype = 0;

float propRadius(uint8_t kind) {
  switch (kind) {
    case PROP_STAND: return 34;
    case PROP_TENT: return 14;
    case PROP_FLARE: return 16;
    case PROP_SHIP: return 110;
    case PROP_CRANE: return 40;
    case PROP_BUILDING: return 30;
    case PROP_CONTAINERS: return 18;
    case PROP_TOWER: return 20;
    case PROP_PILLAR: return 8;
    case PROP_HANGAR: return 50;
    case PROP_ROCK: return 26;
    case PROP_WAGON: return 30;
    case PROP_BOOKS: return 24;
    case PROP_TOYBLOCK: return 14;
    default: return 10;
  }
}

// ---------------------------------------------------------------- objects
static const TCol CONTAINER_COLS[] = {{200, 50, 40}, {40, 90, 170}, {40, 140, 80}, {230, 140, 40}, {150, 150, 160}, {120, 40, 120}};
static const TCol BUILDING_COLS[] = {{200, 190, 170}, {170, 180, 196}, {226, 210, 186}, {140, 150, 170}, {210, 170, 150}};

void drawProp(Canvas& g, const Cam3D& c, const Fog& fog, const PropInst& p, const Theme& th, float depth, float time) {
  const float sun = th.sunAngle;
  switch (p.kind) {
    case PROP_PALM: {
      Vec3 b = c.toCam(Vec3{p.x, 0, p.z});
      drawSprite(g, c, SPR_PALM, b, 30.0f + (p.var & 7), fog);
      break;
    }
    case PROP_CONE: {
      Vec3 b = c.toCam(Vec3{p.x, 0, p.z});
      drawSprite(g, c, SPR_CONE, b, 4.5f, fog);
      break;
    }
    case PROP_KIOSK: {
      drawBox(g, c, fog, p.x, p.z, p.tx, p.tz, 14, 10, 0, 7, TCol{236, 230, 210}, sun);
      TCol roof = (p.var & 1) ? TCol{220, 60, 50} : TCol{40, 150, 200};
      drawBox(g, c, fog, p.x, p.z, p.tx, p.tz, 18, 14, 7, 2, roof, sun);
      break;
    }
    case PROP_BUILDING: {
      const TCol& col = BUILDING_COLS[p.var % 5];
      float h = 40 + (p.var % 7) * 14, w = 26 + (p.var >> 5) * 3;
      drawBox(g, c, fog, p.x, p.z, p.tx, p.tz, w, 22, 0, h, col, sun, false);
      if (depth < 240) {  // window rows on the faces towards the camera
        TCol wc = th.cityLight;
        float nx = -p.tz, nz = p.tx;
        float side = ((c.pos.x - p.x) * nx + (c.pos.z - p.z) * nz) > 0 ? 1.0f : -1.0f;
        float fx = p.x + nx * 11.2f * side, fz = p.z + nz * 11.2f * side;
        for (float y = 8; y < h - 4; y += 9) {
          Vec3 a = c.toCam(Vec3{fx - p.tx * w * 0.4f, y, fz - p.tz * w * 0.4f});
          Vec3 b2 = c.toCam(Vec3{fx + p.tx * w * 0.4f, y, fz + p.tz * w * 0.4f});
          line3D(g, c, a, b2, shadeFog(wc.r * 0.8f, wc.g * 0.8f, wc.b * 0.8f, depth, fog));
        }
      }
      break;
    }
    case PROP_CONTAINERS: {
      int levels = 1 + (p.var % 3);
      for (int l = 0; l < levels; l++)
        drawBox(g, c, fog, p.x, p.z, p.tx, p.tz, 24, 10, l * 10.0f, 10, CONTAINER_COLS[(p.var + l * 3) % 6], sun,
                l == levels - 1);
      break;
    }
    case PROP_CRANE: {
      const TCol Y{236, 190, 40};
      float nx = -p.tz, nz = p.tx;
      // four legs, a portal beam and the jib reaching over the road
      for (int a = -1; a <= 1; a += 2)
        for (int b = -1; b <= 1; b += 2)
          drawBox(g, c, fog, p.x + p.tx * 12 * a + nx * 10 * b, p.z + p.tz * 12 * a + nz * 10 * b, p.tx, p.tz, 3, 3, 0, 56,
                  Y, sun, false);
      drawBox(g, c, fog, p.x, p.z, p.tx, p.tz, 30, 24, 56, 6, Y, sun);
      float sw = sinf(time * 0.3f + p.var) * 0.25f;  // the jib slowly swings
      float jx = nx * cosf(sw) - p.tx * sinf(sw), jz = nz * cosf(sw) - p.tz * sinf(sw);
      drawBox(g, c, fog, p.x - jx * 40, p.z - jz * 40, jx, jz, 90, 4, 62, 4, Y, sun);
      break;
    }
    case PROP_SHIP: {
      drawBox(g, c, fog, p.x, p.z, p.tx, p.tz, 210, 34, 0, 20, TCol{40, 60, 90}, sun);
      drawBox(g, c, fog, p.x - p.tx * 70, p.z - p.tz * 70, p.tx, p.tz, 34, 26, 20, 22, TCol{236, 236, 230}, sun);
      for (int k = 0; k < 4; k++)
        drawBox(g, c, fog, p.x + p.tx * (k * 28 - 20), p.z + p.tz * (k * 28 - 20), p.tx, p.tz, 24, 30, 20, 10,
                CONTAINER_COLS[(p.var + k) % 6], sun);
      break;
    }
    case PROP_NEON: {
      TCol col = (p.var & 1) ? th.extra : th.lamp;
      Vec3 a = c.toCam(Vec3{p.x, 0, p.z}), b = c.toCam(Vec3{p.x, 16, p.z});
      uint16_t k = shadeFog(col.r, col.g, col.b, depth, fog);
      line3D(g, c, a, b, k);
      if (b.z > c.nearZ) {
        float sx, sy;
        c.project(b, sx, sy);
        int r = (int)(1.4f * c.focal / b.z);
        if (r < 1) r = 1;
        if (r > 4) r = 4;
        g.fillCircle((int)sx, (int)sy, r, k);
      }
      break;
    }
    case PROP_TOWER: {
      // wireframe pyramid of light
      TCol col = th.mountains;
      uint16_t k = shadeFog(col.r, col.g, col.b, depth, fog);
      float h = 70 + (p.var % 5) * 20, r = 22;
      Vec3 top = c.toCam(Vec3{p.x, h, p.z});
      Vec3 b[4];
      for (int i = 0; i < 4; i++) {
        float a = i * 1.5708f + 0.785f;
        b[i] = c.toCam(Vec3{p.x + cosf(a) * r, 0, p.z + sinf(a) * r});
      }
      for (int i = 0; i < 4; i++) {
        line3D(g, c, b[i], top, k);
        line3D(g, c, b[i], b[(i + 1) & 3], k);
      }
      break;
    }
    case PROP_CEDAR: {
      Vec3 b = c.toCam(Vec3{p.x, 0, p.z});
      drawSprite(g, c, SPR_CEDAR, b, 34.0f + (p.var & 15), fog);
      break;
    }
    case PROP_SIGN: {
      Vec3 b = c.toCam(Vec3{p.x, 0, p.z});
      drawSprite(g, c, SPR_SIGN, b, 9.0f, fog);
      break;
    }
    case PROP_PILLAR: {
      drawBox(g, c, fog, p.x, p.z, p.tx, p.tz, 7, 7, 0, 3, TCol{230, 190, 40}, sun, false);
      drawBox(g, c, fog, p.x, p.z, p.tx, p.tz, 7, 7, 3, 30, TCol{150, 150, 156}, sun, false);
      break;
    }
    case PROP_VENDING: {
      // vending machine: a white box whose front glows (a cheap point of light at night)
      drawBox(g, c, fog, p.x, p.z, p.tx, p.tz, 6, 4, 0, 9, TCol{226, 230, 236}, sun);
      float nx = -p.tz, nz = p.tx;
      float side = ((c.pos.x - p.x) * nx + (c.pos.z - p.z) * nz) > 0 ? 1.0f : -1.0f;
      Vec3 q[4] = {c.toCam(Vec3{p.x + nx * 2.1f * side - p.tx * 2.4f, 2, p.z + nz * 2.1f * side - p.tz * 2.4f}),
                   c.toCam(Vec3{p.x + nx * 2.1f * side + p.tx * 2.4f, 2, p.z + nz * 2.1f * side + p.tz * 2.4f}),
                   c.toCam(Vec3{p.x + nx * 2.1f * side + p.tx * 2.4f, 8, p.z + nz * 2.1f * side + p.tz * 2.4f}),
                   c.toCam(Vec3{p.x + nx * 2.1f * side - p.tx * 2.4f, 8, p.z + nz * 2.1f * side - p.tz * 2.4f})};
      TCol l = (p.var & 1) ? TCol{120, 220, 255} : TCol{255, 240, 170};
      fillPoly3D(g, c, q, 4, RGB((int)l.r, (int)l.g, (int)l.b));
      break;
    }
    case PROP_STAND: {
      // grandstand: three steps of seats facing the road, a roof, and the
      // crowd as coloured dots that jump when a x5 combo goes by (Mp8)
      float nx = -p.tz, nz = p.tx;
      float side = ((c.pos.x - p.x) * nx + (c.pos.z - p.z) * nz) > 0 ? 1.0f : -1.0f;
      const TCol seat{150, 156, 170}, roof{230, 40, 140};
      for (int s = 0; s < 3; s++) {
        float o = (s - 1) * 6.0f * side;  // the back row is the highest
        drawBox(g, c, fog, p.x - nx * o, p.z - nz * o, p.tx, p.tz, 56, 6, 0, 3 + s * 4.0f, seat, sun);
      }
      for (int a = -1; a <= 1; a += 2)
        drawBox(g, c, fog, p.x + p.tx * 27 * a - nx * 7 * side, p.z + p.tz * 27 * a - nz * 7 * side, p.tx, p.tz, 1.5f, 1.5f,
                0, 20, TCol{90, 90, 96}, sun, false);
      drawBox(g, c, fog, p.x - nx * 2 * side, p.z - nz * 2 * side, p.tx, p.tz, 58, 20, 20, 1.2f, roof, sun);
      if (depth < 260) {
        static const uint16_t SHIRT[6] = {RGB(240, 60, 60), RGB(60, 140, 240), RGB(250, 220, 40), RGB(240, 240, 240),
                                          RGB(60, 200, 110), RGB(250, 120, 200)};
        int px = depth < 120 ? 2 : 1;
        for (int s = 0; s < 3; s++)
          for (int m = 0; m < 14; m++) {
            uint32_t h = (uint32_t)(p.var * 131 + s * 31 + m * 7) * 2654435761u;
            float jump = g_crowdHype > 0 ? g_crowdHype * 2.2f * fabsf(sinf(time * 9 + (h >> 20))) : 0.4f * ((h >> 9) & 1) * fabsf(sinf(time * 2 + m));
            float o = (s - 1) * 6.0f * side + 1.5f * side;
            float al = (m - 6.5f) * 3.8f + ((h >> 12) & 3) * 0.4f;
            Vec3 v = c.toCam(Vec3{p.x - nx * o + p.tx * al, 3 + s * 4.0f + 1.6f + jump, p.z - nz * o + p.tz * al});
            if (v.z < c.nearZ + 1) continue;
            float sx, sy;
            c.project(v, sx, sy);
            uint16_t col = SHIRT[(h >> 16) % 6];
            if (g_crowdHype > 0 && ((h >> 4) & 3) == 0 && fmodf(time * 6 + m, 1.0f) < 0.3f) col = RGB(255, 255, 255);  // camera flashes
            g.fillRect((int)sx, (int)sy - px, px, px * 2, col);
          }
      }
      break;
    }
    case PROP_TENT: {
      // festival tent: a striped box with a pointed roof (two triangles)
      static const TCol TENT[4] = {{230, 50, 50}, {40, 120, 220}, {250, 200, 30}, {40, 170, 90}};
      const TCol& tc = TENT[p.var & 3];
      drawBox(g, c, fog, p.x, p.z, p.tx, p.tz, 14, 14, 0, 6, TCol{240, 240, 236}, sun);
      float nx = -p.tz, nz = p.tx;
      Vec3 top = c.toCam(Vec3{p.x, 12, p.z});
      Vec3 cn[4];
      for (int i = 0; i < 4; i++) {
        float a = (i == 0 || i == 3) ? 7.5f : -7.5f, b = (i < 2) ? 7.5f : -7.5f;
        cn[i] = c.toCam(Vec3{p.x + p.tx * a + nx * b, 6, p.z + p.tz * a + nz * b});
      }
      for (int i = 0; i < 4; i++) {
        Vec3 tri[3] = {cn[i], cn[(i + 1) & 3], top};
        float k = (i & 1) ? 0.85f : 1.0f;
        fillPoly3D(g, c, tri, 3, shadeFog(tc.r * k, tc.g * k, tc.b * k, depth, fog));
      }
      break;
    }
    case PROP_FLARE: {
      // coloured smoke rising from a flare on the ground, drifting with the wind
      static const TCol SMK[4] = {{255, 70, 120}, {80, 200, 255}, {255, 200, 40}, {150, 90, 255}};
      const TCol& sc = SMK[p.var & 3];
      Vec3 b = c.toCam(Vec3{p.x, 0.5f, p.z});
      if (b.z > c.nearZ + 1 && depth < 300) {
        float sx, sy;
        c.project(b, sx, sy);
        g.fillCircle((int)sx, (int)sy, 1, RGB(255, 240, 200));
      }
      for (int k = 0; k < 6; k++) {
        float t = fmodf(time * 0.35f + k / 6.0f + (p.var & 7) * 0.13f, 1.0f);
        Vec3 v = c.toCam(Vec3{p.x + t * 10 + sinf(time + k) * 1.5f, 1 + t * 26, p.z + t * 4});
        if (v.z < c.nearZ + 2) continue;
        float sx, sy;
        c.project(v, sx, sy);
        int r = (int)((2.0f + t * 7.0f) * c.focal / v.z);
        if (r < 1) r = 1;
        if (r > 16) r = 16;
        fillCircleDither(g, (int)sx, (int)sy, r, shadeFog(sc.r, sc.g, sc.b, v.z, fog), 0.55f * (1 - t));
      }
      break;
    }
    // ---- Parte 13
    case PROP_CANE: {  // a row of cane: two clumps side by side
      float nx = -p.tz, nz = p.tx;
      for (int k = -1; k <= 1; k += 2) {
        Vec3 b = c.toCam(Vec3{p.x + p.tx * 7 * k + nx * (p.var & 3), 0, p.z + p.tz * 7 * k + nz * (p.var & 3)});
        drawSprite(g, c, SPR_CANE, b, 15.0f + (p.var & 3), fog);
      }
      break;
    }
    case PROP_HANGAR: {  // a big shed with a rusty curved-ish roof (two slopes)
      const TCol wall{150, 150, 140}, roof{150, 90, 60};
      drawBox(g, c, fog, p.x, p.z, p.tx, p.tz, 80, 50, 0, 18, wall, sun, false);
      drawBox(g, c, fog, p.x, p.z, p.tx, p.tz, 82, 40, 18, 6, roof, sun, false);
      drawBox(g, c, fog, p.x, p.z, p.tx, p.tz, 82, 22, 24, 4, roof, sun);
      break;
    }
    case PROP_ROCK: {  // a red-rock mesa (Deserto), in steps
      static const TCol RK[3] = {{176, 90, 50}, {196, 110, 64}, {150, 76, 46}};
      float h = 26 + (p.var % 5) * 10;
      drawBox(g, c, fog, p.x, p.z, p.tx, p.tz, 44, 30, 0, h * 0.6f, RK[p.var % 3], sun, false);
      drawBox(g, c, fog, p.x, p.z, p.tx, p.tz, 30, 20, h * 0.6f, h * 0.4f, RK[(p.var + 1) % 3], sun);
      break;
    }
    case PROP_CACTUS: {
      Vec3 b = c.toCam(Vec3{p.x, 0, p.z});
      drawSprite(g, c, SPR_CACTUS, b, 12.0f + (p.var & 7), fog);
      break;
    }
    case PROP_PINE: {
      Vec3 b = c.toCam(Vec3{p.x, 0, p.z});
      drawSprite(g, c, SPR_PINE, b, 30.0f + (p.var & 15), fog);
      break;
    }
    case PROP_MAPLE: {
      Vec3 b = c.toCam(Vec3{p.x, 0, p.z});
      drawSprite(g, c, (p.var & 1) ? SPR_MAPLE_Y : SPR_MAPLE_R, b, 18.0f + (p.var & 7), fog);
      break;
    }
    case PROP_BAMBOO: {
      Vec3 b = c.toCam(Vec3{p.x, 0, p.z});
      drawSprite(g, c, SPR_BAMBOO, b, 34.0f + (p.var & 15), fog);
      break;
    }
    case PROP_LANTERN: {  // stone lantern: base, post, a lit box, a roof
      const TCol st{150, 150, 140};
      drawBox(g, c, fog, p.x, p.z, p.tx, p.tz, 4, 4, 0, 1.2f, st, sun);
      drawBox(g, c, fog, p.x, p.z, p.tx, p.tz, 1.6f, 1.6f, 1.2f, 3.5f, st, sun, false);
      bool night = th.light >= 1;
      drawBox(g, c, fog, p.x, p.z, p.tx, p.tz, 3, 3, 4.7f, 2.2f, night ? TCol{255, 200, 110} : TCol{120, 116, 106}, sun, false);
      drawBox(g, c, fog, p.x, p.z, p.tx, p.tz, 5, 5, 6.9f, 1.0f, st, sun);
      break;
    }
    case PROP_WAGON: {  // a freight wagon on its rails (Patio de Trem)
      static const TCol WG[3] = {{140, 60, 40}, {60, 80, 110}, {90, 90, 96}};
      drawBox(g, c, fog, p.x, p.z, p.tx, p.tz, 60, 10, 0, 1.5f, TCol{70, 66, 60}, sun);
      drawBox(g, c, fog, p.x, p.z, p.tx, p.tz, 50, 9, 2.5f, 11, WG[p.var % 3], sun);
      break;
    }
    case PROP_BOOKS: {  // Parte 15: a pile of giant books, each a little turned
      static const TCol BK[6] = {{200, 50, 50}, {40, 90, 170}, {240, 200, 60}, {40, 140, 80}, {150, 60, 140}, {230, 120, 40}};
      int n = 2 + p.var % 3;
      for (int l = 0; l < n; l++) {
        float a = ((p.var >> (l + 1)) & 1 ? 0.18f : -0.14f) * (l & 1 ? 1 : -1);
        float tx = p.tx * cosf(a) - p.tz * sinf(a), tz = p.tx * sinf(a) + p.tz * cosf(a);
        drawBox(g, c, fog, p.x, p.z, tx, tz, 40 - l * 3, 28 - l * 2, l * 6.0f, 5.2f, BK[(p.var + l) % 6], sun, false);
        drawBox(g, c, fog, p.x, p.z, tx, tz, 39 - l * 3, 26 - l * 2, l * 6.0f + 5.2f, 0.8f, TCol{246, 242, 230}, sun, l == n - 1);  // pages
      }
      break;
    }
    case PROP_TOYBLOCK: {  // toy blocks: a big cube and a small one on it
      static const TCol TB[5] = {{230, 50, 50}, {40, 110, 220}, {250, 210, 40}, {50, 170, 90}, {240, 130, 30}};
      drawBox(g, c, fog, p.x, p.z, p.tx, p.tz, 16, 16, 0, 16, TB[p.var % 5], sun);
      if (p.var & 1) drawBox(g, c, fog, p.x + p.tx * 2, p.z + p.tz * 2, p.tz, -p.tx, 10, 10, 16, 10, TB[(p.var + 2) % 5], sun);
      break;
    }
    case PROP_MUG: {  // a pencil cup with pencils sticking out
      drawBox(g, c, fog, p.x, p.z, p.tx, p.tz, 14, 14, 0, 20, TCol{60, 140, 200}, sun);
      static const uint16_t PC[3] = {RGB(250, 200, 40), RGB(220, 60, 60), RGB(60, 170, 90)};
      for (int k = 0; k < 3; k++) {
        float ox = (k - 1) * 3.5f;
        Vec3 a = c.toCam(Vec3{p.x + p.tz * ox, 20, p.z - p.tx * ox});
        Vec3 b = c.toCam(Vec3{p.x + p.tz * (ox * 2) + p.tx * (k - 1) * 3, 36.0f + k * 3, p.z - p.tx * (ox * 2) + p.tz * (k - 1) * 3});
        line3D(g, c, a, b, PC[k]);
      }
      break;
    }
    default:
      break;
  }
}
