// DriftKing - Mp9/Mp10: the maps made on the device.
//
// Pista do Dia: the date is the seed. Points around a deformed circle
// (a few slow waves of the radius, stretched into an oval) become a closed
// Catmull-Rom loop; a map with a curve too tight, a part that touches
// another or the wrong length is thrown away and the next seed is drawn.
// The scenery (theme, objects, music, surface) comes from one of 8 flat
// maps, also drawn from the date. Everybody gets the same track that day.
//
// Sua Rua: the phone reads a GPX route (or a track drawn with the finger),
// simplifies it and sends the points in metres; here it is scaled to a lap
// of about 5 km of the game, smoothed until it fits, and checked the same way.
//
// Both find their clipping points and drift zones in their sharpest curves.
#include "game.h"
#include <math.h>
#include <string.h>

static inline float glen(V2 v) { return sqrtf(v.x * v.x + v.y * v.y); }

// the rules a map made here must pass (the hand-made ones pass them too)
static const float GEN_MIN_R = 55;     // px: the tightest curve (Passo Velho is 58)
static const float GEN_MIN_LEN = 3600, GEN_MAX_LEN = 6500;

bool Game::trackValid(const Track& t, float* minR, float* minD) {
  float mr = 1e9f, md = 1e9f;
  if (t.n < 120 || t.n >= Track::MAXP - 4) return false;
  for (int i = 0; i < t.n; i++) {
    int a = (i - 4 + t.n) % t.n, b = (i + 4) % t.n;
    V2 p = t.c[i], pa = t.c[a], pb = t.c[b];
    float la = glen(p - pa), lb = glen(pb - p), lc = glen(pb - pa);
    V2 u = p - pa, w = pb - pa;
    float ar = fabsf(u.x * w.y - u.y * w.x);
    float R = ar > 1e-3f ? la * lb * lc / (2 * ar) : 1e6f;
    if (R < mr) mr = R;
  }
  // the same check as the simulator's: parts of the lap 260 px apart along
  // it must keep two barriers and a gap between them
  for (int i = 0; i < t.n; i++)
    for (int j = i + 1; j < t.n; j++) {
      int d = j - i < t.n - (j - i) ? j - i : t.n - (j - i);
      if (d * 12 < 260) continue;
      float dx = t.c[i].x - t.c[j].x, dy = t.c[i].y - t.c[j].y;
      float q = dx * dx + dy * dy;
      if (q < md) md = q;
    }
  md = sqrtf(md);
  // the points of the lap 12 to 16 px apart, as on the hand-made maps (a long
  // control segment would spread them: 64 samples each)
  for (int i = 0; i < t.n; i++)
    if (glen(t.c[(i + 1) % t.n] - t.c[i]) > 16.5f) return false;
  if (minR) *minR = mr;
  if (minD) *minD = md;
  return mr >= GEN_MIN_R && md >= 2 * t.wallOff + 8 && t.len >= GEN_MIN_LEN && t.len <= GEN_MAX_LEN;
}

bool Game::genInstall(int k) {
  track.build(TRACKS[k]);
  return trackValid(track);
}

// clipping points on the sharpest apexes, drift zones on the two longest
// bends, stars by the length
void Game::genFinish(int k) {
  TrackDef& d = TRACKS[k];
  const int n = track.n;
  static float turn[Track::MAXP];
  for (int i = 0; i < n; i++) {
    V2 a = track.c[i] - track.c[(i - 4 + n) % n], b = track.c[(i + 4) % n] - track.c[i];
    turn[i] = fabsf(atan2f(a.x * b.y - a.y * b.x, a.x * b.x + a.y * b.y));
  }
  ClipDef* clips = GEN_CLIPS[k - TRACK_DAILY];
  ZoneDef* zones = GEN_ZONES[k - TRACK_DAILY];
  // clips: the 6 sharpest peaks, 50 points apart
  int pick[8], np = 0;
  for (int c = 0; c < 6; c++) {
    int best = -1;
    for (int i = 0; i < n; i++) {
      if (turn[i] < 0.35f) continue;
      bool near = false;
      for (int q = 0; q < np; q++) {
        int dd = abs(i - pick[q]);
        if (dd > n / 2) dd = n - dd;
        if (dd < 50) near = true;
      }
      if (!near && (best < 0 || turn[i] > turn[best])) best = i;
    }
    if (best < 0) break;
    pick[np++] = best;
  }
  for (int a = 0; a < np; a++)  // in lap order
    for (int b = a + 1; b < np; b++)
      if (pick[b] < pick[a]) { int t = pick[a]; pick[a] = pick[b]; pick[b] = t; }
  for (int q = 0; q < np; q++) clips[q].at = (uint16_t)(pick[q] * 1000 / n);
  d.nclips = (uint8_t)np;
  // zones: the windows of 40 points that turn the most, apart from each other
  int zc[2], nz = 0;
  for (int z = 0; z < 2; z++) {
    int best = -1;
    float bs = 0;
    for (int i = 20; i < n - 20; i++) {
      if (nz && abs(i - zc[0]) < 80) continue;
      float s = 0;
      for (int j = -20; j <= 20; j++) s += turn[(i + j + n) % n];
      if (s > bs) { bs = s; best = i; }
    }
    if (best < 0 || bs < 2.0f) break;
    zc[nz++] = best;
  }
  if (nz == 2 && zc[1] < zc[0]) { int t = zc[0]; zc[0] = zc[1]; zc[1] = t; }
  for (int z = 0; z < nz; z++) {
    uint16_t from = (uint16_t)((zc[z] - 12) * 1000 / n), to = (uint16_t)((zc[z] + 12) * 1000 / n);
    float span = (float)(to - from);
    zones[z] = ZoneDef{from, to, {(uint16_t)(span * 1.2f), (uint16_t)(span * 2.6f), (uint16_t)(span * 4.4f)}};
  }
  d.nzones = (uint8_t)nz;
  for (int s = 0; s < 3; s++) d.soloStars[s] = (uint16_t)(roundf(track.len * 1.2f * (s + 1) / 500) * 500);
}

// a control segment longer than maxLen gets points in between (straight
// parts stay straight, and the lap keeps its 12 px between points)
static int subdivide(float* px, float* py, int n, float maxLen) {
  static float ox[GEN_MAXC], oy[GEN_MAXC];
  int m = 0;
  for (int i = 0; i < n; i++) {
    int j = (i + 1) % n;
    float dx = px[j] - px[i], dy = py[j] - py[i];
    int parts = (int)ceilf(sqrtf(dx * dx + dy * dy) / maxLen);
    if (parts < 1) parts = 1;
    for (int k = 0; k < parts; k++) {
      if (m >= GEN_MAXC) return -1;
      ox[m] = px[i] + dx * k / parts;
      oy[m] = py[i] + dy * k / parts;
      m++;
    }
  }
  memcpy(px, ox, sizeof(float) * m);
  memcpy(py, oy, sizeof(float) * m);
  return m;
}

// ---------------------------------------------------------------- Pista do Dia
static uint32_t gx;
static inline uint32_t grand() {  // xorshift32
  gx ^= gx << 13;
  gx ^= gx >> 17;
  gx ^= gx << 5;
  return gx;
}
static inline float gfr() { return (grand() >> 8) * (1.0f / 16777216.0f); }

bool Game::makeDaily(uint32_t ymd) {
  if (st != ST_TITLE) return false;
  static const uint8_t TEMPL[8] = {0, 1, 3, 7, 11, 13, 14, 15};  // sol, orla, neon, festival, cana, aero, deserto, lago
  TrackDef& d = TRACKS[TRACK_DAILY];
  const int cur = trackIdx;
  uint32_t seed = ymd * 2654435761u ^ 0x9e3779b9u;
  bool ok = false;
  for (genTry = 1; genTry <= 60 && !ok; genTry++) {
    gx = seed + genTry * 7919u;
    if (!gx) gx = 1;
    for (int w = 0; w < 4; w++) grand();
    const TrackDef& t = TRACKS[TEMPL[grand() % 8]];
    d.halfW = t.halfW; d.curbW = t.curbW; d.wallOff = t.wallOff; d.lampEvery = t.lampEvery;
    d.theme = t.theme; d.props = t.props; d.nprops = t.nprops; d.music = t.music;
    d.dirtFrom = t.dirtFrom; d.dirtTo = t.dirtTo; d.grip = t.grip; d.sandOff = t.sandOff;
    d.crowd = false;
    // after 30 tries the waves get calmer: it always ends in a map
    float calm = genTry > 30 ? 0.6f : 1.0f;
    int N = 12 + (int)(grand() % 7);
    float R = 520 + gfr() * 200, ex = 1.0f + gfr() * 0.6f;
    float a2 = (0.10f + gfr() * 0.20f) * calm, a3 = (0.05f + gfr() * 0.15f) * calm, a5 = (0.03f + gfr() * 0.09f) * calm;
    float p2 = gfr() * 6.283f, p3 = gfr() * 6.283f, p5 = gfr() * 6.283f, rot = gfr() * 6.283f;
    float minX = 1e9f, minY = 1e9f;
    float px[GEN_MAXC], py[GEN_MAXC];
    for (int i = 0; i < N; i++) {
      float th = 6.2831853f * (i + (gfr() - 0.5f) * 0.5f) / N;
      float r = R * (1 + a2 * sinf(2 * th + p2) + a3 * sinf(3 * th + p3) + a5 * sinf(5 * th + p5));
      float x = cosf(th) * r * ex, y = sinf(th) * r;
      px[i] = x * cosf(rot) - y * sinf(rot);
      py[i] = x * sinf(rot) + y * cosf(rot);
      if (px[i] < minX) minX = px[i];
      if (py[i] < minY) minY = py[i];
    }
    N = subdivide(px, py, N, 280);
    if (N < 0) continue;
    for (int i = 0; i < N; i++) {
      GEN_CTRL[0][i][0] = (int16_t)(px[i] - minX + 300);
      GEN_CTRL[0][i][1] = (int16_t)(py[i] - minY + 300);
    }
    d.nctrl = (uint8_t)N;
    ok = genInstall(TRACK_DAILY);
  }
  genTry--;
  if (ok) {
    genFinish(TRACK_DAILY);
    dailyYmd = ymd;
  }
  setTrack(cur);  // the current map back (or the new one, if it is this)
  return ok;
}

// ---------------------------------------------------------------- Sua Rua
bool Game::makeStreet(const int16_t (*pts)[2], int n) {
  if (st != ST_TITLE || n < 4 || n > GEN_MAXC) return false;
  TrackDef& d = TRACKS[TRACK_STREET];
  const int cur = trackIdx;
  static float px[GEN_MAXC], py[GEN_MAXC];
  for (int i = 0; i < n; i++) { px[i] = pts[i][0]; py[i] = pts[i][1]; }
  bool ok = false;
  // the route in the game's size; when it does not fit, smooth it (each
  // point towards its neighbours) and try again
  for (genTry = 1; genTry <= 12 && !ok; genTry++) {
    float L = 0;
    for (int i = 0; i < n; i++) L += hypotf(px[(i + 1) % n] - px[i], py[(i + 1) % n] - py[i]);
    if (L < 1) break;
    float s = 4800.0f / L;
    float minX = 1e9f, minY = 1e9f;
    for (int i = 0; i < n; i++) {
      if (px[i] * s < minX) minX = px[i] * s;
      if (py[i] * s < minY) minY = py[i] * s;
    }
    // clockwise like the other maps (shoelace area > 0 with y down)
    float area = 0;
    for (int i = 0; i < n; i++) area += px[i] * py[(i + 1) % n] - px[(i + 1) % n] * py[i];
    static float sx[GEN_MAXC], sy[GEN_MAXC];
    for (int i = 0; i < n; i++) {
      int j = area >= 0 ? i : n - 1 - i;
      sx[i] = px[j] * s - minX + 300;
      sy[i] = py[j] * s - minY + 300;
      if (sx[i] > 32000 || sy[i] > 32000) return false;
    }
    int m = subdivide(sx, sy, n, 280);
    if (m < 0) break;  // too many points for the room
    for (int i = 0; i < m; i++) {
      GEN_CTRL[1][i][0] = (int16_t)sx[i];
      GEN_CTRL[1][i][1] = (int16_t)sy[i];
    }
    d.nctrl = (uint8_t)m;
    ok = genInstall(TRACK_STREET);
    if (!ok) {
      static float qx[GEN_MAXC], qy[GEN_MAXC];
      for (int i = 0; i < n; i++) {
        int a = (i - 1 + n) % n, b = (i + 1) % n;
        qx[i] = px[i] * 0.5f + (px[a] + px[b]) * 0.25f;
        qy[i] = py[i] * 0.5f + (py[a] + py[b]) * 0.25f;
      }
      memcpy(px, qx, sizeof(float) * n);
      memcpy(py, qy, sizeof(float) * n);
    }
  }
  genTry--;
  if (ok) genFinish(TRACK_STREET);
  else {  // back to the oval: a map that does not fit is never left behind
    static const int16_t OVAL[10][2] = {{400, 300}, {700, 250}, {1000, 300}, {1200, 450}, {1200, 650},
                                        {1000, 800}, {700, 850}, {400, 800}, {250, 650}, {250, 450}};
    memcpy(GEN_CTRL[1], OVAL, sizeof OVAL);
    d.nctrl = 10;
    d.nclips = d.nzones = 0;
  }
  setTrack(cur);
  return ok;
}
