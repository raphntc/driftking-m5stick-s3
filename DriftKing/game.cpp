// DriftKing - 2D top-down drift game core.
#include "game.h"
#include "engine.h"
#include "render3d.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

// ============================================================ helpers
static inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static inline float dot(const V2& a, const V2& b) { return a.x * b.x + a.y * b.y; }
static inline float len2(const V2& a) { return a.x * a.x + a.y * a.y; }
static inline float lenv(const V2& a) { return sqrtf(len2(a)); }
static inline float wrapAngle(float a) {
  while (a > (float)M_PI) a -= 2 * (float)M_PI;
  while (a < -(float)M_PI) a += 2 * (float)M_PI;
  return a;
}
static uint32_t rngState = 0x1234567;
static inline float frand() {  // 0..1
  rngState = rngState * 1664525u + 1013904223u;
  return (rngState >> 8) * (1.0f / 16777216.0f);
}
// the AI's mistakes draw from their own generator, reset at the start, so the
// effects (smoke, sparks) and the frames drawn never change how a race goes
static uint32_t aiRngState = 0x2468ace;
static inline float aiRand() {  // 0..1
  aiRngState = aiRngState * 1664525u + 1013904223u;
  return (aiRngState >> 8) * (1.0f / 16777216.0f);
}

#include "palette.h"

static const uint16_t MULT_COL[6] = {COL_WHITE, COL_WHITE, COL_CYAN, COL_GREEN, COL_YELLOW, COL_ORANGE};

// ============================================================ track
static V2 catmull(const V2& p0, const V2& p1, const V2& p2, const V2& p3, float t) {
  float t2 = t * t, t3 = t2 * t;
  return {0.5f * ((2 * p1.x) + (-p0.x + p2.x) * t + (2 * p0.x - 5 * p1.x + 4 * p2.x - p3.x) * t2 +
                  (-p0.x + 3 * p1.x - 3 * p2.x + p3.x) * t3),
          0.5f * ((2 * p1.y) + (-p0.y + p2.y) * t + (2 * p0.y - 5 * p1.y + 4 * p2.y - p3.y) * t2 +
                  (-p0.y + 3 * p1.y - 3 * p2.y + p3.y) * t3)};
}

// Racing line (MECANICAS 6.4, layer 1). An elastic band: every point is
// pulled towards the middle of its neighbours (that straightens the path and
// cuts to the inside of the curves) and kept inside the asphalt. Then the
// speed each point allows comes from the radius of the line (lateral
// acceleration limit) and is lowered backwards so a car can brake in time.
static const float LINE_ALAT = 330.0f;   // px/s^2 the tyres hold on the line
static const float LINE_BRAKE = 300.0f;  // px/s^2 of braking planned ahead
void Track::buildLine() {
  static float off[MAXP];
  for (int i = 0; i < n; i++) off[i] = 0;
  const int K = 4;
  for (int it = 0; it < 120; it++)
    for (int i = 0; i < n; i++) {
      int a = (i - K + n) % n, b = (i + K) % n;
      V2 pa = c[a] + nrm[a] * off[a], pb = c[b] + nrm[b] * off[b];
      V2 mid = (pa + pb) * 0.5f;
      V2 p = c[i] + nrm[i] * off[i];
      float lim = halfWAt(i) - 7.0f;
      if (lim < 2) lim = 2;
      off[i] = clampf(off[i] + dot(mid - p, nrm[i]) * 0.6f, -lim, lim);
    }
  static float v[MAXP];
  for (int i = 0; i < n; i++) {
    int a = (i - 3 + n) % n, b = (i + 3) % n;
    V2 pa = c[a] + nrm[a] * off[a], p = c[i] + nrm[i] * off[i], pb = c[b] + nrm[b] * off[b];
    // radius of the circle through 3 points: R = abc / (4 * area)
    float la = lenv(p - pa), lb = lenv(pb - p), lc = lenv(pb - pa);
    V2 u = p - pa, w = pb - pa;
    float area2 = fabsf(u.x * w.y - u.y * w.x);
    float R = area2 > 1e-3f ? la * lb * lc / (2 * area2) : 1e6f;
    v[i] = fminf(sqrtf(LINE_ALAT * R), 500.0f);
  }
  for (int pass = 0; pass < 2; pass++)  // braking: backwards, twice around the loop
    for (int k = n - 1; k >= 0; k--) {
      int i = k, j = (k + 1) % n;
      float ds = lenv(c[j] - c[i]);
      v[i] = fminf(v[i], sqrtf(v[j] * v[j] + 2 * LINE_BRAKE * ds));
    }
  for (int i = 0; i < n; i++) {
    lineOff[i] = (int8_t)clampf(off[i], -127, 127);
    lineV[i] = (uint8_t)clampf(v[i] * 0.5f, 0, 255);
  }
}

void Track::build(const TrackDef& def) {
  const float SPACING = 12.0f;
  const int16_t (*CTRL)[2] = def.ctrl;
  const int NCTRL = def.nctrl;
  halfW = def.halfW;
  curbW = def.curbW;
  wallOff = def.wallOff;
  n = 0;
  V2 last;
  bool first = true;
  float acc = 0;
  for (int i = 0; i < NCTRL && n < MAXP; i++) {
    V2 p0(CTRL[(i - 1 + NCTRL) % NCTRL][0], CTRL[(i - 1 + NCTRL) % NCTRL][1]);
    V2 p1(CTRL[i][0], CTRL[i][1]);
    V2 p2(CTRL[(i + 1) % NCTRL][0], CTRL[(i + 1) % NCTRL][1]);
    V2 p3(CTRL[(i + 2) % NCTRL][0], CTRL[(i + 2) % NCTRL][1]);
    // height and width ride on the same curve parameter (Mp3)
    auto ctl = [&](int k, int which) -> float {
      k = (k + NCTRL) % NCTRL;
      if (which == 0) return def.height ? def.height[k] : 0.0f;
      return def.width ? def.width[k] / 100.0f : 1.0f;
    };
    for (int k = 0; k < 64 && n < MAXP; k++) {
      float t = k / 64.0f;
      V2 p = catmull(p0, p1, p2, p3, t);
      V2 hw = catmull(V2(ctl(i - 1, 0), ctl(i - 1, 1)), V2(ctl(i, 0), ctl(i, 1)), V2(ctl(i + 1, 0), ctl(i + 1, 1)),
                      V2(ctl(i + 2, 0), ctl(i + 2, 1)), t);
      bool take = first;
      if (!first) {
        acc += lenv(p - last);
        if (acc >= SPACING) { take = true; acc = 0; }
      }
      first = false;
      if (take) { h[n] = hw.x; ws[n] = hw.y; c[n++] = p; }
      last = p;
    }
  }
  // drop last point if too close to the first one (closing the loop)
  if (n > 2 && lenv(c[n - 1] - c[0]) < SPACING * 0.5f) n--;

  len = 0;
  minX = minY = 1e9f; maxX = maxY = -1e9f;
  for (int i = 0; i < n; i++) {
    V2 a = c[(i - 1 + n) % n], b = c[(i + 1) % n];
    V2 t = b - a;
    float l = lenv(t);
    if (l < 1e-3f) l = 1;
    t = t * (1.0f / l);
    nrm[i] = V2(t.y, -t.x);  // left-hand normal (y down)
    sd[i] = len;
    len += lenv(c[(i + 1) % n] - c[i]);
    if (c[i].x < minX) minX = c[i].x;
    if (c[i].y < minY) minY = c[i].y;
    if (c[i].x > maxX) maxX = c[i].x;
    if (c[i].y > maxY) maxY = c[i].y;
  }
  hilly = def.height != nullptr;
  gutter = def.gutter;
  for (int i = 0; i < n; i++) {
    V2 a = c[(i - 4 + n) % n], b = c[i], d = c[(i + 4) % n];
    V2 bd = (d - b) - (b - a);
    float k = dot(bd, nrm[i]);
    bend[i] = k > 2.0f ? 1 : (k < -2.0f ? -1 : 0);
    int pct = i * 100 / n;
    surf[i] = def.dirtTo > def.dirtFrom && pct >= def.dirtFrom && pct < def.dirtTo ? 1 : 0;
  }
  buildLine();
  nhair = 0;
  for (int k = 0; k < def.nhairpins && k < 12; k++) {
    hairpins[nhair].seg = (int16_t)(def.hairpins[k].at * n / 1000 % n);
    hairpins[nhair].def = &def.hairpins[k];
    nhair++;
  }
  buildBranch(def);
  // ---- scenery from the rules: one object every N points, beyond the
  // barrier, never closer than the barrier to any part of the track
  nprops = 0;
  for (int r = 0; r < def.nprops; r++) {
    const PropRule& R = def.props[r];
    if (!R.every) continue;
    for (int i = 0; i < n && nprops < MAXPROPS; i++) {
      if ((i + R.phase) % R.every) continue;
      for (int sd = 1; sd >= -1; sd -= 2) {
        if (R.side && R.side != sd) continue;
        if (nprops >= MAXPROPS) break;
        uint32_t h = (uint32_t)(i * 2654435761u) ^ (uint32_t)(r * 40503u + (sd > 0 ? 7 : 0));
        h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
        float off = wallAt(i) + R.off + (R.jitter ? (float)(h % (R.jitter + 1)) : 0.0f);
        V2 p = c[i] + nrm[i] * (off * sd);
        bool clear = true;
        for (int k = 0; k < n; k += 3)  // keep away from every part of the road
          if (len2(c[k] - p) < (wallAt(k) + 8) * (wallAt(k) + 8)) { clear = false; break; }
        if (bn) {  // nor on the shortcut
          float bl, bt;
          bool in;
          brNearest(p, bl, bt, in);
          if (fabsf(bl) < bWall + 14) clear = false;
        }
        if (!clear) continue;
        PropInst& P = props[nprops++];
        V2 tg = c[(i + 1) % n] - c[i];
        float tl = lenv(tg);
        P.x = p.x; P.z = p.y;
        P.tx = tl > 0 ? tg.x / tl : 1; P.tz = tl > 0 ? tg.y / tl : 0;
        P.kind = R.kind;
        P.var = (uint8_t)(h >> 8);
        P.seg = (int16_t)i;
      }
    }
  }
  // ---- drift zones and clipping points (1/1000 of the lap -> points)
  nzones = 0;
  for (int k = 0; k < def.nzones && k < 4; k++) {
    zones[nzones].from = (int16_t)(def.zones[k].from * n / 1000);
    zones[nzones].to = (int16_t)(def.zones[k].to * n / 1000);
    zones[nzones].def = &def.zones[k];
    nzones++;
  }
  nclips = 0;
  for (int k = 0; k < def.nclips && k < 8; k++) {
    int i = def.clips[k].at * n / 1000 % n;
    // inside of the curve: where the road bends to (second difference)
    V2 a = c[(i - 5 + n) % n], b = c[i], d = c[(i + 5) % n];
    V2 bend = (d - b) - (b - a);
    int8_t side = dot(bend, nrm[i]) > 0 ? 1 : -1;
    ClipInst& C = clips[nclips++];
    C.seg = (int16_t)i;
    C.side = side;
    V2 p = c[i] + nrm[i] * ((halfWAt(i) + curbW + 3) * side);
    C.x = p.x; C.z = p.y;
  }
}

int Track::nearest(const V2& p, int hint, float& latOut, float& tOut, int window) const {
  float best = 1e18f;
  int bi = hint;
  float bt = 0;
  for (int k = -window; k <= window; k++) {
    int i = ((hint + k) % n + n) % n;
    const V2& a = c[i];
    const V2& b = c[(i + 1) % n];
    V2 ab = b - a;
    float l2 = len2(ab);
    float t = l2 > 0 ? clampf(dot(p - a, ab) / l2, 0, 1) : 0;
    V2 q = a + ab * t;
    float d = len2(p - q);
    if (d < best) { best = d; bi = i; bt = t; }
  }
  const V2& a = c[bi];
  const V2& b = c[(bi + 1) % n];
  V2 q = a + (b - a) * bt;
  V2 nm = nrm[bi] * (1 - bt) + nrm[(bi + 1) % n] * bt;
  latOut = dot(p - q, nm);
  tOut = bt;
  return bi;
}

// ============================================================ game
void Game::begin(uint32_t highScore) {
  hiScore = highScore;
  car3d::paintOf(CAR_MODELS[carIdx], paint);
  setMode(0);
  st = ST_TITLE;
  makeDaily(0);  // Mp9: a Pista do Dia before the phone tells the date
  setTrack(0);
}

bool Game::setTrack(int idx) {
  if (idx < 0 || idx >= NUM_TRACKS) return false;
  trackIdx = idx;
  trackDef = &TRACKS[idx];
  track.build(*trackDef);
  buildAmbient();
  resetCar();
  cam = car.pos;
  camYaw = car.heading;
  skidCount = 0;
  return true;
}

// ------------------------------------------------------------ ambient (Mp5)
void Game::setAmbient(int tod, int weather) {
  todSel = (uint8_t)(tod < 0 || tod > 3 ? 0 : tod);
  weatherSel = (uint8_t)(weather < 0 || weather > 3 ? 0 : weather);
  if (trackDef) buildAmbient();
}

void Game::buildAmbient() {
  const Theme& b = *trackDef->theme;
  live = b;
  gripMul = weatherSel == 1 ? 0.75f : weatherSel == 3 ? 0.55f : 1.0f;
  gripMul *= trackDef->grip / 100.0f;  // ice
  auto mix = [](TCol a, TCol c, float k) { return TCol{a.r + (c.r - a.r) * k, a.g + (c.g - a.g) * k, a.b + (c.b - a.b) * k}; };
  auto mul = [](TCol a, TCol k) {
    auto cl = [](float v) { return v > 255 ? 255.0f : v; };
    return TCol{cl(a.r * k.r), cl(a.g * k.g), cl(a.b * k.b)};
  };
  int light = todSel ? todSel - 1 : b.light;
  if (todSel && light != b.light) {
    // sky from the hour's palette, the rest of the colours re-lit
    struct Sky { TCol top, mid, low, sunO, sunI, fog, cloud, tint; };
    static const Sky SK[3] = {
      {{60, 120, 210}, {130, 180, 235}, {220, 230, 240}, {255, 244, 200}, {255, 255, 240}, {190, 210, 230}, {250, 250, 252}, {1, 1, 1}},
      {{40, 30, 90}, {200, 90, 100}, {255, 170, 90}, {255, 120, 60}, {255, 220, 140}, {200, 120, 110}, {255, 170, 150}, {0.95f, 0.78f, 0.7f}},
      {{4, 6, 20}, {14, 20, 46}, {36, 44, 76}, {190, 200, 225}, {240, 240, 232}, {16, 20, 38}, {50, 56, 80}, {0.38f, 0.42f, 0.6f}},
    };
    const Sky& to = SK[light];
    const TCol from = SK[b.light].tint;
    TCol k{to.tint.r / from.r, to.tint.g / from.g, to.tint.b / from.b};
    if (b.sky != SKY_NEON) {
      live.skyTop = to.top; live.skyMid = to.mid; live.skyLow = to.low;
      live.sunOuter = to.sunO; live.sunInner = to.sunI;
    }
    live.fog = to.fog; live.cloud = to.cloud;
    live.stars = light == 2;
    if (light == 0 && live.clouds < 4) live.clouds = 4;
    for (TCol* t : {&live.mountains, &live.city, &live.grassA, &live.grassB, &live.asphA, &live.asphB, &live.line,
                    &live.curbA, &live.curbB, &live.wallA, &live.wallB, &live.pole})
      *t = mul(*t, k);
    if (b.sky != SKY_NEON) live.extra = mul(live.extra, k);
    live.light = (uint8_t)light;
  }
  if (weatherSel == 1) {  // rain: grey sky, low clouds, dark wet asphalt, shorter view
    for (TCol* t : {&live.skyTop, &live.skyMid, &live.skyLow, &live.fog, &live.cloud}) {
      float g = (t->r + t->g + t->b) / 3 * 0.8f;
      *t = mix(*t, TCol{g, g, g * 1.05f}, 0.6f);
    }
    live.clouds = 10;
    live.asphA = mul(live.asphA, TCol{0.78f, 0.8f, 0.86f});
    live.asphB = mul(live.asphB, TCol{0.78f, 0.8f, 0.86f});
    live.fogStart *= 0.6f; live.fogEnd *= 0.75f;
  } else if (weatherSel == 2) {  // fog: a milky wall close to the car
    TCol f = live.light == 2 ? TCol{40, 44, 56} : mix(live.skyLow, TCol{200, 204, 210}, 0.6f);
    live.fog = f;
    live.skyLow = f; live.skyMid = mix(live.skyMid, f, 0.7f); live.skyTop = mix(live.skyTop, f, 0.4f);
    live.mountains = mix(live.mountains, f, 0.8f); live.city = mix(live.city, f, 0.6f);
    live.fogStart = 20; live.fogEnd = 170;
    live.clouds = 0;
  } else if (weatherSel == 3) {  // snow (M6): white ground, pale sky, snow on the road edges
    float lum = (live.skyLow.r + live.skyLow.g + live.skyLow.b) / (3 * 200.0f);
    float k = live.light == 2 ? 0.42f : (lum < 0.5f ? 0.5f : (lum > 1.1f ? 1.1f : lum));
    TCol snow{232 * k, 238 * k, 250 * k};
    for (TCol* t : {&live.skyTop, &live.skyMid, &live.skyLow, &live.fog, &live.cloud}) {
      float g = (t->r + t->g + t->b) / 3 * 0.9f;
      *t = mix(*t, TCol{g, g, g * 1.08f}, 0.55f);
    }
    live.grassA = mix(live.grassA, snow, 0.85f);
    live.grassB = mix(live.grassB, TCol{snow.r * 0.92f, snow.g * 0.94f, snow.b}, 0.85f);
    live.mountains = mix(live.mountains, snow, 0.55f);
    live.city = mix(live.city, snow, 0.2f);
    live.asphA = mix(live.asphA, snow, 0.22f);
    live.asphB = mix(live.asphB, snow, 0.3f);
    live.curbA = mix(live.curbA, snow, 0.35f);
    live.clouds = 8;
    live.fogStart *= 0.7f; live.fogEnd *= 0.8f;
  }
  // dirt (F7) lit like the asphalt of the map
  {
    float l = (live.asphA.r + live.asphA.g + live.asphA.b) / (3 * 92.0f);
    l = l < 0.3f ? 0.3f : (l > 1.3f ? 1.3f : l);
    dirtA = TCol{150 * l, 112 * l, 70 * l};
    dirtB = TCol{136 * l, 100 * l, 62 * l};
    if (weatherSel == 1) { dirtA = mix(dirtA, TCol{60, 48, 36}, 0.4f); dirtB = mix(dirtB, TCol{56, 44, 32}, 0.4f); }
  }
}

bool Game::setCar(int idx) {
  if (idx < 0 || idx >= NUM_CAR_MODELS) return false;
  carIdx = idx;
  car3d::paintOf(CAR_MODELS[idx], paint);  // the signature paint; the phone may change it
  paintSet = false;
  car.model = (uint8_t)idx;
  return true;
}

bool Game::setMode(int idx) {
  if (idx < 0 || idx >= NUM_MODES) return false;
  modeIdx = idx;
  modeDef = &MODES[idx];
  duelKind = modeDef->duel;
  if (!modeHasTrack(idx, trackIdx)) setTrack(firstTrackOf(idx));  // each mode has its maps
  return true;
}

void Game::resetCar() {
  int i = 2;
  car = Car();
  car.pos = track.c[i];
  V2 d = track.c[i + 1] - track.c[i];
  car.heading = atan2f(d.y, d.x);
  car.vel = V2(0, 0);
  car.seg = i;
  car.color = COL_CAR;
  car.model = (uint8_t)carIdx;
  nbots = 0;
  hits = 0;
  skidCount = skidHead = 0;
  for (int k = 0; k < MAX_SMOKE; k++) smoke[k].life = 0;
  for (int k = 0; k < MAX_SPARK; k++) sparks[k].life = 0;
}

void Game::start() {
  if (topPending >= 0) enterInitials("DK ");
  resetCar();
  spawnBots(duelKind ? 1 : (modeDef->race ? (soloRaceOn ? 0 : aiCount) : driftRivals));
  if (duelKind) {  // the rival leads the first heat: you see his line first
    heatNo = heatsDone = duelWin = 0;
    oneMore = false;
    duelLead = false;
    heatPause = 0;
    duelPlace();
  }
  cam = car.pos;
  camYaw = car.heading;
  camSway = 0;
  lookBack = false;
  resetChain();
  totalScore = 0;
  breakShow = 0;
  chainTime = calmTime = driftTime = 0;
  lapNo = 1;
  raceTime = lapStart = bestLap = lastLap = 0;
  halfway = false;
  gotNewHigh = false;
  cdTime = 3.0f;
  lastCdShown = 4;
  bannerT = 0;
  zoneActive = -1;
  zoneDone = clipDone = clipMiss = 0;
  hairDone = 0;
  hairActive = -1;
  memset(medalsBest, 0, sizeof(medalsBest));
  memset(zoneStarsBest, 0, sizeof(zoneStarsBest));
  zonesHit = clipsHit = zoneLastStars = initsSeen = 0;
  runSt = RunStats();
  lapGrass = false;
  trafficStart();
  aiRngState = 0x2468aceu ^ (uint32_t)(trackIdx * 7919 + modeIdx * 104729);
  rngState = 0x1234567u;  // the effects too: the same run draws the same smoke
  crashCooldown = gutterCool = 0;
  smokeAcc = sprayAcc = 0;
  lightClock = 0;
  brWas = false;
  lastLive = 0;
  recN = 0;
  recT = 0;
  soloStars = -1;
  ghostOn = false;
  ghostSeg = 2;
  rpReset();
  wipeT = 0.45f;
  popT = multPunch = 0;
  multSeen = multiplier;
  st = ST_COUNTDOWN;
}

void Game::pause(bool p) {
  if (p && (st == ST_RACE || st == ST_COUNTDOWN)) st = ST_PAUSED;
  else if (!p && st == ST_PAUSED) { st = ST_COUNTDOWN; cdTime = 3.0f; lastCdShown = 4; }
}

bool Game::enterInitials(const char* ini) {
  if (topPending < 0) return false;
  top.insert(totalScore, ini);
  topPending = -1;
  topChanged = true;
  return true;
}

void Game::toTitle() {
  if (topPending >= 0) enterInitials("DK ");
  attract = 0;
  attractT = 0;
  resetCar();
  pendingScore = 0;
  bannerT = 0;
  if (rpOn) replayStop();
  wipeT = 0.45f;
  popT = 0;
  st = ST_TITLE;
}

int Game::speedKmh() const { return (int)(car.speed * 0.94f + 0.5f); }

void Game::engineInput(EngineIn& e) const {
  int ang;
  hudGauges(e.gear, e.rpm, ang);
  e.throttle = thrNow;
  e.slipDeg = car.slip * 57.3f;
  e.speed = car.speed;
  e.drifting = car.drifting;
  e.onRoad = !car.onGrass && !car.onDirt;
  e.boost = car.boost;
  e.running = st != ST_TITLE;
}

void Game::hudGauges(int& gear, int& rpm, int& angDeg) const {
  static const float TOP[5] = {0.24f, 0.42f, 0.60f, 0.80f, 1.0f};
  const float maxv = phys2.maxv * specOf(car).vmax;
  float f = maxv > 1 ? car.speed / maxv : 0;
  float fwd = car.vel.x * cosf(car.heading) + car.vel.y * sinf(car.heading);
  if (car.speed < 4 || fwd < -2) {
    gear = 0;
    rpm = 900 + (int)(fminf(car.speed / 40.0f, 1.0f) * 3000);
  } else {
    int g = 0;
    while (g < 4 && f > TOP[g]) g++;
    float lo = g ? TOP[g - 1] : 0, x = fminf(1.0f, (f - lo) / (TOP[g] - lo));
    gear = g + 1;
    rpm = (int)((g ? 4600 : 1100) + x * (g ? 3200 : 6700));
    if (car.drifting) rpm += 700;  // wheelspin
    if (rpm > 8400) rpm = 8400;
  }
  angDeg = 0;
  if (car.speed > 15) {
    float va = atan2f(car.vel.y, car.vel.x), d = car.heading - va;
    while (d > 3.14159265f) d -= 6.2831853f;
    while (d < -3.14159265f) d += 6.2831853f;
    angDeg = (int)lroundf(d * 57.29578f);
  }
}

void Game::banner(const char* txt, uint16_t col, float t) {
  strncpy(bannerTxt, txt, sizeof(bannerTxt) - 1);
  bannerTxt[sizeof(bannerTxt) - 1] = 0;
  bannerCol = col;
  bannerT = t;
  bannerDur = t > 0.05f ? t : 0.05f;
}

// ------------------------------------------------------------ physics
float Game::groundAt(const V2& p, int seg) const {
  if (!track.hilly) return 0;
  int j = (seg + 1) % track.n;
  V2 d = track.c[j] - track.c[seg];
  float l2 = len2(d);
  float t = l2 > 0 ? clampf(dot(p - track.c[seg], d) / l2, 0, 1) : 0;
  return track.heightAt(seg, t);
}

// off the road: past the curb (a touge gutter counts as road)
bool Game::offRoad(const Car& c) const {
  if (c.onBr) return fabsf(c.blat) > track.bHalf + track.curbW * 0.6f;
  return fabsf(c.lat) > track.halfWAt(c.seg) + track.curbW * (track.gutter ? 1.1f : 0.6f);
}

// Mp3 slope and Mp3b gutter, applied around both physics models
void Game::physics(Car& c, const Input& in, float dt, bool player) {
  if (track.hilly && !noWalls) {
    // gravity along the road: 1 m = 3.84 units, g = 9.8 m/s^2
    int i = c.seg, j = (c.seg + 1) % track.n;
    V2 d = track.c[j] - track.c[i];
    float l = lenv(d);
    if (l > 1e-3f) {
      float grad = (track.h[j] - track.h[i]) / l;
      c.vel -= d * (37.6f * grad / l * dt);
    }
  }
  physicsModel(c, in, dt, player);
  c.inGutter = false;
  if (track.gutter && !noWalls) {
    int b = track.bend[c.seg];
    float hw = track.halfWAt(c.seg);
    float a = c.lat * b;  // > 0 on the inside of the curve
    if (b != 0 && a > hw - 3 && a < hw + track.curbW + 3) {
      // the inside wheels drop into the gutter: it holds the car in the
      // curve (less sideways slide) and shakes the body
      c.inGutter = true;
      float ch = cosf(c.heading), sh = sinf(c.heading);
      V2 Rt(-sh, ch);
      float lat = dot(c.vel, Rt);
      c.vel -= Rt * (lat * clampf(3.0f * dt, 0, 1));
      c.speed = lenv(c.vel);
    }
  }
}

void Game::physicsModel(Car& c, const Input& in, float dt, bool player) {
  if (physModel == 1) { physics2(c, in, dt, player); return; }
  const CarSpec& S = specOf(c);
  const float MAXV = 215.0f * S.vmax * (c.boost ? 1.15f : 1.0f);   // px/s  (~200 km/h)
  const float ACC = 210.0f * S.power * (c.boost ? 1.3f : 1.0f);
  const float BRK = 420.0f;
  const float REV_MAX = 60.0f;

  // surface under the car
  float tt;
  c.seg = track.nearest(c.pos, c.seg, c.lat, tt);
  c.onGrass = offRoad(c);

  // ---- steering (rotates heading, velocity stays in world frame)
  float ch = cosf(c.heading), sh = sinf(c.heading);
  float fwd0 = c.vel.x * ch + c.vel.y * sh;
  float sp = fabsf(fwd0);
  float auth = clampf(sp / 50.0f, 0, 1) * (1.0f - 0.30f * clampf((sp - 120.0f) / 100.0f, 0, 1));
  float yaw = in.steer * 3.0f * S.steer * auth * (fwd0 >= 0 ? 1.0f : -1.0f);
  if (c.drifting) yaw *= 1.2f;
  c.heading = wrapAngle(c.heading + yaw * dt);
  c.steerVis += (in.steer - c.steerVis) * clampf(12 * dt, 0, 1);

  // ---- decompose velocity in the (new) car frame
  ch = cosf(c.heading); sh = sinf(c.heading);
  V2 Fw(ch, sh), Rt(-sh, ch);
  float fwd = dot(c.vel, Fw);
  float lat = dot(c.vel, Rt);

  // ---- longitudinal forces
  float grassMul = c.onGrass ? (trackDef->sandOff ? 0.75f : 0.55f) : 1.0f;  // sand drags less than grass
  if (in.throttle > 0) {
    if (fwd < 0) fwd += BRK * 0.6f * in.throttle * dt;  // throttle while reversing brakes
    else fwd += in.throttle * ACC * (1.0f - clampf(fwd / (MAXV * grassMul), 0, 1.2f)) * dt;
  }
  if (in.brake > 0) {
    if (fwd > 8) fwd = fmaxf(0, fwd - BRK * in.brake * dt);
    else fwd = fmaxf(-REV_MAX, fwd - ACC * 0.5f * in.brake * dt);
  }
  if (in.handbrake) {
    float d = 110.0f * dt;
    fwd = fabsf(fwd) < d ? 0 : fwd - (fwd > 0 ? d : -d);
  }
  fwd -= fwd * (c.onGrass ? 1.4f : 0.22f) * dt;  // rolling resistance / grass

  // ---- lateral grip
  float slipNow = atan2f(fabsf(lat), fmaxf(fabsf(fwd), 1.0f));
  float grip;
  if (in.handbrake && fabsf(fwd) > 25) grip = 0.9f;
  else if (c.drifting) {
    // acelerador analogico: mais pe = menos aderencia traseira = mais angulo
    float t = clampf((in.throttle - 0.15f) / 0.5f, 0, 1);
    grip = (3.0f - 1.4f * t * S.drift + (fabsf(in.steer) < 0.1f ? 0.8f : 0)) * S.grip;
  }
  else grip = 9.0f * S.grip;
  if (slipNow > 1.2f) grip = fmaxf(grip, 5.0f);  // spinning: tyres scrub hard
  if (c.onGrass) grip *= 0.7f;
  grip *= gripMul;  // wet road
  float newLat = lat * expf(-grip * dt);
  // energy lost to sideways scrubbing
  fwd -= (fwd > 0 ? 1 : -1) * fabsf(lat - newLat) * 0.12f;
  lat = newLat;

  c.vel = Fw * fwd + Rt * lat;
  c.speed = lenv(c.vel);
  c.slip = atan2f(fabsf(lat), fmaxf(fabsf(fwd), 1.0f));

  // ---- drift state machine
  if (!c.drifting) {
    if (c.speed > 45 && fwd > 0 && (in.handbrake || c.slip > 0.22f)) c.drifting = true;
  } else {
    if (c.slip < 0.09f || c.speed < 25) c.drifting = false;
  }

  // ---- integrate
  c.pos += c.vel * dt;
  wallsAndFx(c, in, dt, player);
}

// Barriers, skid marks and smoke (shared by both physics models).
void Game::wallsAndFx(Car& c, const Input& in, float dt, bool player) {
  float tt;
  const float ch = cosf(c.heading), sh = sinf(c.heading);
  const V2 Fw(ch, sh), Rt(-sh, ch);
  // ---- barriers
  if (noWalls) return;
  c.seg = track.nearest(c.pos, c.seg, c.lat, tt);
  float limit = track.wallAt(c.seg) - 5.0f;
  float latW = c.lat;
  V2 nm = track.nrm[c.seg] * (1 - tt) + track.nrm[(c.seg + 1) % track.n] * tt;
  c.onBr = false;
  if (track.bn) {  // Mp6: the shortcut is road too
    float bt;
    bool in;
    c.bseg = track.brNearest(c.pos, c.blat, bt, in);
    const float blim = track.bWall - 5.0f;
    const bool inMain = fabsf(c.lat) <= limit, inBr = in && fabsf(c.blat) <= blim;
    if (inBr && fabsf(c.lat) > track.halfWAt(c.seg) + track.curbW) {
      // off the main asphalt: the lap point slides along the part skipped
      c.onBr = true;
      int span = (track.bTo - track.bFrom + track.n) % track.n;
      float frac = (c.bseg + bt) / (float)(track.bn - 1);
      c.seg = (track.bFrom + (int)(span * frac)) % track.n;
    }
    if (inMain || inBr) goto fx;
    // outside both: back into the closer one
    if (in && fabsf(c.blat) - blim < fabsf(c.lat) - limit) {
      limit = blim;
      latW = c.blat;
      nm = track.bnrm[c.bseg] * (1 - bt) + track.bnrm[c.bseg + 1] * bt;
    }
  }
  if (fabsf(latW) > limit) {
    c.yawRate *= 0.5f;
    float s = latW > 0 ? 1.0f : -1.0f;
    c.pos -= nm * ((fabsf(latW) - limit) * s);
    float vn = dot(c.vel, nm);
    if (player && c.speed > 40) spawnSparks(c.pos + nm * (s * 4.0f), c.vel, fabsf(vn) > 45 ? 8 : 1);
    if (vn * s > 0) {
      c.vel -= nm * (vn * 1.35f);
      c.vel = c.vel * 0.80f;
      if (player && fabsf(vn) > 45 && crashCooldown <= 0) {
        crashCooldown = 0.6f;
        emit(EV_CRASH);
        if (pendingScore > 0) {
          resetChain();
          emit(EV_WIPE);
          banner("BATEU!", COL_RED, 1.2f);
        }
      }
    }
    if (latW == c.lat) c.lat = s * limit;
    c.speed = lenv(c.vel);
  }

fx:
  liveCollide(c, player, tt);  // Mp7: the train, the bridge, the container
  // ---- fx (bots leave no skid marks: the pool and the drawing are the player's)
  if (&c == &car) addSkid(c);
  // tyre smoke on asphalt, dust on grass (G4)
  bool dust = (c.onGrass || (c.onDirt && (c.drifting || in.handbrake))) && c.speed > 40;  // grass, dirt (F7)
  const float fxRate = &c == &car ? 1.0f : 0.35f;  // bots: lighter fx (the smoke pool is shared)
  if (((c.drifting || (in.handbrake && c.speed > 40)) && !c.onGrass) || dust) {
    // the smoke comes from the two rear tyres, thicker with more angle and
    // more throttle (a slow slide only whispers, a full lock pours out)
    float ang = clampf(c.slip / 0.6f, 0, 1);
    float thick = dust ? 1.0f : (0.45f + 1.3f * ang) * (0.6f + 0.6f * in.throttle);
    smokeAcc += fxRate * dt * thick * (dust ? 8.0f + c.speed * 0.06f : 14.0f + c.speed * 0.12f);
    while (smokeAcc > 1) {
      smokeAcc -= 1;
      float side = (smokeHead & 1) ? 1.0f : -1.0f;  // left, right, left...
      V2 rr = c.pos - Fw * 6.5f + Rt * (side * 4.5f + (frand() - 0.5f) * 2.0f);
      // thrown out of the tyre: behind the car and out to its side
      spawnSmoke(rr, c.vel * 0.12f + Rt * (side * 10.0f) - Fw * 6.0f, dust, dust ? 1.0f : 0.8f + 0.5f * ang);
      // combo x5: the smoke takes the colour of the car's vinyl, like the
      // coloured smoke of a drift show (GRAFICOS.md)
      if (!dust && &c == &car && multiplier >= 4.99f) smoke[(smokeHead + MAX_SMOKE - 1) % MAX_SMOKE].dirt = 3;
    }
  }
  // rain: a mist of spray behind the rear wheels
  if (weatherSel == 1 && !c.onGrass && c.speed > 50) {
    sprayAcc += fxRate * dt * c.speed * 0.03f;
    while (sprayAcc > 1) {
      sprayAcc -= 1;
      V2 rr = c.pos - Fw * 7.0f + Rt * ((frand() - 0.5f) * 9.0f);
      spawnSmoke(rr, c.vel * 0.35f, false);
      smoke[(smokeHead + MAX_SMOKE - 1) % MAX_SMOKE].dirt = 2;
      smoke[(smokeHead + MAX_SMOKE - 1) % MAX_SMOKE].fade = 1.6f;
    }
  }
}

// ------------------------------------------------------------ physics 2.0
// Hybrid arcade model (MECANICAS.md F1/F2/F3/F5), built on the classic one:
//  - yaw has inertia: the front tyres pull the yaw rate towards what the
//    steering asks for, instead of turning the car instantly;
//  - the rear grip follows a tyre curve of the slip angle (strong until the
//    peak, then falls), so the car slides into and out of a drift smoothly;
//  - a sliding rear pushes the car to rotate more (over-steer): without
//    counter-steer it spins, with counter-steer the angle is held;
//  - throttle eats rear grip (power over / wheelspin = angle control),
//    lifting or braking moves weight forward and lightens the rear;
//  - assists add automatic counter-steer and limit the angle.
Phys2Params phys2;

namespace {
// rear grip factor for a slip angle (1 = full grip)
inline float rearCurve(float slip) {
  const Phys2Params& P = phys2;
  if (slip <= P.peak) return 1.0f;
  float t = clampf((slip - P.peak) / (P.fallEnd - P.peak), 0, 1);
  return 1.0f - (1.0f - P.tail) * t * t * (3 - 2 * t);
}
}  // namespace

void Game::physics2(Car& c, const Input& in, float dt, bool player) {
  const Phys2Params& P = phys2;
  const CarSpec& S = specOf(c);  // K5: each car drives differently
  const float nb = c.boost ? 1.0f : 0.0f;  // nitro (6.1)
  const float MAXV = P.maxv * S.vmax * (1 + 0.15f * nb), ACC = P.acc * S.power * (1 + 0.3f * nb), BRK = 420.0f, REV_MAX = 60.0f;

  float tt;
  if (!noWalls) {
    c.seg = track.nearest(c.pos, c.seg, c.lat, tt);
    c.onGrass = offRoad(c);
  }
  const float astK[3] = {0.0f, 0.55f, 1.0f};
  const float ast = astK[assistLvl > 2 ? 2 : assistLvl];
  c.onDirt = !noWalls && track.surf[c.seg];

  // ---- M6: what the driver did just before a drift (F4) and the clutch
  // kick (F3): lift and stab the throttle twice quickly
  c.riseAgo += dt; c.hbAgo += dt; c.flickAgo += dt; c.brakeAgo += dt;
  if (in.handbrake) c.hbAgo = 0;
  if (in.brake > 0.3f) c.brakeAgo = 0;
  {
    int8_t ss = in.steer > 0.4f ? 1 : (in.steer < -0.4f ? -1 : 0);
    if (ss && ss != c.steerSign) { if (c.steerSign) c.flickAgo = 0; c.steerSign = ss; }
  }
  if (in.throttle >= 0.8f && c.lastThr < 0.5f) {
    if (c.riseAgo < 0.45f && c.speed > 40 && !c.drifting) c.kickT = 0.3f;
    c.riseAgo = 0;
  }
  c.lastThr = in.throttle;
  if (c.kickT > 0) c.kickT -= dt;

  // ---- car frame
  float ch = cosf(c.heading), sh = sinf(c.heading);
  V2 Fw(ch, sh), Rt(-sh, ch);
  float fwd = dot(c.vel, Fw), lat = dot(c.vel, Rt);
  float sp = fabsf(fwd);
  float beta = atan2f(lat, fmaxf(sp, 1.0f));  // signed body slip (<0: velocity to the left of the nose)

  // ---- yaw: front tyres pull the yaw rate towards the steering request
  float auth = clampf(sp / 50.0f, 0, 1) * (1.0f - 0.30f * clampf((sp - 120.0f) / 100.0f, 0, 1));
  float steer = in.steer;
  if (c.drifting && ast > 0 && fwd > 0) steer = clampf(steer + ast * beta * 1.6f, -1, 1);  // auto counter-steer
  float want = steer * P.yawMax * S.steer * auth * (fwd >= 0 ? 1.0f : -1.0f);
  if (c.drifting) want *= 1.2f;
  float yawAcc = (want - c.yawRate) * P.frontResp * (c.onGrass ? 0.6f : 1.0f);
  // a sliding rear rotates the car further (over-steer), more with power
  float slipAbs = fabsf(beta);
  if (fwd > 20 && slipAbs > 0.05f) {
    float power = P.overBase + in.throttle;
    yawAcc += -beta * P.over * S.drift * power * clampf(sp / 120.0f, 0, 1);
  }
  // stability assist: no more than ~55 degrees
  if (ast >= 1.0f && slipAbs > 0.95f) yawAcc += -beta * 18.0f;
  if (c.kickT > 0 && fwd > 30) yawAcc += in.steer * 5.0f;  // the clutch kick throws the tail out
  c.yawRate += yawAcc * dt;
  c.heading = wrapAngle(c.heading + c.yawRate * dt);
  c.steerVis += (in.steer - c.steerVis) * clampf(12 * dt, 0, 1);

  // ---- velocity in the new car frame
  ch = cosf(c.heading); sh = sinf(c.heading);
  Fw = V2(ch, sh); Rt = V2(-sh, ch);
  fwd = dot(c.vel, Fw);
  lat = dot(c.vel, Rt);

  // ---- longitudinal forces (as the classic model)
  float grassMul = c.onGrass ? (trackDef->sandOff ? 0.75f : 0.55f) : 1.0f;  // sand drags less than grass
  float accel = 0;
  if (in.throttle > 0) {
    if (fwd < 0) accel += BRK * 0.6f * in.throttle;
    else accel += in.throttle * ACC * (1.0f - clampf(fwd / (MAXV * grassMul), 0, 1.2f));
  }
  if (in.brake > 0) {
    if (fwd > 8) accel -= BRK * in.brake;
    else if (fwd > -REV_MAX) accel -= ACC * 0.5f * in.brake;
  }
  float fwdOld = fwd;
  fwd += accel * dt;
  if (in.brake > 0 && fwdOld > 8 && fwd < 0) fwd = 0;
  if (in.handbrake) {
    float d = 110.0f * dt;
    fwd = fabsf(fwd) < d ? 0 : fwd - (fwd > 0 ? d : -d);
  }
  fwd -= fwd * (c.onGrass ? (trackDef->sandOff ? 0.7f : 1.4f) : (c.onDirt ? 0.28f : 0.22f)) * dt;
  // weight transfer: smoothed longitudinal acceleration (- = forward)
  c.ax += (accel - c.ax) * clampf(6 * dt, 0, 1);

  // ---- rear lateral grip from the tyre curve
  float slipNow = atan2f(fabsf(lat), fmaxf(fabsf(fwd), 1.0f));
  float grip = P.grip * S.grip * rearCurve(slipNow);
  if (c.drifting || slipNow > P.peak) grip *= 1.0f - fminf(P.spin * S.drift, 0.95f) * in.throttle;  // wheelspin
  float light = clampf(-c.ax / BRK, 0, 1);                                    // lift / brake
  grip *= 1.0f - P.wt * light;
  if (in.handbrake && fabsf(fwd) > 25) grip = fminf(grip, P.hbGrip);
  if (slipNow > 1.2f) grip = fmaxf(grip, 5.0f);  // spinning: tyres scrub hard
  if (c.onGrass) grip *= 0.7f;
  if (c.onDirt) grip *= 0.8f;    // F7: dirt slides, but keeps the combo
  if (c.kickT > 0) grip *= 0.3f; // clutch kick: the rear lets go
  grip *= gripMul;  // wet road, snow
  float newLat = lat * expf(-grip * dt);
  fwd -= (fwd > 0 ? 1 : -1) * fabsf(lat - newLat) * P.scrub;
  lat = newLat;
  // yaw damping when the tyres grip again (no endless rotation)
  if (!c.drifting) c.yawRate -= c.yawRate * clampf(grip * 0.15f * dt, 0, 1) * (fabsf(in.steer) < 0.05f ? 1.0f : 0.0f);

  c.vel = Fw * fwd + Rt * lat;
  c.speed = lenv(c.vel);
  c.slip = atan2f(fabsf(lat), fmaxf(fabsf(fwd), 1.0f));
  c.rearSlip = c.slip;

  // ---- drift state machine
  if (!c.drifting) {
    if (c.speed > 45 && fwd > 0 && (in.handbrake || c.slip > 0.22f)) {
      c.drifting = true;
      c.initKind = c.kickT > 0 ? 2 : c.hbAgo < 0.3f ? 1 : c.flickAgo < 0.6f ? 3 : c.brakeAgo < 0.4f ? 4
                 : (in.throttle > 0.8f && c.speed < 120) ? 5 : 0;
      c.initNew = true;
    }
  } else {
    if (c.slip < 0.09f || c.speed < 25) c.drifting = false;
  }

  c.pos += c.vel * dt;
  wallsAndFx(c, in, dt, player);
}

// ------------------------------------------------------------ other cars (1.2)
// The mode's bots start ahead of the player, each one a different model in
// its signature paint, and are driven by the autopilot.
void Game::spawnBots(int n) {
  nbots = 0;
  hits = 0;
  respawns = 0;
  playerPlace = 0;
  for (int k = 0; k <= MAX_BOTS; k++) rac[k] = Racer();
  if (n > MAX_BOTS) n = MAX_BOTS;
  const bool race = true;  // both modes: a 2-wide grid, rivals of a class close to the player's
  // race: rivals of a class close to the player's car, in a different order
  // each time (but the same for a given car and map)
  int pick[16], np = 0;
  {
    int pc = CAR_MODELS[carIdx].spec.cls;
    for (int d = 0; d <= 4 && np < 16; d++)
      for (int m = 1; m < NUM_CAR_MODELS && np < 16; m++)
        if (m != carIdx && abs((int)CAR_MODELS[m].spec.cls - pc) == d) pick[np++] = m;
  }
  if (lineup.n) n = lineup.n;  // career: the rivals are given
  int m = carIdx;
  for (int k = 0; k < n; k++) {
    if (lineup.n) m = lineup.model[k];
    else if (race && k < np) m = pick[k];
    else do { m = m % (NUM_CAR_MODELS - 1) + 1; } while (m == carIdx);  // models 1..N-1, not the player's
    Car& b = bots[nbots];
    b = Car();
    // trem: a line ahead of the player; race: a 2-wide grid, the player last
    int row = race ? 1 + k / 2 : k + 1;
    int i = (2 + (race ? 3 : 4) * row) % track.n;
    float side = (k & 1) ? -1.0f : 1.0f;
    b.pos = track.c[i] + track.nrm[i] * (side * track.halfWAt(i) * 0.35f);
    V2 d = track.c[(i + 1) % track.n] - track.c[i];
    b.heading = atan2f(d.y, d.x);
    b.seg = i;
    b.model = (uint8_t)m;
    car3d::paintOf(CAR_MODELS[m], botPaint[nbots]);
    // personality (6.4 layer 5): the level sets the base, each driver differs a little
    static const float PACE[3] = {0.68f, 0.75f, 0.84f}, MIST[3] = {0.30f, 0.15f, 0.06f}, AGGR[3] = {0.3f, 0.55f, 0.85f};
    AiDriver& A = ai[nbots];
    A = AiDriver();
    float jit = ((k * 37 + carIdx * 11 + trackIdx * 5) % 7 - 3) * 0.006f;
    A.pace = PACE[aiLevel] + jit;
#ifdef DK_HOST_SIM
    if (getenv("DKPACE")) A.pace = atof(getenv("DKPACE")) + jit;
#endif
    A.mistake = MIST[aiLevel];
    A.aggr = AGGR[aiLevel];
    static const float SKILL[3] = {0.8f, 0.95f, 1.1f}, THR[3] = {0.84f, 0.9f, 0.95f};
    A.driftSkill = SKILL[aiLevel];
    A.driftThr = THR[aiLevel];
    if (lineup.n) {
      botPaint[nbots] = lineup.paint[k];
      A.pace = lineup.pace[k];
      A.mistake = lineup.mistake[k];
      A.aggr = lineup.aggr[k];
      A.driftSkill = lineup.skill[k];
      A.driftThr = lineup.thr[k];
    }
    nbots++;
  }
}

// ------------------------------------------------------------ opponent AI
// MECANICAS 6.4, layers 1 (racing line), 2 (pursuit + speed control),
// 4 (traffic: pull out to overtake, keep off a car alongside), 5 (personality,
// errors at braking points) and 6 (balance without visible cheating: the gap
// to the player changes the chance of error and the pace a little, never the
// physics).
uint32_t Game::racerPoints(int idx) const {
  if (idx == 0) return totalScore + (uint32_t)pendingScore;
  return (uint32_t)(rac[idx].pts + rac[idx].pend * ai[idx - 1].driftSkill);
}

// drift rivals: the same points per metre, multiplier (+0.5 each 2 s) and
// banking after 1.2 s of calm as the player; off the road or a spin loses the
// chain. The level is how clean the AI links its drifts.
void Game::botScoring(int k, float dt) {
  const Car& b = bots[k];
  Racer& R = rac[k + 1];
  if (R.finish > 0) return;
  bool sd = b.drifting && b.speed > 50 && !b.onGrass && b.slip > 0.18f && b.slip < 1.4f;
  if (sd) {
    float deg = b.slip * 57.3f, kmh = b.speed * 0.94f, dist = b.speed * dt;
    R.pend += dist * pointsPerPx(deg, kmh) * R.mult;
    R.sidePx += dist * sinf(b.slip);
    R.maxDeg = fmaxf(R.maxDeg, deg);
    R.maxKmh = fmaxf(R.maxKmh, kmh);
    R.step += dt;
    if (R.step >= 2.0f) { R.step -= 2.0f; R.mult = fminf(5.0f, R.mult + 0.5f); }
    float lat = -b.vel.x * sinf(b.heading) + b.vel.y * cosf(b.heading);
    int8_t side = lat > 0 ? 1 : -1;
    if (R.side && side != R.side) { R.trans++; R.mult = fminf(5.0f, R.mult + 0.5f); }  // transition
    R.side = side;
    R.calm = 0;
  } else if (R.pend > 0) {
    R.calm += dt;
    R.step = 0;
    bool lost = b.onGrass || (b.slip >= 1.4f && b.speed > 20);
    if (lost || R.calm > 1.2f) {
      if (!lost) {  // banked: the same bonuses as the player's (P2)
        float bonus = R.sidePx * 0.5f + R.maxDeg * 3.5f + R.maxKmh * 1.1f + R.trans * 100.0f;
        R.pts += (R.pend + bonus * R.mult) * ai[k].driftSkill;
      }
      R.pend = 0; R.mult = 1; R.sidePx = R.maxDeg = R.maxKmh = 0; R.trans = 0; R.side = 0;
    }
  }
}

float Game::progressOf(int idx) const {
  const Racer& r = rac[idx];
  const Car& c = idx == 0 ? car : bots[idx - 1];
  if (r.finish > 0) return 1e6f - r.finish;  // finished: by time
  int lap = idx == 0 ? lapNo : r.lap;          // the player's laps are counted by the game
  return (lap - 1) * track.n + c.seg;
}

int Game::place() const {
  if (playerPlace) return playerPlace;
  if (!modeDef->race) {  // drift: by points
    uint32_t me = racerPoints(0);
    int p = 1;
    for (int k = 1; k <= nbots; k++) p += racerPoints(k) > me;
    return p;
  }
  float me = progressOf(0);
  int p = 1;
  for (int k = 1; k <= nbots; k++) p += progressOf(k) > me;
  return p;
}

int Game::order(int* idx) const {
  int n = nbots + 1;
  for (int i = 0; i < n; i++) idx[i] = i;
  const bool pts = !modeDef->race;
  for (int i = 1; i < n; i++)
    for (int j = i; j > 0 && (pts ? racerPoints(idx[j]) > racerPoints(idx[j - 1]) : progressOf(idx[j]) > progressOf(idx[j - 1])); j--) {
      int t = idx[j]; idx[j] = idx[j - 1]; idx[j - 1] = t;
    }
  if (playerPlace)  // the player's place is fixed when crossing the line
    for (int i = 0; i < n; i++)
      if (idx[i] == 0 && i != playerPlace - 1) {
        int t = idx[playerPlace - 1]; idx[playerPlace - 1] = 0; idx[i] = t;
      }
  return n;
}

void Game::racerLaps(int idx, const Car& c, int prevSeg) {
  Racer& r = rac[idx];
  if (r.finish > 0) return;
  int n = track.n;
  (void)n;
  if (crossLine(r.half, prevSeg, c.seg)) {
    r.half = false;
    if (r.lap >= laps()) r.finish = time;
    else r.lap++;
  }
}

// nitro (6.1): the bar fills with drift, the button burns it: +30% power
// for up to 3 s with a full bar
// demo / tests: the autopilot uses the nitro on the straights
void Game::autoNitro(Input& in) const {
  if (!modeDef->race || rac[0].nitro < 0.6f) return;
  int j = (car.seg + 10) % track.n;
  in.nitro = track.lineSpeed(j) > 380 && track.lineSpeed((car.seg + 4) % track.n) > 380 && car.rearSlip < 0.15f;
}

void Game::burnNitro(int idx, Car& c, const Input& in, float dt) {
  Racer& r = rac[idx];
  c.boost = false;
  if (!modeDef->race || st != ST_RACE || duelKind) return;
  if (in.nitro && r.nitro > 0.02f) {
    if (idx == 0 && !r.burning) runSt.nitroUses++;
    c.boost = true;
    r.nitro = fmaxf(0, r.nitro - dt / (idx == 0 && masteryLv >= 5 ? 3.9f : 3.0f));  // mastery 5: 30% longer
  }
  r.burning = c.boost;
}

// steering towards a direction with the physics 2.0 controller of the
// autopilot, asking for a body slip angle (0 = grip driving)
void Game::steerTo(const Car& c, float want, float slipWant, Input& out) {
  if (physModel != 1) {
    out.steer = clampf(wrapAngle(want - c.heading) * 2.4f, -1, 1);
    return;
  }
  float ch = cosf(c.heading), sh = sinf(c.heading);
  float fwd = c.vel.x * ch + c.vel.y * sh, lat = -c.vel.x * sh + c.vel.y * ch;
  float beta = atan2f(lat, fmaxf(fabsf(fwd), 1.0f));
  float velAng = c.speed > 20 ? atan2f(c.vel.y, c.vel.x) : c.heading;
  float dv = wrapAngle(want - velAng);
  float tgt = clampf(dv * slipWant, -0.6f, 0.6f);
  out.steer = clampf(dv * 1.5f + (beta + tgt) * 1.5f - c.yawRate * 0.15f, -1, 1);
}

void Game::aiDrive(int k, Input& out, float dt) {
  Car& c = bots[k];
  AiDriver& A = ai[k];
  Racer& R = rac[k + 1];
  out = Input();
  const int n = track.n;
  if (R.finish > 0 && time - R.finish > 4) {  // after the line: slow down and stop (never reverse)
    if (dot(c.vel, V2(cosf(c.heading), sinf(c.heading))) > 10) out.brake = 0.4f;
    return;
  }

  // layer 6: rubber band on errors and pace (gap in points, + = AI ahead)
  float gap = progressOf(k + 1) - progressOf(0);
  if (st != ST_RACE || rac[0].finish > 0 || !aiBand) gap = 0;
  float g = clampf(gap / (0.15f * n), -1, 1);
  A.paceNow = A.pace * (g > 0 ? 1 - 0.05f * g : 1 - 0.015f * g);
  A.mistakeNow = A.mistake * (g > 0 ? 1 + 2.5f * g : 1 + 0.7f * g);

  // stuck against a wall or another car: back off, then put back on the line
  if (c.speed < 12) A.stuckT += dt;
  else if (c.speed > 30) A.stuckT = 0;
  if (track.nlive) {  // Mp7: waiting at the gates or the bridge is not being stuck
    float d = liveStopAhead(c);
    if (d >= 0 && d < 120) A.stuckT = 0;
  }
  if (A.stuckT > 6) {
    int i = c.seg;
    c.pos = track.c[i] + track.nrm[i] * (float)track.lineOff[i];
    V2 d = track.c[(i + 1) % n] - track.c[i];
    c.heading = atan2f(d.y, d.x);
    c.vel = V2(0, 0);
    c.yawRate = 0;
    A.stuckT = 0;
    A.revT = 0;
    respawns++;
  }
  if (A.revT > 0) {
    A.revT -= dt;
    out.brake = 1;  // reverse
    int j = (c.seg + 4) % n;
    V2 t = track.c[j] + track.nrm[j] * (float)track.lineOff[j] - c.pos;
    out.steer = -clampf(wrapAngle(atan2f(t.y, t.x) - c.heading) * 2, -1, 1);
    return;
  }
  if (A.stuckT > 1.5f) { A.revT = 1.0f; A.stuckT = 1.6f; }

  const float ch = cosf(c.heading), sh = sinf(c.heading);
  const V2 Fw(ch, sh);
  const float fwd = dot(c.vel, Fw);

  // layer 4: traffic
  A.laneWant *= expf(-dt * 0.7f);
  for (int o = 0; o <= nbots; o++) {
    if (o == k + 1) continue;
    const Car& oc = o == 0 ? car : bots[o - 1];
    V2 d = oc.pos - c.pos;
    float along = dot(d, Fw);
    float dl = oc.lat - c.lat;  // + = the other car is to my left
    if (along > 0 && along < 50 && fabsf(dl) < 12 && fwd > dot(oc.vel, Fw) - 4) {
      // closing in behind it: pull out to the side with more room
      float lineHere = track.lineOff[c.seg];
      float sideRoomL = track.halfWAt(c.seg) - oc.lat, sideRoomR = track.halfWAt(c.seg) + oc.lat;
      float s = sideRoomL > sideRoomR ? 1.0f : -1.0f;
      float wantOff = oc.lat + s * 13.0f - lineHere;
      if (fabsf(wantOff) > fabsf(A.laneWant)) A.laneWant = wantOff * (0.6f + 0.5f * A.aggr);
    }
    if (fabsf(along) < 16 && fabsf(dl) < 13) A.laneWant += (dl > 0 ? -1.0f : 1.0f) * 30.0f * dt;  // alongside: keep off
  }
  if (ntraf || track.nlive) {  // Mp4: the civil cars are slow, go around them (Mp7: and the container)
    float sh = trafficAvoid(c, 30 + c.speed * 0.45f);
    if (sh != 0) A.laneWant = c.lat + sh - track.lineOff[c.seg];
  }
  A.lane += (A.laneWant - A.lane) * clampf(2.2f * dt, 0, 1);

  // layer 5: errors at braking points
  int look = 3 + (int)(c.speed / 26.0f);
  int ahead6 = (c.seg + 6) % n;
  if (A.errT > 0) A.errT -= dt;
  else A.errKind = 0;
  if (st == ST_RACE && A.errT <= 0 && track.lineSpeed(ahead6) < c.speed * 0.8f) {
    int d = A.brakeSeg < 0 ? n : (c.seg - A.brakeSeg + n) % n;
    if (d > 25) {
      A.brakeSeg = (int16_t)c.seg;
      if (aiRand() < A.mistakeNow) {
        A.errKind = aiRand() < 0.5f ? 1 : 2;
        A.errT = 0.8f;
      }
    }
  }

  // layer 1 + 2: aim at the racing line ahead, control the speed
  int j = (c.seg + look) % n;
  float off = track.lineOff[j] + A.lane;
  if (A.errKind == 2) off += -track.bend[j] * track.halfWAt(j) * 0.6f;  // runs wide
  float lim = track.halfWAt(j) - 5;
  off = clampf(off, -lim, lim);
  V2 target = track.c[j] + track.nrm[j] * off;
  V2 dv = target - c.pos;
  steerTo(c, atan2f(dv.y, dv.x), 0.0f, out);

  const CarSpec& S = specOf(c);
  float vt = 1e9f;
  for (int m = 1; m <= look + 2; m++) vt = fminf(vt, track.lineSpeed((c.seg + m) % n));
  vt *= A.paceNow * sqrtf(S.grip * gripMul);
  vt = fminf(vt, phys2.maxv * S.vmax * fminf(1.05f, A.paceNow + 0.04f));  // a calmer driver does not floor it either
  if (A.errKind == 1) vt += 40;  // brakes too late
  else if (A.errKind == 2) vt += 15;
  float e = vt - fwd;
  if (e >= 0) out.throttle = clampf(0.45f + e * 0.03f, 0, 1);
  else {
    out.throttle = clampf(0.45f + e * 0.05f, 0, 1);
    if (e < -10) { out.brake = clampf(-e * 0.025f, 0, 1); out.throttle = 0; }
  }
  if (c.rearSlip > 0.3f) out.throttle *= 0.5f;  // drives with grip: catch the slide
  if (track.nlive) {  // Mp7: the gates are down / the bridge is up: stop before it
    float d = liveStopAhead(c);
    if (d >= 0 && d < 20 + fwd * fwd / 200.0f) { out.throttle = 0; out.brake = 1; out.nitro = false; return; }
  }
  // nitro on the straights
  if (R.nitro > 0.35f && track.lineSpeed((c.seg + 12) % n) > 380 && track.lineSpeed(j) > 380 && c.rearSlip < 0.15f)
    out.nitro = true;
}

// Car-to-car contact: each car is two circles (nose and tail). Overlaps are
// pushed apart by mass, and the closing speed is bounced back (light
// restitution) with a spin from off-centre hits.
void Game::collideCars() {
  const float R = 3.8f, OFF = 4.4f;
  const int nc = nbots + 1;
  for (int a = 0; a < nc; a++)
    for (int b = a + 1; b < nc; b++) {
      Car& A = a == 0 ? car : bots[a - 1];
      Car& B = bots[b - 1];
      V2 dAB = B.pos - A.pos;
      if (len2(dAB) > 30.0f * 30.0f) continue;
      V2 fa(cosf(A.heading), sinf(A.heading)), fb(cosf(B.heading), sinf(B.heading));
      // deepest pair of circles
      float best = 0;
      V2 nrm, pa, pb;
      for (int i = -1; i <= 1; i += 2)
        for (int j = -1; j <= 1; j += 2) {
          V2 ca = A.pos + fa * (OFF * i), cb = B.pos + fb * (OFF * j);
          V2 d = cb - ca;
          float l = lenv(d);
          float pen = 2 * R - l;
          if (pen > best && l > 1e-3f) { best = pen; nrm = d * (1.0f / l); pa = ca; pb = cb; }
        }
      if (best <= 0) continue;
      float ma = CAR_MODELS[A.model].spec.mass, mb = CAR_MODELS[B.model].spec.mass;
      float ia = 1.0f / ma, ib = 1.0f / mb, sum = ia + ib;
      A.pos -= nrm * (best * ia / sum);
      B.pos += nrm * (best * ib / sum);
      float vn = dot(B.vel - A.vel, nrm);
      if (vn >= 0) continue;  // already separating
      float j = -(1.0f + 0.3f) * vn / sum;
      A.vel -= nrm * (j * ia);
      B.vel += nrm * (j * ib);
      // spin from the lever arm (cross product of the arm and the impulse)
      V2 ra = pa - A.pos, rb = pb - B.pos;
      A.yawRate -= (ra.x * nrm.y - ra.y * nrm.x) * j * ia * 0.012f;
      B.yawRate += (rb.x * nrm.y - rb.y * nrm.x) * j * ib * 0.012f;
      A.speed = lenv(A.vel);
      B.speed = lenv(B.vel);
      if (vn < -12) hits++;  // a real contact, not cars resting against each other
      if (a == 0 && st == ST_RACE) {
        V2 mid = (pa + pb) * 0.5f;
        if (-vn > 25) spawnSparks(mid, A.vel, -vn > 60 ? 6 : 2);
        if (-vn > 60 && crashCooldown <= 0) {  // a real hit ends the chain, a touch does not
          crashCooldown = 0.6f;
          emit(EV_CRASH);
          if (pendingScore > 0) {
            resetChain();
            emit(EV_WIPE);
            banner("BATIDA!", COL_RED, 1.2f);
          }
        }
      }
    }
}

// G5: wheels turn with the speed (the rear ones faster when sliding on
// power), the body dives under braking and squats on throttle.
void Game::animate(Car& c, const Input& in, float dt) {
  const CarModel& m = CAR_MODELS[c.model];
  float ch = cosf(c.heading), sh = sinf(c.heading);
  float fwd = c.vel.x * ch + c.vel.y * sh;
  const float SCALE = 3.85f;  // mesh -> world (game3d CAR_SCALE)
  c.spinF = wrapAngle(c.spinF + fwd / (m.wheelR * SCALE) * dt);
  float rear = fwd;
  if ((c.drifting || c.rearSlip > 0.2f) && in.throttle > 0.3f) rear = fmaxf(fwd, 0) + 90.0f * in.throttle;  // wheelspin
  if (in.handbrake) rear = 0;  // locked
  c.spinR = wrapAngle(c.spinR + rear / (m.wheelR * SCALE) * dt);
  c.braking = in.brake > 0.05f || in.handbrake;
  float acc = in.throttle * 0.6f - in.brake * 1.0f;
  float want = clampf(-acc * 0.035f, -0.03f, 0.045f) * clampf(c.speed / 60.0f, 0, 1);
  c.pitch += (want - c.pitch) * clampf(6 * dt, 0, 1);
}

void Game::addSkid(Car& c) {
  float ch = cosf(c.heading), sh = sinf(c.heading);
  V2 Fw(ch, sh), Rt(-sh, ch);
  V2 rl = c.pos - Fw * 5.0f - Rt * 3.5f;
  V2 rr = c.pos - Fw * 5.0f + Rt * 3.5f;
  bool marking = (c.drifting && c.speed > 30) || (c.onGrass && c.speed > 30);
  if (!marking) { c.skidActive = false; return; }
  if (!c.skidActive) { c.lastRL = rl; c.lastRR = rr; c.skidActive = true; return; }
  if (len2(rl - c.lastRL) < 16.0f) return;  // every 4px
  V2* last[2] = {&c.lastRL, &c.lastRR};
  V2 now[2] = {rl, rr};
  for (int w = 0; w < 2; w++) {
    Skid& s = skids[skidHead];
    s.x1 = (int16_t)last[w]->x; s.y1 = (int16_t)last[w]->y;
    s.x2 = (int16_t)now[w].x;   s.y2 = (int16_t)now[w].y;
    s.grass = c.onGrass;
    s.h = (int16_t)groundAt(c.pos, c.seg);
    skidHead = (skidHead + 1) % MAX_SKID;
    if (skidCount < MAX_SKID) skidCount++;
    *last[w] = now[w];
  }
}

void Game::spawnSparks(const V2& p, const V2& v, int n) {
  for (int i = 0; i < n; i++) {
    Spark& k = sparks[sparkHead];
    sparkHead = (sparkHead + 1) % MAX_SPARK;
    k.x = p.x; k.y = p.y; k.h = 1.5f + frand() * 2.0f;
    k.g = groundAt(car.pos, car.seg);
    k.vx = v.x * 0.6f + (frand() - 0.5f) * 70; k.vy = v.y * 0.6f + (frand() - 0.5f) * 70;
    k.vh = 8 + frand() * 18;
    k.life = 0.35f + frand() * 0.25f;
  }
}

void Game::spawnSmoke(const V2& p, const V2& v, bool dirt, float size) {
  Smoke& s = smoke[smokeHead];
  s.dirt = dirt;
  s.ph = (uint8_t)(smokeHead * 7);  // each puff dithers on other pixels: overlaps add up
  smokeHead = (smokeHead + 1) % MAX_SMOKE;
  s.x = p.x; s.y = p.y;
  s.g = groundAt(car.pos, car.seg);
  s.vx = v.x + (frand() - 0.5f) * 20; s.vy = v.y + (frand() - 0.5f) * 20;
  s.life = 1.0f;
  s.fade = dirt ? 1.3f : 0.75f + 0.35f / size;  // big tyre smoke hangs longer in the air
  s.r = (1.2f + frand()) * size;
}

// ------------------------------------------------------------ autopilot
// Used for the attract-mode demo on the title screen and for tests.
static const float AP_K1 = 1.0f, AP_K2 = 1.5f, AP_K3 = 1.5f, AP_K4 = 0.15f, AP_K5 = 2.0f, AP_BEND = 0.9f, AP_SPD = 150, AP_CLIP = 0.6f, AP_GUT = 0.85f;
void Game::autopilot(const Car& c, Input& out) {
  int n = track.n;
  int look = 3 + (int)(c.speed / 28.0f);
  V2 target = track.c[(c.seg + look) % n];
  // racing line: aim at the next clipping point when it is near
  for (int k = 0; k < track.nclips; k++) {
    int ahead = (track.clips[k].seg - c.seg + n) % n;
    if (ahead > 0 && ahead <= look + 4) {
      V2 cp(track.clips[k].x, track.clips[k].z);
      target = target + (cp - target) * AP_CLIP;
      break;
    }
  }
  // touge: cut to the inside of the curve, wheels in the gutter
  if (track.gutter && zoneActive < 0) {
    int ti = (c.seg + look) % n;
    if (track.bend[ti]) target = target + track.nrm[ti] * (track.bend[ti] * track.halfWAt(ti) * AP_GUT);
  }
  bool trafBrake = false;
  // Mp6: the shortcut (the player's autopilot only, when asked)
  const bool brAhead = track.bn && (takeShortcut || detourWanted()) && &c == &car &&
                       (((track.bFrom - c.seg + n) % n) < look + 1 ||
                        (((c.seg - track.bFrom + n) % n) <= (track.bTo - track.bFrom + n) % n && fabsf(c.blat) < track.bHalf + 8 &&
                         c.bseg < track.bn - 3));
  if (track.bn && (c.onBr || brAhead)) {
    int bi = (c.onBr || c.bseg > 0) ? c.bseg + 2 + look / 2 : 2;
    target = track.bc[bi < track.bn ? bi : track.bn - 1];
  }
  if (track.nlive && !c.onBr && !brAhead) {  // Mp7: closed road ahead: stop before it
    float d = liveStopAhead(c);
    float fwd0 = dot(c.vel, V2(cosf(c.heading), sinf(c.heading)));
    if (d >= 0 && d < 20 + fwd0 * fwd0 / 200.0f) trafBrake = true;
  }
  if (ntraf || track.nlive) {  // Mp4: steer past the traffic (close: grazes score); Mp7: the container
    float tdist;
    float sh = trafficAvoid(c, 40 + c.speed * 0.7f, &tdist);
    if (sh != 0) {
      int ti = (c.seg + (int)clampf(tdist / 12.0f + 2, 2, (float)look)) % n;
      target = track.c[ti] + track.nrm[ti] * clampf(c.lat + sh, -track.halfWAt(ti) + 4, track.halfWAt(ti) - 4);
      // too close to get around: brake behind it
      trafBrake = trafBrake || (fabsf(sh) > 5 && tdist < 10 + c.speed * 0.3f);
    }
  }
  V2 d = target - c.pos;
  float want = atan2f(d.y, d.x);
  float diff = wrapAngle(want - c.heading);
  // curvature ahead
  V2 t0 = track.c[(c.seg + 2) % n] - track.c[c.seg];
  V2 t1 = track.c[(c.seg + 14) % n] - track.c[(c.seg + 12) % n];
  float bend = fabsf(wrapAngle(atan2f(t1.y, t1.x) - atan2f(t0.y, t0.x)));

  out.steer = clampf(diff * 2.4f, -1, 1);
  out.throttle = 1.0f;
  if (physModel == 1) {
    // physics 2.0: steer the velocity, not the nose; counter-steer the slide
    float ch = cosf(c.heading), sh = sinf(c.heading);
    float fwd = c.vel.x * ch + c.vel.y * sh, lat = -c.vel.x * sh + c.vel.y * ch;
    float beta = atan2f(lat, fmaxf(fabsf(fwd), 1.0f));
    float velAng = c.speed > 20 ? atan2f(c.vel.y, c.vel.x) : c.heading;
    float dv = wrapAngle(want - velAng);
    float tgt = clampf(dv * AP_K1, -0.6f, 0.6f);  // body slip wanted
    out.steer = clampf(dv * AP_K2 + (beta - (-tgt)) * AP_K3 - c.yawRate * AP_K4, -1, 1);
    out.throttle = clampf(0.75f + (fabsf(beta) < fabsf(tgt) ? 0.25f : -AP_K5 * (fabsf(beta) - fabsf(tgt))), 0, 1);
    out.brake = 0;
    out.handbrake = false;
    if (bend > AP_BEND && c.speed > AP_SPD) { out.throttle = 0; out.brake = 0.5f; }
    if (bend > 0.6f && c.speed > 110 && !c.drifting && fabsf(dv) > 0.15f) out.handbrake = true;
    if (trafBrake) { out.throttle = 0; out.brake = 0.7f; out.handbrake = false; }
    return;
  }
  out.brake = 0;
  out.handbrake = false;
  if (bend > 0.9f && c.speed > 150) { out.throttle = 0; out.brake = 0.6f; }
  if (bend > 0.6f && c.speed > 110 && !c.drifting) out.handbrake = true;
  if (c.slip > 0.75f) out.throttle = 0.3f;  // don't spin
  if (trafBrake) { out.throttle = 0; out.brake = 0.7f; out.handbrake = false; }
}

// ------------------------------------------------------------ scoring
namespace {
// angle factor: 0 below 10 deg, 1 from 25 to 50 deg (useful angle), 0.6 at 70
float fAngle(float deg) {
  if (deg < 10) return 0;
  if (deg < 25) return (deg - 10) / 15.0f;
  if (deg <= 50) return 1;
  if (deg < 70) return 1 - 0.4f * (deg - 50) / 20.0f;
  return 0.6f;
}
// speed factor: 0.5 at 50 km/h up to 1.3 at 150 km/h
float fSpeed(float kmh) { return clampf(0.5f + 0.8f * (kmh - 50) / 100.0f, 0.5f, 1.3f); }
}  // namespace

float Game::pointsPerPx(float deg, float kmh) { return fAngle(deg) * fSpeed(kmh) * 1.2f; }

float Game::assistPointMul() const {
  if (physModel != 1) return 1.0f;
  static const float K[3] = {1.0f, 0.8f, 0.6f};
  return K[assistLvl > 2 ? 2 : assistLvl];
}

void Game::resetChain() {
  pendingScore = 0;
  multiplier = baseMult();
  chainTime = stepTime = 0;
  lastSide = 0;
  nearWall = overLimit = false;
  cur = DriftBreak();
}

void Game::addMult(float v) {
  if (car.inGutter) return;  // the gutter is technique, not style: no combo
  float m = fminf(5.0f, multiplier + v);
  if (m > multiplier) {
    if (m >= 4.0f && multiplier < 4.0f && TRACKS[trackIdx].crowd && st == ST_RACE) {
      crowdHype = 2.5f;  // a x4-x5 combo: the stands go wild
      emit(EV_CROWD);
    }
    multiplier = m;
    if (m > runSt.maxMult) runSt.maxMult = m;
    emit(EV_MULT);
  }
}

// Scoring 2.0 (MECANICAS.md P1/P2/P3):
//  points = sideways distance x f(angle) x f(speed) x multiplier
//  multiplier +0.5 for each 2 s of drift, transition, near the wall, save;
//  it decays between 0.6 s and 1.2 s without drift; at 1.2 s the chain is
//  banked with a bonus breakdown.
void Game::scoring(float dt) {
  const Car& c = car;
  if (car.initNew) {  // F4: a drift started with technique: style bonus
    car.initNew = false;
    static const char* INIT[6] = {"", "", "EMBREAGEM!", "PENDULO!", "FREIO-DRIFT!", "POWER OVER!"};
    if (car.initKind >= 2 && car.speed > 50) {
      initsSeen++;
      addMult(0.5f);
      banner(INIT[car.initKind], COL_MAGENTA, 0.8f);
    }
  }
  bool scoringDrift = c.drifting && c.speed > 50 && !c.onGrass && c.slip > 0.18f && c.slip < 1.4f;
  if (breakShow > 0) breakShow -= dt;
  if (modeDef->driftScoring) {
    float pts = scoringDrift ? c.speed * dt * pointsPerPx(c.slip * 57.3f, c.speed * 0.94f) * multiplier : 0;
    lineMarkers(dt, scoringDrift, pts);
  }
  if (scoringDrift) {
    float deg = c.slip * 57.3f, kmh = c.speed * 0.94f;
    float dist = c.speed * dt;
    float pts = dist * pointsPerPx(deg, kmh);
    if (modeDef->driftScoring) {
      cur.base += pts;
      pendingScore += pts * multiplier;
    }
    cur.sidePx += dist * sinf(c.slip);
    cur.dist += dist;
    cur.maxDeg = fmaxf(cur.maxDeg, deg);
    cur.maxKmh = fmaxf(cur.maxKmh, kmh);
    chainTime += dt;
    driftTime += dt;
    calmTime = 0;
    // +0.5 for each 2 s of continuous drift
    stepTime += dt;
    if (stepTime >= 2.0f) { stepTime -= 2.0f; addMult(0.5f); }
    // transition: the slide changes side without straightening
    float ch = cosf(c.heading), sh = sinf(c.heading);
    float lat = -c.vel.x * sh + c.vel.y * ch;
    int side = lat > 0 ? 1 : -1;
    if (lastSide != 0 && side != lastSide) {
      cur.trans++;
      addMult(0.5f);
      banner("TRANSICAO!", COL_CYAN, 0.8f);
    }
    lastSide = side;
    // near the wall, sideways
    float gap = (track.wallAt(c.seg) - 5.0f) - fabsf(c.lat);
    if (!noWalls && gap < 6.0f && !nearWall) {
      nearWall = true;
      cur.walls++;
      addMult(0.5f);
      banner("RENTE AO MURO!", COL_YELLOW, 0.8f);
    } else if (gap > 14.0f) {
      nearWall = false;
    }
    // saved: past the limit and back to a controlled angle
    if (deg > 65) overLimit = true;
    else if (overLimit && deg < 40) {
      overLimit = false;
      cur.saves++;
      addMult(0.5f);
      banner("SALVOU!", COL_GREEN, 0.9f);
    }
  } else if (pendingScore > 0) {
    calmTime += dt;
    stepTime = 0;
    if (c.onGrass && !trackDef->sandOff) {  // the desert's sand: it slides, the combo goes on
      resetChain();
      emit(EV_WIPE);
      banner("FORA DA PISTA", COL_RED, 1.2f);
    } else if (c.slip >= 1.4f && c.speed > 20) {
      resetChain();
      emit(EV_WIPE);
      banner("RODOU!", COL_RED, 1.2f);
    } else if (calmTime > 1.2f) {
      DriftBreak& d = cur;
      d.lenPts = (uint32_t)(d.sidePx * 0.5f);
      d.angPts = (uint32_t)(d.maxDeg * 3.5f);
      d.spdPts = (uint32_t)(d.maxKmh * 1.1f);
      d.transPts = (uint32_t)(d.trans * 100);
      d.mult = multiplier;
      d.assist = assistPointMul();
      float bonus = (float)(d.lenPts + d.angPts + d.spdPts + d.transPts);
      d.total = (uint32_t)((pendingScore + bonus * multiplier) * d.assist);
      lastBanked = d.total;
      totalScore += lastBanked;
      if (lastBanked > runSt.bestBank) runSt.bestBank = lastBanked;
      if (d.trans > runSt.maxTrans) runSt.maxTrans = (uint8_t)(d.trans > 255 ? 255 : d.trans);
      if (d.dist * 0.261f > runSt.bestDriftM) runSt.bestDriftM = d.dist * 0.261f;  // 1 px = 0.94 km/h per px/s = 0.261 m
      brk = d;
      breakShow = 1.6f;
      popT = 1.0f; popVal = d.total; popMult = d.mult * d.assist;
      rpKeep(d.total);  // G11: the best drift of the run is the replay
      emit(EV_BANK);
      if (lastBanked > 6000) banner("INSANO!", COL_ORANGE, 1.2f);
      else if (lastBanked > 2500) banner("DRIFT MONSTRO!", COL_YELLOW, 1.1f);
      else if (lastBanked > 800) banner("BELO DRIFT!", COL_GREEN, 1.0f);
      resetChain();
    } else if (calmTime > 0.6f) {
      multiplier = fmaxf(baseMult(), multiplier - 0.5f * dt);  // decay
    }
  } else {
    multiplier = baseMult();
    chainTime = stepTime = 0;
    lastSide = 0;
  }
}

// Line markers (MECANICAS.md P4 / 7.1): clipping points reward the car's nose
// passing close to them while drifting; a drift zone counts the points made
// between its gates and fails if the drift stops or the car leaves the road.
static bool segIn(int s, int from, int to) { return from <= to ? (s >= from && s < to) : (s >= from || s < to); }

void Game::lineMarkers(float dt, bool drifting, float pts) {
  const Car& c = car;
  for (int k = 0; k < track.nclips; k++) {
    if ((clipDone | clipMiss) & (1u << k)) continue;
    const ClipInst& q = track.clips[k];
    int past = (c.seg - q.seg + track.n) % track.n;
    if (past >= 4 && past < 24) {  // driven past it: the run of clips breaks
      clipMiss |= 1u << k;
      runSt.clipRun = 0;
      continue;
    }
    float fx = c.pos.x + cosf(c.heading) * 9.0f, fz = c.pos.y + sinf(c.heading) * 9.0f;
    float dx = fx - q.x, dz = fz - q.z;
    if (drifting && dx * dx + dz * dz < 22.0f * 22.0f) {
      clipDone |= 1u << k;
      clipsHit++;
      if (++runSt.clipRun > runSt.bestClipRun) runSt.bestClipRun = runSt.clipRun;
      addMult(0.5f);
      emit(EV_CLIP);
      banner("CLIP!", COL_GREEN, 0.7f);
    }
  }
  // touge hairpins (Mp3b): medal by the best angle and speed through it
  for (int k = 0; k < track.nhair; k++) {
    if (hairDone & (1u << k)) continue;
    int a = track.hairpins[k].seg;
    int rel = (c.seg - a + track.n) % track.n;
    if (rel > track.n / 2) rel -= track.n;  // -n/2 .. n/2
    if (rel >= -10 && rel <= 4) {
      if (hairActive != k) { hairActive = k; hairDeg = 0; hairKmh = 0; }
      if (drifting && c.slip * 57.3f > hairDeg) { hairDeg = c.slip * 57.3f; hairKmh = c.speed * 0.94f; }
    } else if (hairActive == k && rel > 4) {
      hairActive = -1;
      hairDone |= 1u << k;
      const HairpinDef& hd = *track.hairpins[k].def;
      int medal = hairDeg < 15 ? 0 : (hairDeg >= hd.deg && hairKmh >= hd.kmh ? 3 : (hairDeg >= hd.deg * 0.7f ? 2 : 1));
      lastMedal = medal;
      lastMedalNo = k + 1;
      if (medal > medalsBest[k]) medalsBest[k] = medal;
      emit(EV_MEDAL);
      static const char* MED[4] = {"GRAMPO: SEM MEDALHA", "GRAMPO: BRONZE", "GRAMPO: PRATA", "GRAMPO: OURO"};
      static const uint16_t MC[4] = {COL_GREY, RGB(205, 127, 50), RGB(200, 210, 220), COL_YELLOW};
      banner(MED[medal], MC[medal], 1.0f);
      if (medal == 3) addMult(0.5f);
    }
  }
  // zones
  if (zoneActive < 0) {
    for (int z = 0; z < track.nzones; z++) {
      const ZoneInst& zi = track.zones[z];
      if ((zoneDone & (1u << z)) || !segIn(c.seg, zi.from, zi.to)) continue;
      // only entered through the first gate (not when respawned inside)
      if (!segIn(c.seg, zi.from, (zi.from + 6) % track.n)) { zoneDone |= 1u << z; continue; }
      zoneActive = z;
      zonePts = 0;
      zoneCalm = -0.8f;  // grace to start the slide after the gate
      banner("ZONA DE DRIFT", COL_YELLOW, 0.8f);
      break;
    }
    return;
  }
  const ZoneInst& zi = track.zones[zoneActive];
  zonePts += pts;
  zoneCalm = drifting ? 0 : zoneCalm + dt;
  bool fail = c.onGrass || zoneCalm > 1.2f || (c.slip >= 1.4f && c.speed > 20);
  if (!fail && segIn(c.seg, zi.from, zi.to)) return;
  int stars = -1;
  if (!fail) {
    stars = 0;
    while (stars < 3 && zonePts >= zi.def->star[stars]) stars++;
  }
  zoneDone |= 1u << zoneActive;
  if (stars > zoneStarsBest[zoneActive]) zoneStarsBest[zoneActive] = stars;
  zoneLastStars = stars;
  if (stars > runSt.bestZone) runSt.bestZone = (int8_t)stars;
  zoneLastPts = fail ? 0 : zonePts;
  zoneActive = -1;
  zonesHit++;
  emit(EV_ZONE);
  static const char* TXT[4] = {"ZONA: 0 *", "ZONA: *", "ZONA: * *", "ZONA: * * *"};
  if (stars < 0) banner("ZONA FALHOU", COL_RED, 1.0f);
  else {
    banner(TXT[stars], stars ? COL_YELLOW : COL_GREY, 1.2f);
    if (stars > 0) addMult(0.5f * stars);
  }
}

void Game::setGhost(const GhostSample* s, int n, uint32_t score) {
  if (n > GHOST_MAX) n = GHOST_MAX;
  if (n < 0) n = 0;
  if (s && n) memcpy(ghost, s, n * sizeof(GhostSample));
  ghostN = n;
  ghostScore = score;
}


// the end of a race: bank, place, TOP 10, stars, ghost
void Game::finishRace() {
  if (pendingScore > 0) { lastBanked = (uint32_t)pendingScore; totalScore += lastBanked; pendingScore = 0; }
  if (duelKind) {  // a duel: the place is who won it; no TOP 10 (the points are not the point)
    playerPlace = duelWin == 1 ? 1 : 2;
    st = ST_FINISH;
    finishTimer = 0;
    wipeT = 0.45f;
    emit(EV_FINISH);
    return;
  }
  if (modeDef->race) {  // place at the line and its bonus
    rac[0].finish = time;
    int p = 1;
    for (int k = 1; k <= nbots; k++) p += rac[k].finish > 0;
    playerPlace = p;
    static const uint32_t BONUS[6] = {5000, 3000, 1500, 800, 400, 200};
    totalScore += BONUS[p - 1 < 6 ? p - 1 : 5];
  } else if (nbots) {  // drift with rivals: the place by points
    // a rival still on the road is judged by its pace: its points
    // stretched to the whole distance (then they are frozen)
    float full = (float)laps() * track.n;
    for (int k = 1; k <= nbots; k++) {
      Racer& r = rac[k];
      if (r.finish > 0) continue;
      float prog = fmaxf(progressOf(k), 0.3f * full);
      r.pts = (r.pts + r.pend) * fmaxf(1.0f, full / prog);
      r.pend = 0;
      r.finish = time;
    }
    rac[0].finish = time;
    int p = 1;
    for (int k = 1; k <= nbots; k++) p += racerPoints(k) > totalScore;
    playerPlace = p;
  }
  if (totalScore > hiScore) { hiScore = totalScore; gotNewHigh = true; }
  topPending = top.rankOf(totalScore);
  if (topPending >= 0) emit(EV_TOP);
  if (modeDef->stars && solo()) {  // the stars were set for 2 laps
    soloStars = 0;
    while (soloStars < 3 && totalScore >= (uint32_t)trackDef->soloStars[soloStars] * modeDef->laps / 2) soloStars++;
    emit(EV_STAR);
  }
  if (ghostRun() && recN > 1 && (ghostN == 0 || totalScore > ghostScore)) {
    memcpy(ghost, rec, recN * sizeof(GhostSample));
    ghostN = recN;
    ghostScore = totalScore;
    ghostSaved = true;
  }
  st = ST_FINISH;
  finishTimer = 0;
  wipeT = 0.45f;
  emit(EV_FINISH);
}

// ------------------------------------------------------------ update
void Game::update(float dt, const Input& inRaw) {
  time += dt;
  if (bannerT > 0) bannerT -= dt;
  if (wipeT > 0) wipeT -= dt;
  if (popT > 0) popT -= dt;
  if (multPunch > 0) multPunch -= dt;
  if (multiplier > multSeen + 0.01f && st == ST_RACE) multPunch = 0.3f;
  multSeen = multiplier;
  if (crowdHype > 0) crowdHype -= dt;
  if (crashCooldown > 0) crashCooldown -= dt;

  if (rpOn) {  // G11: the replay drives the cars, nothing else moves
    if (st != ST_FINISH) replayStop();
    else { rpStep(dt, inRaw); return; }
  }
  Input in = inRaw;
  bool player = true;
  switch (st) {
    case ST_TITLE: {
      // attract mode: title -> demo -> TOP 10 -> how to play -> title
      static const float DUR[4] = {9.0f, 12.0f, 6.0f, 7.0f};
      attractT += dt;
      if (attractT > DUR[attract]) { attractT = 0; attract = (attract + 1) % 4; }
    }
    // fall through
    case ST_FINISH:
      autopilot(car, in);
      player = false;
      break;
    case ST_PAUSED:
      in = Input();
      in.brake = 1;
      break;
    case ST_COUNTDOWN: {
      in = Input();
      in.brake = 1;
      if (heatPause > 0) { heatPause -= dt; break; }  // duel: the heat's result on screen first
      cdTime -= dt;
      int shown = (int)ceilf(cdTime);
      if (shown != lastCdShown && shown > 0) { lastCdShown = shown; emit(EV_COUNT); }
      if (cdTime <= 0) {
        st = ST_RACE;
        emit(EV_GO);
        banner("VAI!", COL_GREEN, 0.8f);
      }
      break;
    }
    case ST_RACE:
      raceTime += dt;
      break;
  }

  int prevSeg = car.seg;
  thrNow = in.throttle;
  if (!player) autoNitro(in);
  burnNitro(0, car, in, dt);
  physics(car, in, dt, player);
  // on the grid and in the pause the cars wait still (braking at rest
  // would be reverse gear)
  const bool hold = st == ST_COUNTDOWN || st == ST_PAUSED;
  if (hold) { car.vel = V2(0, 0); car.speed = 0; car.yawRate = 0; }
  animate(car, in, dt);
  for (int k = 0; k < nbots; k++) {
    Input bi;
    Car& b = bots[k];
    if (st == ST_RACE || st == ST_FINISH) {
      if (modeDef->race || duelKind == DUEL_TOUGE || duelKind == DUEL_PRESSURE) aiDrive(k, bi, dt);
      else {  // drift: the autopilot is a drift driver; the level sets its pace
        autopilot(b, bi);
        bi.throttle *= ai[k].driftThr;
        if (duelKind == DUEL_TANDEM) duelAi(bi, dt);
        if (rac[k + 1].finish > 0 && time - rac[k + 1].finish > 4) { bi.throttle = 0; bi.brake = b.speed > 10 ? 0.4f : 0; }
      }
    } else {
      bi.brake = 1;
    }
    burnNitro(k + 1, b, bi, dt);
    int ps = b.seg;
    physics(b, bi, dt, false);
    if (hold) { b.vel = V2(0, 0); b.speed = 0; b.yawRate = 0; }
    animate(b, bi, dt);
    if (st == ST_RACE || st == ST_FINISH) racerLaps(k + 1, b, ps);
    if (!modeDef->race && st == ST_RACE) botScoring(k, dt);
    if (modeDef->race && (st == ST_RACE || st == ST_FINISH)) {
      rac[k + 1].nitro = fminf(1, rac[k + 1].nitro + dt * (b.drifting ? 0.10f : 0.035f));
    }
  }
  if (nbots) collideCars();
  if (ntraf && (st == ST_RACE || st == ST_FINISH)) {
    trafficStep(dt);
    trafficCollide(car, true);
    for (int k = 0; k < nbots; k++) trafficCollide(bots[k], false);
  }
  if (gutterCool > 0) gutterCool -= dt;
  if (car.inGutter && player && st == ST_RACE && gutterCool <= 0 && car.speed > 30) {
    emit(EV_GUTTER);  // the phone buzzes with the gutter
    gutterCool = 0.25f;
  }

  // ghost (M7): record this run, play back the best one alongside
  ghostOn = false;
  if (ghostRun() && st == ST_RACE) {
    while (recN < GHOST_MAX && raceTime >= recN * GHOST_DT) {
      GhostSample& g = rec[recN++];
      g.x = (int16_t)car.pos.x;
      g.z = (int16_t)car.pos.y;
      g.head = (int16_t)(wrapAngle(car.heading) * 4000.0f);
    }
    float gt = raceTime / GHOST_DT;
    int i = (int)gt;
    if (ghostN > 1 && i < ghostN - 1) {
      const GhostSample &a = ghost[i], &b = ghost[i + 1];
      float f = gt - i;
      ghostPose = CarPose();
      ghostPose.x = a.x + (b.x - a.x) * f;
      ghostPose.z = a.z + (b.z - a.z) * f;
      float ha = a.head / 4000.0f, hb = b.head / 4000.0f;
      ghostPose.heading = ha + wrapAngle(hb - ha) * f;
      ghostOn = true;
      if (track.hilly) {
        float lt, tt;
        ghostSeg = track.nearest(V2(ghostPose.x, ghostPose.z), ghostSeg, lt, tt, 20);
      }
    }
  }

  cityStep(prevSeg, dt);
  if (st == ST_RACE) {
    float pend0 = pendingScore;
    scoring(dt);
    if (modeDef->race && pendingScore > pend0)  // drift fills the nitro
      rac[0].nitro = fminf(1, rac[0].nitro + (pendingScore - pend0) / 2500.0f);
    int n = track.n;
    if (car.onGrass) lapGrass = true;
    (void)n;
    if (crossLine(halfway, prevSeg, car.seg)) {
      float lt = raceTime - lapStart;
      lastLap = lt;
      if (bestLap == 0 || lt < bestLap) {
        if (bestLap > 0) { emit(EV_BEST); banner("VOLTA MAIS RAPIDA!", COL_GREEN, 1.2f); }
        bestLap = lt;
      }
      lapStart = raceTime;
      halfway = false;
      if (!lapGrass && runSt.cleanLaps < 255) runSt.cleanLaps++;
      lapGrass = false;
      if (lapNo >= laps()) {
        if (duelKind) {  // a duel heat ends when both are over the line (duelStep)
          if (rac[0].finish == 0) rac[0].finish = time;
        } else {
          finishRace();
        }
      } else {
        lapNo++;
        zoneDone = clipDone = clipMiss = 0;
        hairDone = 0;
        emit(EV_LAP);
        banner(lapNo == laps() ? "ULTIMA VOLTA" : "VOLTA!", COL_CYAN, 1.2f);
      }
    }
    if (duelKind) duelStep(dt);
  } else {
    pendingScore = 0;
  }
  if (st == ST_FINISH) finishTimer += dt;

  // smoke
  for (int i = 0; i < MAX_SMOKE; i++) {
    Smoke& s = smoke[i];
    if (s.life <= 0) continue;
    s.life -= dt * s.fade;
    s.x += s.vx * dt; s.y += s.vy * dt;
    s.vx *= 0.95f; s.vy *= 0.95f;
    s.r += dt * (3.0f + 9.0f * s.life);  // billows fast out of the tyre, then spreads slowly
  }
  for (int i = 0; i < MAX_SPARK; i++) {
    Spark& k = sparks[i];
    if (k.life <= 0) continue;
    k.life -= dt;
    k.x += k.vx * dt; k.y += k.vy * dt; k.h += k.vh * dt;
    k.vh -= 60 * dt;
    if (k.h < 0) { k.h = 0; k.vh = -k.vh * 0.4f; }
  }

  if (st == ST_RACE) rpRecord(dt);  // G11: the last 10 s of every car

  // camera with look-ahead
  V2 target = car.pos + car.vel * 0.40f;
  float k = clampf(5.0f * dt, 0, 1);
  cam = cam + (target - cam) * k;

  // chase camera: follows the direction of travel, so a drift shows the car
  // sliding sideways in front of the camera
  {
    float ch = cosf(car.heading), sh = sinf(car.heading);
    float fwd = car.vel.x * ch + car.vel.y * sh;
    float want = car.heading;
    if (car.speed > 20 && fwd > 0) {
      float travel = atan2f(car.vel.y, car.vel.x);
      want = car.heading + wrapAngle(travel - car.heading) * 0.7f;
    }
    camYaw = wrapAngle(camYaw + wrapAngle(want - camYaw) * clampf(4.0f * dt, 0, 1));
    // G8: the camera swings out with the slide
    float lat = -car.vel.x * sh + car.vel.y * ch;
    float slip = car.speed > 20 ? atan2f(lat, fmaxf(fabsf(fwd), 1.0f)) : 0;
    camSway += (clampf(slip, -0.9f, 0.9f) - camSway) * clampf(3.0f * dt, 0, 1);
  }
}

// ============================================================ render
static void shadowText(Canvas& g, const char* s, int x, int y, uint16_t col) {
  g.setTextColor(COL_BLACK);
  g.drawString(s, x + 1, y + 1);
  g.setTextColor(col);
  g.drawString(s, x, y);
}

void Game::drawMinimap(Canvas& g, int x, int y, int w, int h) {
  g.fillRect(x - 1, y - 1, w + 2, h + 2, COL_PANEL);
  float sx = w / (track.maxX - track.minX + 60), sy = h / (track.maxY - track.minY + 60);
  float s = sx < sy ? sx : sy;
  float ox = x + (w - (track.maxX - track.minX) * s) * 0.5f;
  float oy = y + (h - (track.maxY - track.minY) * s) * 0.5f;
  for (int i = 0; i < track.n; i += 3) {
    int j = (i + 3) % track.n;
    g.drawLine((int)(ox + (track.c[i].x - track.minX) * s), (int)(oy + (track.c[i].y - track.minY) * s),
               (int)(ox + (track.c[j].x - track.minX) * s), (int)(oy + (track.c[j].y - track.minY) * s), COL_GREY);
  }
  for (int i = 0; i + 3 < track.bn; i += 3)  // Mp6: the shortcut, dotted
    g.drawPixel((int)(ox + (track.bc[i].x - track.minX) * s), (int)(oy + (track.bc[i].y - track.minY) * s), COL_CYAN);
  if (sprintOn()) {  // Mp6: the B of the sprint
    const V2& f = track.c[track.sprintEnd];
    g.fillRect((int)(ox + (f.x - track.minX) * s) - 1, (int)(oy + (f.y - track.minY) * s) - 1, 3, 3, COL_WHITE);
  }
  // drift zones (yellow, green while inside) and clipping points
  for (int z = 0; z < track.nzones; z++) {
    const ZoneInst& zi = track.zones[z];
    uint16_t zc = zoneActive == z ? COL_GREEN : ((zoneDone >> z) & 1 ? COL_GREY : COL_YELLOW);
    for (int i = zi.from; i != zi.to; i = (i + 2) % track.n) {
      int j = (i + 2) % track.n;
      g.drawLine((int)(ox + (track.c[i].x - track.minX) * s), (int)(oy + (track.c[i].y - track.minY) * s),
                 (int)(ox + (track.c[j].x - track.minX) * s), (int)(oy + (track.c[j].y - track.minY) * s), zc);
      if (j == zi.to || (i + 1) % track.n == zi.to) break;
    }
  }
  for (int k = 0; k < track.nclips; k++)
    g.drawPixel((int)(ox + (track.clips[k].x - track.minX) * s), (int)(oy + (track.clips[k].z - track.minY) * s),
                (clipDone >> k) & 1 ? COL_GREEN : COL_ORANGE);
  if (ghostOn)
    g.fillRect((int)(ox + (ghostPose.x - track.minX) * s) - 1, (int)(oy + (ghostPose.z - track.minY) * s) - 1, 2, 2, COL_CYAN);
  for (int k = 0; k < nbots; k++) {  // other cars: dots in their body colour
    const uint8_t* bc = botPaint[k].body;
    g.fillRect((int)(ox + (bots[k].pos.x - track.minX) * s) - 1, (int)(oy + (bots[k].pos.y - track.minY) * s) - 1, 2, 2,
               RGB(bc[0], bc[1], bc[2]));
  }
  g.fillCircle((int)(ox + (car.pos.x - track.minX) * s), (int)(oy + (car.pos.y - track.minY) * s), 2, COL_CAR);
}

static void fmtTime(char* buf, size_t n, float t) {
  int ms = (int)(t * 1000);
  snprintf(buf, n, "%d:%02d.%d", ms / 60000, (ms / 1000) % 60, (ms / 100) % 10);
}

// filled 5-point star (Drift Solo challenges)
static void drawStar(Canvas& g, int x, int y, int r, uint16_t col) {
  float px[10], py[10];
  for (int k = 0; k < 10; k++) {
    float a = -1.5708f + k * 0.62832f, rr = k & 1 ? r * 0.45f : r;
    px[k] = x + cosf(a) * rr;
    py[k] = y + sinf(a) * rr;
  }
  for (int k = 0; k < 10; k++) {
    int j = (k + 1) % 10;
    g.fillTriangle(x, y, (int)px[k], (int)py[k], (int)px[j], (int)py[j], col);
  }
}

void Game::drawHud(Canvas& g) {
  char buf[32];
  // score (top-left)
  dkFont(g, DK_FONT_SMALL);
  g.setTextDatum(textdatum_t::top_left);
  shadowText(g, "PONTOS", 3, 2, COL_GREY);
  dkFont(g, DK_FONT_MED);
  snprintf(buf, sizeof(buf), "%lu", (unsigned long)totalScore);
  shadowText(g, buf, 3, 10, COL_WHITE);

  // lap + time (top-right)
  dkFont(g, DK_FONT_SMALL);
  g.setTextDatum(textdatum_t::top_right);
  snprintf(buf, sizeof(buf), "VOLTA %d/%d", lapNo, laps());
  shadowText(g, buf, scrW - 3, 2, COL_GREY);
  dkFont(g, DK_FONT_MED);
  fmtTime(buf, sizeof(buf), raceTime - lapStart);
  shadowText(g, buf, scrW - 3, 10, COL_WHITE);
  if (bestLap > 0) {
    dkFont(g, DK_FONT_SMALL);
    char t[16];
    fmtTime(t, sizeof(t), bestLap);
    snprintf(buf, sizeof(buf), "MELHOR %s", t);
    shadowText(g, buf, scrW - 3, 27, COL_YELLOW);
  }

  // pending drift score (center top)
  if (pendingScore >= 1) {
    uint16_t mc = MULT_COL[(int)multiplier];
    dkFont(g, DK_FONT_MED);
    g.setTextDatum(textdatum_t::top_center);
    snprintf(buf, sizeof(buf), "+%lu", (unsigned long)pendingScore);
    shadowText(g, buf, scrW / 2, 4, car.drifting ? COL_YELLOW : COL_WHITE);
    dkFont(g, DK_FONT_SMALL);
    snprintf(buf, sizeof(buf), "DRIFT x%.1f", multiplier);
    if (multPunch > 0) {  // G9: the multiplier just went up: a punch of colour around it
      int e = 2 + (int)(multPunch * 12);
      g.drawRect(scrW / 2 - 30 - e, 20 - e / 2, 60 + 2 * e, 10 + e, mc);
      shadowText(g, buf, scrW / 2, 21, COL_WHITE);
    } else {
      shadowText(g, buf, scrW / 2, 21, mc);
    }
    // bar towards the next +0.5 (2 s of drift)
    if (multiplier < 5) {
      float f = stepTime / 2.0f;
      g.fillRect(scrW / 2 - 20, 31, 40, 3, COL_PANEL);
      g.fillRect(scrW / 2 - 20, 31, (int)(40 * f), 3, mc);
    }
  } else if (breakShow > 0) {
    // short breakdown of the last chain (P2); the phone shows all of it
    dkFont(g, DK_FONT_SMALL);
    g.setTextDatum(textdatum_t::top_center);
    snprintf(buf, sizeof(buf), "%lu +%lu bonus", (unsigned long)brk.base,
             (unsigned long)(brk.lenPts + brk.angPts + brk.spdPts + brk.transPts));
    shadowText(g, buf, scrW / 2, 4, COL_GREY);
    dkFont(g, DK_FONT_MED);
    snprintf(buf, sizeof(buf), "x%.1f = %lu", brk.mult * brk.assist, (unsigned long)brk.total);
    shadowText(g, buf, scrW / 2, 14, COL_YELLOW);
  }

  // speed (bottom-right)
  dkFont(g, DK_FONT_MED);
  g.setTextDatum(textdatum_t::bottom_right);
  snprintf(buf, sizeof(buf), "%d", speedKmh());
  shadowText(g, buf, scrW - 26, scrH - 2, COL_WHITE);
  dkFont(g, DK_FONT_SMALL);
  shadowText(g, "km/h", scrW - 2, scrH - 4, COL_GREY);
  // drift angle gauge
  if (car.drifting) {
    // angle colour (P1): grey useless, green ideal 25-50, orange/red at the limit
    int deg = (int)(car.slip * 57.3f);
    uint16_t ac = deg < 10 ? COL_GREY : deg < 25 ? COL_YELLOW : deg <= 50 ? COL_GREEN : deg < 65 ? COL_ORANGE : COL_RED;
    snprintf(buf, sizeof(buf), "ANG %d", deg);
    shadowText(g, buf, scrW - 2, scrH - 20, ac);
  }

  // race / drift with rivals: place (and the nitro bar in the race)
  int zy = 27;
  if (duelKind) {
    drawDuelHud(g);
    zy = 58;
  } else if (rivals()) {
    int p = place();
    dkFont(g, DK_FONT_MED);
    g.setTextDatum(textdatum_t::top_left);
    snprintf(buf, sizeof(buf), "%d", p);
    shadowText(g, buf, 3, 27, p == 1 ? COL_YELLOW : COL_WHITE);
    dkFont(g, DK_FONT_SMALL);
    snprintf(buf, sizeof(buf), "/%d", nbots + 1);
    shadowText(g, buf, 3 + 8 * (p >= 10 ? 2 : 1) + 2, 33, COL_GREY);
    zy = 45;
  }
  if (modeDef->race && !duelKind) {
    // nitro: bottom centre, blinking when full, bright while burning
    float nf = rac[0].nitro;
    int bw = 56, bx = scrW / 2 - bw / 2, by = scrH - 7;
    uint16_t nc = car.boost ? COL_WHITE : (nf >= 1 && ((int)(time * 4) & 1)) ? COL_YELLOW : COL_CYAN;
    g.fillRect(bx - 1, by - 1, bw + 2, 5, COL_PANEL);
    g.fillRect(bx, by, (int)(bw * clampf(nf, 0, 1)), 3, nc);
    g.setTextDatum(textdatum_t::bottom_center);
    shadowText(g, "NITRO", scrW / 2, by - 2, nf > 0.02f ? nc : COL_GREY);
  }

  // drift zone: points made inside it and the stars reached so far
  if (zoneActive >= 0) {
    const ZoneDef& zd = *track.zones[zoneActive].def;
    int st3 = 0;
    while (st3 < 3 && zonePts >= zd.star[st3]) st3++;
    dkFont(g, DK_FONT_SMALL);
    g.setTextDatum(textdatum_t::top_left);
    snprintf(buf, sizeof(buf), "ZONA %lu", (unsigned long)zonePts);
    shadowText(g, buf, 3, zy, COL_YELLOW);
    for (int k = 0; k < 3; k++) drawStar(g, 7 + k * 10, zy + 14, 4, k < st3 ? COL_YELLOW : RGB(60, 60, 70));
    // bar towards the next star
    if (st3 < 3) {
      float lo = st3 ? zd.star[st3 - 1] : 0, f = (zonePts - lo) / (zd.star[st3] - lo);
      g.fillRect(3, zy + 20, 30, 2, COL_PANEL);
      g.fillRect(3, zy + 20, (int)(30 * clampf(f, 0, 1)), 2, COL_YELLOW);
    }
  }

  drawMinimap(g, 3, scrH - 31, 44, 28);
}

static void centerPanel(Canvas& g, int cx, int cy, int w, int h, uint16_t border) {
  g.fillRect(cx - w / 2, cy - h / 2, w, h, COL_PANEL);
  g.drawRect(cx - w / 2, cy - h / 2, w, h, border);
}

void Game::drawTop10(Canvas& g, int x, int y, int w, int h) {
  char buf[40];
  g.fillRect(x, y, w, h, COL_PANEL);
  g.drawRect(x, y, w, h, COL_YELLOW);
  int cx = x + w / 2;
  dkFont(g, DK_FONT_MED);
  g.setTextDatum(textdatum_t::top_center);
  g.setTextColor(COL_YELLOW);
  g.drawString("TOP 10", cx, y + 3);
  dkFont(g, DK_FONT_SMALL);
  g.setTextColor(COL_GREY);
  g.drawString(trackDef->name, cx, y + 19);
  g.setTextDatum(textdatum_t::top_left);
  static const uint16_t RC[3] = {COL_YELLOW, COL_WHITE, COL_ORANGE};
  for (int i = 0; i < 10; i++) {
    int col = i / 5, row = i % 5;
    int lx = x + 8 + col * (w / 2), ly = y + 34 + row * 15;
    if (i < top.n) {
      snprintf(buf, sizeof buf, "%2d %s %6lu", i + 1, top.e[i].ini, (unsigned long)top.e[i].score);
      g.setTextColor(i < 3 ? RC[i] : COL_CYAN);
    } else {
      snprintf(buf, sizeof buf, "%2d ---      -", i + 1);
      g.setTextColor(COL_GREY);
    }
    g.drawString(buf, lx, ly);
  }
}

void Game::drawHowTo(Canvas& g) {
  int x = 22, y = 8, w = scrW - 44, h = scrH - 16, cx = scrW / 2;
  g.fillRect(x, y, w, h, COL_PANEL);
  g.drawRect(x, y, w, h, COL_CYAN);
  dkFont(g, DK_FONT_MED);
  g.setTextDatum(textdatum_t::top_center);
  g.setTextColor(COL_CYAN);
  g.drawString("COMO JOGAR", cx, y + 3);
  dkFont(g, DK_FONT_SMALL);
  g.setTextDatum(textdatum_t::top_left);
  static const char* const L[] = {"Entre rapido na curva", "Toque no FREIO DE MAO", "Contra-esterce e acelere",
                                  "25-50 graus vale mais", "Emende drifts: x5!", "Muro ou grama: perde"};
  for (int i = 0; i < 6; i++) {
    g.setTextColor(i == 3 ? COL_GREEN : (i == 5 ? COL_RED : COL_WHITE));
    g.drawString(L[i], x + 10, y + 22 + i * 13);
  }
}

void Game::drawTitle(Canvas& g, const NetStatus& net) {
  char buf[64];
  bool blink = ((int)(time * 2.5f)) & 1;
  if (attract == 1) {  // demo: the autopilot drives, PRESS START blinks
    dkFont(g, DK_FONT_MED);
    g.setTextDatum(textdatum_t::top_left);
    g.setTextColor(COL_CAR);
    g.drawString("DRIFT", 4, 3);
    g.setTextColor(COL_YELLOW);
    g.drawString("KING", 52, 3);
    g.setTextDatum(textdatum_t::top_right);
    g.setTextColor(COL_GREY);
    g.drawString("DEMO", scrW - 4, 3);
    if (blink) {
      g.setTextDatum(textdatum_t::bottom_center);
      g.setTextColor(COL_WHITE);
      g.drawString(net.controller ? "APERTE START" : "ENTRE NO WI-FI", scrW / 2, scrH - 4);
    }
    return;
  }
  if (attract == 2) { drawTop10(g, 20, 6, scrW - 40, scrH - 12); return; }
  if (attract == 3) { drawHowTo(g); return; }
  // left: QR code card
  int qs = 74;
  int qx = 6, qy = (scrH - qs) / 2 + 4;
  g.fillRect(qx - 3, qy - 3, qs + 6, qs + 6, COL_WHITE);
  if (net.stations == 0) {
    snprintf(buf, sizeof(buf), "WIFI:T:WPA;S:%s;P:%s;;", net.ssid, net.pass);
  } else {
    snprintf(buf, sizeof(buf), "http://%s/", net.ip);
  }
  g.qrcode(buf, qx, qy, qs, 3);

  // right: info panel
  int px = qx + qs + 8, pw = scrW - px - 4;
  g.fillRect(px, 4, pw, scrH - 8, COL_PANEL);
  g.drawRect(px, 4, pw, scrH - 8, COL_CAR);
  int cx = px + pw / 2;

  dkFont(g, DK_FONT_MED);
  g.setTextDatum(textdatum_t::top_center);
  float pulse = 0.5f + 0.5f * sinf(time * 4);
  g.setTextColor(COL_CAR);
  g.drawString("DRIFT", cx - 22, 8);
  g.setTextColor(pulse > 0.5f ? COL_YELLOW : COL_ORANGE);
  g.drawString("KING", cx + 26, 8);

  dkFont(g, DK_FONT_SMALL);
  g.setTextDatum(textdatum_t::top_left);
  int ty = 30, lx = px + 5;
  if (net.stations == 0) {
    g.setTextColor(COL_CYAN);
    g.drawString("1. Escaneie ou entre", lx, ty); ty += 10;
    g.drawString("   no Wi-Fi:", lx, ty); ty += 11;
    g.setTextColor(COL_WHITE);
    g.drawString(net.ssid, lx + 6, ty); ty += 10;
    snprintf(buf, sizeof(buf), "senha: %s", net.pass);
    g.drawString(buf, lx + 6, ty); ty += 13;
    g.setTextColor(COL_GREY);
    g.drawString("2. Abra no navegador:", lx, ty); ty += 10;
    snprintf(buf, sizeof(buf), "   http://%s", net.ip);
    g.drawString(buf, lx, ty);
  } else if (!net.controller) {
    g.setTextColor(COL_GREEN);
    g.drawString("Celular no Wi-Fi!", lx, ty); ty += 13;
    g.setTextColor(COL_CYAN);
    g.drawString("Escaneie ou abra:", lx, ty); ty += 11;
    g.setTextColor(COL_WHITE);
    snprintf(buf, sizeof(buf), "http://%s", net.ip);
    g.drawString(buf, lx + 4, ty); ty += 16;
    g.setTextColor(COL_GREY);
    g.drawString("aguardando controle...", lx, ty);
  } else {
    g.setTextColor(COL_GREEN);
    g.drawString("Controle conectado!", lx, ty); ty += 16;
    g.setTextColor(pulse > 0.5f ? COL_YELLOW : COL_WHITE);
    g.drawString("Aperte START no", lx, ty); ty += 10;
    g.drawString("celular (ou botao A)", lx, ty); ty += 16;
    g.setTextColor(COL_GREY);
    g.drawString("Freio de mao = drift", lx, ty);
  }
  g.setTextColor(COL_GREY);
  g.setTextDatum(textdatum_t::bottom_center);
  snprintf(buf, sizeof(buf), "RECORDE %lu", (unsigned long)hiScore);
  g.drawString(buf, cx, scrH - 7);
}

void Game::drawFinish(Canvas& g) {
  char buf[48];
  int cx = scrW / 2, cy = scrH / 2;
  centerPanel(g, cx, cy, 196, 112, gotNewHigh ? COL_YELLOW : COL_CYAN);
  g.setTextDatum(textdatum_t::top_center);
  dkFont(g, DK_FONT_MED);
  if (playerPlace) {  // race / drift with rivals: the place, with its colour
    static const uint16_t PC[3] = {COL_YELLOW, COL_WHITE, COL_ORANGE};
    g.setTextColor(playerPlace <= 3 ? PC[playerPlace - 1] : COL_GREY);
    snprintf(buf, sizeof(buf), "%do LUGAR DE %d", playerPlace, nbots + 1);
    g.drawString(buf, cx, cy - 52);
  } else {
    g.setTextColor(COL_CYAN);
    g.drawString("FIM DE CORRIDA", cx, cy - 52);
  }
  dkFont(g, DK_FONT_BIG);
  // count-up animation
  float f = clampf(finishTimer / 1.5f, 0, 1);
  snprintf(buf, sizeof(buf), "%lu", (unsigned long)(totalScore * f));
  g.setTextColor(COL_YELLOW);
  g.drawString(buf, cx, cy - 34);
  if (soloStars >= 0 && finishTimer > 1.5f) {  // challenge stars pop in one by one
    for (int k = 0; k < 3; k++) {
      bool on = k < soloStars && finishTimer > 1.7f + k * 0.35f;
      drawStar(g, cx + 80, cy - 40 + k * 11, 5, on ? COL_YELLOW : RGB(60, 60, 70));
    }
  }
  dkFont(g, DK_FONT_SMALL);
  g.setTextColor(COL_WHITE);
  char t[16];
  fmtTime(t, sizeof(t), bestLap);
  snprintf(buf, sizeof(buf), "Melhor volta  %s", t);
  g.drawString(buf, cx, cy - 4);
  fmtTime(t, sizeof(t), raceTime);
  snprintf(buf, sizeof(buf), "Tempo total   %s", t);
  g.drawString(buf, cx, cy + 7);
  if (gotNewHigh) {
    g.setTextColor(((int)(time * 4)) & 1 ? COL_YELLOW : COL_ORANGE);
    g.drawString("** NOVO RECORDE! **", cx, cy + 21);
  } else {
    g.setTextColor(COL_GREY);
    snprintf(buf, sizeof(buf), "Recorde %lu", (unsigned long)hiScore);
    g.drawString(buf, cx, cy + 21);
  }
  if (topPending >= 0) {
    g.setTextColor(((int)(time * 3)) & 1 ? COL_YELLOW : COL_WHITE);
    snprintf(buf, sizeof(buf), "TOP 10 #%d! Iniciais no celular", topPending + 1);
    g.drawString(buf, cx, cy + 40);
  } else {
    g.setTextColor(COL_GREEN);
    g.drawString("START para correr de novo", cx, cy + 40);
  }
}

// career challenge screen: a dark studio, the rival's car turning on a
// neon disc, and his card
void Game::drawChallenge(Canvas& g) {
  float t = time - chT0;
  for (int y = 0; y < scrH; y++) {
    int k = y * 255 / scrH;
    g.drawFastHLine(0, y, scrW, RGB(18 + k / 10, 8 + k / 24, 30 + k / 8));
  }
  // the disc
  int dcx = scrW * 66 / 100, dcy = scrH * 60 / 100;
  for (int yy = -14; yy <= 14; yy++) {  // an ellipse by rows, brighter at the rim
    float f = 1 - (yy / 14.0f) * (yy / 14.0f);
    int hw = (int)(62 * sqrtf(f));
    g.drawFastHLine(dcx - hw, dcy + yy, 2 * hw + 1, RGB(40 + (int)(60 * (1 - f)), 10, 70 + (int)(50 * (1 - f))));
    g.drawPixel(dcx - hw, dcy + yy, COL_MAGENTA);
    g.drawPixel(dcx + hw, dcy + yy, COL_MAGENTA);
  }
  // the car
  Cam3D c;
  const float S = 7.5f;
  c.focal = 150;
  c.cx = (float)dcx;
  float cd = 6.6f * S, ch = 2.2f * S;
  c.pitch = atan2f(ch, cd);
  c.cy = (float)dcy;  // the car's centre sits on the disc
  c.pos = {-cd, ch, 0};
  c.yaw = 0;
  c.setup();
  CarPose pose;
  pose.scale = S;
  pose.heading = t * 0.7f + 2.3f;
  pose.lights = 1;
  pose.spinF = pose.spinR = 0;
  Fog none;
  car3d::drawModel(g, c, CAR_MODELS[chModel], 0, pose, chPaint, false, none);
  // the card
  int a = t < 0.4f ? (int)(t / 0.4f * 100) : 100;  // slides in
  int x0 = -110 + a * 113 / 100;
  dkFont(g, DK_FONT_SMALL);
  g.setTextDatum(textdatum_t::top_left);
  shadowText(g, chTop, x0, 6, COL_YELLOW);
  dkFont(g, DK_FONT_MED);
  shadowText(g, chName, x0, 18, COL_WHITE);
  dkFont(g, DK_FONT_SMALL);
  shadowText(g, chSub, x0, 36, COL_CYAN);
  // the line, wrapped in up to 2 rows under the disc
  const char* p = chLine;
  int row = 0;
  while (*p && row < 2) {
    char buf[40];
    int n = 0, cut = 0;
    while (p[n] && n < 39) { if (p[n] == ' ') cut = n; n++; }
    if (p[n] && cut > 0) n = cut;
    memcpy(buf, p, n);
    buf[n] = 0;
    shadowText(g, buf, 4, scrH - 24 + row * 11, COL_WHITE);
    p += n;
    while (*p == ' ') p++;
    row++;
  }
}

void Game::render(Canvas& g, const NetStatus& net) {
  scrW = g.width();
  scrH = g.height();
  if (st == ST_TITLE && chOn) {
    drawChallenge(g);
    drawWipe(g);
    if (scanlineFx) scanlines(g);
    return;
  }
  drawWorld3D(g);
  renderOverlay(g, net);
  drawWipe(g);
  if (scanlineFx) scanlines(g);
  dkProf.mark(PF_HUD);
}

void Game::renderOverlay(Canvas& g, const NetStatus& net) {
  if (phOn) return;  // G11: the photo is the scene alone
  if (rpOn) {  // G11: a TV replay: letterbox, the red dot, the camera
    g.fillRect(0, 0, scrW, 11, COL_BLACK);
    g.fillRect(0, scrH - 11, scrW, 11, COL_BLACK);
    dkFont(g, DK_FONT_SMALL);
    g.setTextDatum(textdatum_t::middle_left);
    if (((int)(time * 2)) & 1) g.fillCircle(7, 5, 3, COL_RED);
    g.setTextColor(COL_WHITE);
    g.drawString("REPLAY", 14, 5);
    static const char* CAMS[4] = {"TV 1", "TV 2", "HELI", "CAM 4"};
    g.setTextDatum(textdatum_t::middle_right);
    g.setTextColor(COL_GREY);
    g.drawString(CAMS[rpCamType & 3], scrW - 4, 5);
    g.setTextDatum(textdatum_t::middle_center);
    g.setTextColor(COL_YELLOW);
    char buf[32];
    if (rpBestScore) snprintf(buf, sizeof(buf), "MELHOR DRIFT  %lu", (unsigned long)rpBestScore);
    else snprintf(buf, sizeof(buf), "OS ULTIMOS SEGUNDOS");
    g.drawString(buf, scrW / 2, scrH - 5);
    return;
  }
  switch (st) {
    case ST_TITLE:
      if (chOn) { drawChallenge(g); return; }
      drawTitle(g, net);
      return;
    case ST_FINISH:
      if (finishTimer > 0.6f) { if (duelKind) drawDuelPanel(g, true); else drawFinish(g); return; }
      break;
    default:
      break;
  }
  drawHud(g);

  if (st == ST_COUNTDOWN && heatPause > 0) {
    drawDuelPanel(g, false);
  } else if (st == ST_COUNTDOWN) {
    char buf[4];
    int n = (int)ceilf(cdTime);
    snprintf(buf, sizeof(buf), "%d", n);
    // G9: each number lands with a punch (the panel shrinks into place), 3 red, 2 yellow, 1 green
    float ph = cdTime - floorf(cdTime);
    if (ph <= 0) ph = 1;
    float k = ph > 0.75f ? 1 + 2.0f * (ph - 0.75f) : 1;
    uint16_t cc = n >= 3 ? COL_RED : n == 2 ? COL_YELLOW : COL_GREEN;
    centerPanel(g, scrW / 2, scrH / 2, (int)(46 * k), (int)(40 * k), cc);
    dkFont(g, DK_FONT_BIG);
    g.setTextDatum(textdatum_t::middle_center);
    g.setTextColor(cc);
    g.drawString(buf, scrW / 2, scrH / 2 + 1);
  } else if (st == ST_PAUSED) {
    centerPanel(g, scrW / 2, scrH / 2, 180, 44, COL_RED);
    dkFont(g, DK_FONT_MED);
    g.setTextDatum(textdatum_t::middle_center);
    g.setTextColor(COL_RED);
    g.drawString("PAUSADO", scrW / 2, scrH / 2 - 8);
    dkFont(g, DK_FONT_SMALL);
    g.setTextColor(COL_WHITE);
    g.drawString("reconecte o controle", scrW / 2, scrH / 2 + 10);
  }

  // G9: the banked combo rises out of the car and fades
  if (popT > 0 && st != ST_TITLE) {
    char buf[24];
    float u = 1 - popT;
    int y = scrH / 2 - 4 - (int)(u * 30);
    uint16_t pc = popT > 0.5f ? COL_YELLOW : popT > 0.25f ? COL_ORANGE : COL_GREY;
    dkFont(g, DK_FONT_MED);
    g.setTextDatum(textdatum_t::middle_center);
    snprintf(buf, sizeof(buf), "+%lu", (unsigned long)popVal);
    shadowText(g, buf, scrW / 2 + 40, y, pc);
    dkFont(g, DK_FONT_SMALL);
    snprintf(buf, sizeof(buf), "x%.1f", popMult);
    shadowText(g, buf, scrW / 2 + 40, y + 12, pc);
  }

  if (bannerT > 0 && bannerTxt[0]) {
    dkFont(g, DK_FONT_MED);
    g.setTextDatum(textdatum_t::middle_center);
    int w = (int)strlen(bannerTxt) * 9 + 14;
    int y = scrH / 2 + 26;
    // G9: slides in from the left, out to the right
    float el = bannerDur - bannerT;
    int dx = el < 0.12f ? -(int)((1 - el / 0.12f) * (scrW / 2 + w / 2))
           : bannerT < 0.1f ? (int)((1 - bannerT / 0.1f) * (scrW / 2 + w / 2)) : 0;
    int cx = scrW / 2 + dx;
    g.fillRect(cx - w / 2, y - 10, w, 20, COL_PANEL);
    g.fillRect(cx - w / 2, y - 10, 3, 20, bannerCol);
    g.setTextColor(bannerCol);
    g.drawString(bannerTxt, cx, y);
  }
}

// G9: a diagonal curtain wipes off the screen on every scene change (start, title, finish)
void Game::drawWipe(Canvas& g) {
  if (wipeT <= 0) return;
  float p = wipeT / 0.45f;  // 1 -> 0
  const int BANDS = 9;
  int bh = scrH / BANDS + 1;
  for (int i = 0; i < BANDS; i++) {
    float c = clampf(p * 1.6f - i * 0.07f, 0, 1);
    if (c <= 0) continue;
    int w = (int)(c * (scrW + 24));
    int x = scrW - w;
    int y = i * bh;
    uint16_t col = (i & 1) ? COL_PANEL : 0x0000;
    // skewed edge: a triangle sticking out of each band
    g.fillRect(x, y, w, bh, col);
    g.fillTriangle(x, y, x, y + bh, x - 12, y + bh, col);
    g.drawLine(x, y, x - 12, y + bh - 1, COL_YELLOW);
  }
}
