// DriftKing - 3D loading screen (see loading.h).
#include "loading.h"
#include "render3d.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

namespace {

inline float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
inline uint8_t c8(float v) { return (uint8_t)(v < 0 ? 0 : (v > 255 ? 255 : v)); }
inline uint32_t hash(uint32_t x) {
  x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
  return x;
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
  car3d::build();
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
  Cam3D cam;
  cam.pos = {0, camH, -camD};
  cam.yaw = 1.5707963f;  // looking along +Z
  cam.pitch = atan2f(camH - 0.45f, camD);
  cam.focal = focal;
  cam.cx = cx;
  cam.cy = cy;
  cam.nearZ = 0.5f;
  cam.setup();

  CarPose pose;
  pose.heading = yaw;
  pose.roll = roll;
  pose.steer = -0.40f;  // counter-steer, like holding a drift
  pose.lift = 0.012f * sinf(t * 23.0f);
  CarPaint paint;
  Fog none;
  car3d::draw(g, cam, pose, paint, reflection, none);

  if (!reflection) {
    float d;
    car3d::projectLocal(cam, pose, -1.30f, 0.05f, -0.84f, rearL[0], rearL[1], d);
    car3d::projectLocal(cam, pose, -1.30f, 0.05f, 0.84f, rearR[0], rearR[1], d);
    float back[2], front[2];
    car3d::projectLocal(cam, pose, -2.2f, 0, 0, back[0], back[1], d);
    car3d::projectLocal(cam, pose, 2.2f, 0, 0, front[0], front[1], d);
    float dx = back[0] - front[0], dy = back[1] - front[1];
    float l = sqrtf(dx * dx + dy * dy);
    backDir[0] = l > 0 ? dx / l : -1;
    backDir[1] = l > 0 ? dy / l : 0;
    car3d::projectLocal(cam, pose, 0, 0, 0, glowX, glowY, d);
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
  yaw = -0.80f - 0.30f * sinf(t * 0.55f);
  roll = -0.06f + 0.015f * sinf(t * 1.7f);
  cx = w * 0.58f;
  cy = h * 0.55f;
  focal = w * 0.72f;
  groundY = (int)(cy - focal * (camH - 0.45f) / camD);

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
