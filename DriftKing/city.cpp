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
  nlive = 0;
  for (int k = 0; k < def.nlive && k < 4; k++) {
    LiveInst& L = live[nlive++];
    L.kind = def.live[k].kind;
    L.period = def.live[k].period;
    L.start = def.live[k].start;
    L.seg = (int16_t)(def.live[k].at * n / 1000 % n);
    if (L.kind == LIVE_TRAIN)  // the rails go through the barriers
      for (int d = -1; d <= 1; d++) gap[(L.seg + d + n) % n] |= 3;
  }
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
  for (int k = 0; k < track.nlive; k++) {  // Mp7: the gates and the bridge stop the traffic too
    const Track::LiveInst& Lv = track.live[k];
    if ((Lv.kind != LIVE_TRAIN && Lv.kind != LIVE_BRIDGE) || !liveStopping(k)) continue;
    float stop = track.sd[(Lv.seg - (Lv.kind == LIVE_BRIDGE ? 3 : 0) + track.n) % track.n] - 10;
    float d = fmodf(stop - s, L);
    if (d < 0) d += L;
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
  // Mp7: a live event starts; the player crosses the rails with the gates down
  for (int k = 0; k < track.nlive; k++) {
    float t = liveT(k);
    if (t >= 0 && t < dt) {
      lastLive = track.live[k].kind;
      emit(EV_LIVE);
      static const char* const TXT[5] = {"", "TREM!", "PONTE SUBINDO!", "GUINDASTE!", "APAGAO!"};
      banner(TXT[lastLive], COL_ORANGE, 1.4f);
    }
    if (track.live[k].kind == LIVE_TRAIN && t >= 0 && t < 3.3f) {
      int ls = track.live[k].seg;
      int a = (ls - prevSeg + n) % n, b = (car.seg - prevSeg + n) % n;
      if (car.seg != prevSeg && a <= b && b < 8) {
        if (modeDef->driftScoring) pendingScore += 1000.0f * multiplier;
        emit(EV_TRAIN);
        banner("NO ULTIMO SEGUNDO!", COL_YELLOW, 1.3f);
      }
    }
  }
  if (car.onBr && !brWas) {
    emit(EV_SHORTCUT);
    banner("ATALHO!", COL_CYAN, 0.8f);
  }
  brWas = car.onBr;
}

// ------------------------------------------------------------ Mp7: live events
// Each one runs on a fixed cycle of the race clock (the same in every run, so
// the ghost and the tests stay valid). Times in seconds into the cycle:
//   train:    0-3 the gates come down and blink, 3-9 the train crosses, up at 10
//   bridge:   0-3 warning, 3-6 the leaves rise, 6-16 up, 16-19 down again
//   crane:    0-2 the container comes down over a lane, 2-8 there, 8-10 up
//   blackout: 0-1.2 flicker, out until 12, flicker back on by 13
static const float TRAIN_HALF = 52.0f;   // loco + 3 cars, 26 px each
static float wrapS(float d, float L) {
  while (d > L * 0.5f) d -= L;
  while (d < -L * 0.5f) d += L;
  return d;
}

float Game::liveT(int k) const {
  const Track::LiveInst& L = track.live[k];
  float t = lightClock - L.start;
  if (t < 0) return -1;
  return fmodf(t, (float)L.period);
}

float Game::trainPos(int k) const {
  float t = liveT(k), X0 = 170 + TRAIN_HALF;
  if (t < 3 || t >= 9) return -1e4f;
  return -X0 + (t - 3) / 6.0f * 2 * X0;
}

float Game::bridgeAngle(int k) const {
  float t = liveT(k);
  if (t < 3 || t >= 19) return 0;
  if (t < 6) return 0.9f * (t - 3) / 3;
  if (t < 16) return 0.9f;
  return 0.9f * (19 - t) / 3;
}

bool Game::liveStopping(int k) const {
  float t = liveT(k);
  if (t < 0) return false;
  int kind = track.live[k].kind;
  return (kind == LIVE_TRAIN && t < 10) || (kind == LIVE_BRIDGE && t < 19);
}

bool Game::liveBlock(int k, float& from, float& to) const {
  const Track::LiveInst& L = track.live[k];
  const float s = track.sd[L.seg];
  if (L.kind == LIVE_TRAIN) {
    if (fabsf(trainPos(k)) > TRAIN_HALF + track.wallAt(L.seg) + 2) return false;
    from = s - 6; to = s + 6;
    return true;
  }
  if (L.kind == LIVE_BRIDGE) {
    if (bridgeAngle(k) < 0.02f) return false;
    from = track.sd[(L.seg - 3 + track.n) % track.n]; to = track.sd[(L.seg + 3) % track.n];
    if (to < from) to += track.len;
    return true;
  }
  return false;
}

bool Game::craneDown(int k, int& side, float& y) const {
  float t = liveT(k);
  y = 40;
  side = 1;
  if (t < 0 || track.live[k].kind != LIVE_CRANE) return false;
  int cyc = (int)((lightClock - track.live[k].start) / track.live[k].period);
  side = (cyc & 1) ? -1 : 1;
  if (t < 2) y = 40 - 37 * t / 2;
  else if (t < 8) y = 3;
  else if (t < 10) y = 3 + 37 * (t - 8) / 2;
  return y < 9;
}

float Game::blackout() const {
  for (int k = 0; k < track.nlive; k++) {
    if (track.live[k].kind != LIVE_BLACKOUT) continue;
    float t = liveT(k);
    if (t < 0 || t >= 13) return 0;
    if (t < 1.2f) return fmodf(t * 7.0f, 1.0f) < 0.5f ? 1.0f : 0.0f;
    if (t < 12) return 1;
    return fmodf(t * 9.0f, 1.0f) < 0.6f ? 1.0f : 0.0f;
  }
  return 0;
}

bool Game::detourWanted() const {
  if (noDetour) return false;
  for (int k = 0; k < track.nlive; k++)
    if (track.live[k].kind == LIVE_BRIDGE && liveStopping(k)) return true;
  return false;
}

// a closed road ahead of the car (on the main road): distance to it
float Game::liveStopAhead(const Car& c) const {
  if (c.onBr) return -1;
  float best = -1;
  const float s = track.sd[c.seg];
  for (int k = 0; k < track.nlive; k++) {
    const Track::LiveInst& L = track.live[k];
    if ((L.kind != LIVE_TRAIN && L.kind != LIVE_BRIDGE) || !liveStopping(k)) continue;
    float at = track.sd[(L.seg - (L.kind == LIVE_BRIDGE ? 3 : 0) + track.n) % track.n] - 8;
    float d = wrapS(at - s, track.len);
    // the gates are only coming down and the train is still far: go! (the bonus)
    if (L.kind == LIVE_TRAIN && liveT(k) < 3 && c.speed > 40 && d / c.speed < 2.6f - liveT(k)) continue;
    if (d > -4 && d < 260 && (best < 0 || d < best)) best = d;
  }
  return best;
}

// closed road: back to the nearer side of it; the container: out of its lane
void Game::liveCollide(Car& c, bool player, float tt) {
  if (!track.nlive || c.onBr) return;
  const int n = track.n, j = (c.seg + 1) % n;
  const float segL = (j ? track.sd[j] : track.len) - track.sd[c.seg];
  const float s = track.sd[c.seg] + tt * segL;
  V2 tg = track.c[j] - track.c[c.seg];
  float tl = lenv(tg);
  if (tl < 1e-3f) return;
  tg = tg * (1.0f / tl);
  for (int k = 0; k < track.nlive; k++) {
    float from, to;
    float vn = 0;
    if (liveBlock(k, from, to)) {
      float mid = (from + to) * 0.5f, R = (to - from) * 0.5f + 7;
      float d = wrapS(s - mid, track.len);
      if (fabsf(d) >= R) continue;
      float sg = d < 0 ? -1.0f : 1.0f;
      c.pos += tg * (sg * R - d);
      float vt = dot(c.vel, tg);
      if (vt * sg < 0) { c.vel -= tg * (vt * 1.05f); vn = fabsf(vt); }  // a dead stop, no bounce
    } else if (track.live[k].kind == LIVE_CRANE) {
      int side;
      float y;
      if (!craneDown(k, side, y)) continue;
      float d = wrapS(s - track.sd[track.live[k].seg], track.len);
      if (fabsf(d) > 18) continue;
      float lim = -2.0f;  // the car's centre stays out of the lane (and 4 px of body)
      if (c.lat * side <= lim) continue;
      V2 nm = track.nrm[c.seg];
      c.pos -= nm * ((c.lat * side - lim) * side);
      c.lat = lim * side;
      float v = dot(c.vel, nm) * side;
      if (v > 0) { c.vel -= nm * (v * side * 1.3f); vn = v; }
    } else {
      continue;
    }
    c.speed = lenv(c.vel);
    if (player && vn > 45 && crashCooldown <= 0 && st == ST_RACE) {
      crashCooldown = 0.6f;
      emit(EV_CRASH);
      if (pendingScore > 0) { resetChain(); emit(EV_WIPE); }
      banner("BATEU!", COL_RED, 1.2f);
    }
  }
}
