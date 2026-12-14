// DriftKing - Mp6, the city: the shortcut (atalho) of a map, its traffic
// lights and the Sprint A->B finish line.
//
// The shortcut is an open line of points that leaves the lap at one point and
// joins it again further on. A car is allowed anywhere inside the main road's
// barriers or inside the shortcut's; the main barrier is open where the
// shortcut leaves. While a car is on the shortcut its lap point moves along
// the part of the lap it skips, so laps, positions and the traffic go on
// working.
#include "game.h"
#include "palette.h"

static inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static inline float dot(const V2& a, const V2& b) { return a.x * b.x + a.y * b.y; }
static inline float len2(const V2& a) { return a.x * a.x + a.y * a.y; }
static inline float lenv(const V2& a) { return sqrtf(len2(a)); }

static int nearestPoint(const Track& t, V2 p) {
  int bi = 0;
  float bd = 1e18f;
  for (int i = 0; i < t.n; i++) {
    float d = len2(t.c[i] - p);
    if (d < bd) { bd = d; bi = i; }
  }
  return bi;
}

void Track::buildBranch(const TrackDef& def) {
  bn = 0;
  for (int i = 0; i < MAXP; i++) gap[i] = 0;
  nlights = 0;
  for (int k = 0; k < def.nlights && k < 4; k++) lightSeg[nlights++] = (int16_t)(def.lights[k] * n / 1000 % n);
  sprintEnd = def.sprintEnd ? def.sprintEnd * n / 1000 : 0;
  deck = def.deck;
  ncross = 0;
  if (deck)  // where the road passes over (or under) another part of the lap
    for (int i = 0; i < n && ncross < 24; i += 2)
      for (int j = 0; j < n; j++) {
        int d = i > j ? i - j : j - i;
        if (d < 30 || n - d < 30) continue;
        if (len2(c[i] - c[j]) < (wallAt(i) + wallAt(j) + 10) * (wallAt(i) + wallAt(j) + 10) && fabsf(h[i] - h[j]) > 10) {
          crossSeg[ncross++] = (int16_t)i;
          break;
        }
      }
  if (def.nbranch < 2) return;
  bFrom = nearestPoint(*this, V2(def.branch[0][0], def.branch[0][1]));
  bTo = nearestPoint(*this, V2(def.branch[def.nbranch - 1][0], def.branch[def.nbranch - 1][1]));
  bHalf = halfW * 0.6f;
  bWall = bHalf + curbW + 8;
  // a polyline from the lap point bFrom through the inner points to bTo,
  // one point every 12 px
  V2 pts[18];
  int np = 0;
  pts[np++] = c[bFrom];
  for (int k = 1; k < def.nbranch - 1 && np < 17; k++) pts[np++] = V2(def.branch[k][0], def.branch[k][1]);
  pts[np++] = c[bTo];
  bc[bn++] = pts[0];
  for (int k = 0; k + 1 < np && bn < MAXB; k++) {
    V2 d = pts[k + 1] - pts[k];
    float L = lenv(d);
    int steps = (int)(L / 12.0f + 0.5f);
    if (steps < 1) steps = 1;
    for (int s = 1; s <= steps && bn < MAXB; s++) bc[bn++] = pts[k] + d * ((float)s / steps);
  }
  for (int i = 0; i < bn; i++) {
    V2 t = bc[i < bn - 1 ? i + 1 : i] - bc[i > 0 ? i - 1 : i];
    float l = lenv(t);
    if (l < 1e-3f) l = 1;
    t = t * (1.0f / l);
    bnrm[i] = V2(t.y, -t.x);
  }
  // open barriers: the main ones that stand inside the shortcut, and the
  // shortcut's that stand inside the main road
  for (int i = 0; i < n; i++)
    for (int sd = -1; sd <= 1; sd += 2) {
      V2 w = c[i] + nrm[i] * (wallAt(i) * sd);
      float bl, bt;
      bool in;
      brNearest(w, bl, bt, in);
      if (in && fabsf(bl) < bWall + 4) gap[i] |= sd > 0 ? 1 : 2;
    }
  for (int i = 0; i < bn; i++) {
    bgap[i] = 0;
    for (int sd = -1; sd <= 1; sd += 2) {
      V2 w = bc[i] + bnrm[i] * (bWall * sd);
      float lat, tt;
      int s = nearestPoint(*this, w);
      s = nearest(w, s, lat, tt, 3);
      if (fabsf(lat) < wallAt(s) + 2) bgap[i] |= sd > 0 ? 1 : 2;
    }
  }
}

int Track::brNearest(const V2& p, float& lat, float& t, bool& inside) const {
  float best = 1e18f;
  int bi = 0;
  float braw = 0;
  for (int i = 0; i + 1 < bn; i++) {
    V2 a = bc[i], ab = bc[i + 1] - a;
    float l2 = len2(ab);
    float raw = l2 > 0 ? dot(p - a, ab) / l2 : 0;
    float tt = clampf(raw, 0, 1);
    V2 q = a + ab * tt;
    float d = len2(p - q);
    if (d < best) { best = d; bi = i; braw = raw; t = tt; }
  }
  V2 nm = bnrm[bi] * (1 - t) + bnrm[bi + 1] * t;
  lat = dot(p - (bc[bi] + (bc[bi + 1] - bc[bi]) * t), nm);
  inside = !((bi == 0 && braw < 0) || (bi == bn - 2 && braw > 1));
  return bi;
}

// ---- traffic lights: green 6.5 s, yellow 1.5 s, red 5 s, each light offset
int Game::lightPhase(int k) const {
  float cyc = fmodf(lightClock + k * 4.3f, 13.0f);
  return cyc < 6.5f ? 0 : (cyc < 8.0f ? 1 : 2);
}

// distance from s (along the lap) to the next stop line of a light that is
// not green, for the traffic (-1 none near)
float Game::lightStopDist(float s) const {
  float best = -1;
  const float L = track.len;
  for (int k = 0; k < track.nlights; k++) {
    int ph = lightPhase(k);
    if (ph == 0) continue;
    float stop = track.sd[track.lightSeg[k]];
    float d = fmodf(stop - s, L);
    if (d < 0) d += L;
    if (ph == 1 && d < 25) continue;  // yellow and too close to stop: goes on
    if (d < 300 && (best < 0 || d < best)) best = d;
  }
  return best;
}

bool Game::crossLine(bool& half, int prevSeg, int seg) const {
  const int n = track.n;
  if (!sprintOn()) {
    if (seg > n * 2 / 5 && seg < n * 3 / 5) half = true;
    return half && prevSeg > n * 9 / 10 && seg < n / 10;
  }
  const int F = track.sprintEnd;
  if (seg > F * 2 / 5 && seg < F * 3 / 5) half = true;
  return half && prevSeg < F && seg >= F && seg - prevSeg < n / 4;
}

// the player ran a red light while drifting: a risk bonus. Took the shortcut:
// a note on the phone.
void Game::cityStep(int prevSeg, float dt) {
  lightClock += dt;
  if (st != ST_RACE) return;
  const int n = track.n;
  for (int k = 0; k < track.nlights; k++) {
    int ls = track.lightSeg[k];
    bool crossed = (ls - prevSeg + n) % n <= (car.seg - prevSeg + n) % n && car.seg != prevSeg && ((car.seg - prevSeg + n) % n) < 8;
    if (!crossed || lightPhase(k) != 2) continue;
    if (car.drifting && modeDef->driftScoring) {
      pendingScore += 600.0f * multiplier;
      emit(EV_REDLIGHT);
      banner("FUROU O SINAL!", COL_RED, 1.0f);
    }
  }
  if (car.onBr && !brWas) {
    emit(EV_SHORTCUT);
    banner("ATALHO!", COL_CYAN, 0.8f);
  }
  brWas = car.onBr;
}
