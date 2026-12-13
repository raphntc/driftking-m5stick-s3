// DriftKing - 2D top-down drift game core.
#include "game.h"
#include <math.h>
#include <string.h>
#include <stdio.h>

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

// Palette
static const uint16_t COL_WHITE = RGB(255, 255, 255);
static const uint16_t COL_BLACK = RGB(0, 0, 0);
static const uint16_t COL_YELLOW = RGB(255, 214, 0);
static const uint16_t COL_ORANGE = RGB(255, 140, 0);
static const uint16_t COL_RED = RGB(255, 50, 50);
static const uint16_t COL_CYAN = RGB(0, 220, 255);
static const uint16_t COL_PANEL = RGB(16, 18, 28);
static const uint16_t COL_GREY = RGB(150, 150, 160);
static const uint16_t COL_CAR = RGB(255, 60, 90);
static const uint16_t COL_GREEN = RGB(60, 230, 90);

static const uint16_t MULT_COL[6] = {COL_WHITE, COL_WHITE, COL_CYAN, COL_GREEN, COL_YELLOW, COL_ORANGE};

// ============================================================ track
static V2 catmull(const V2& p0, const V2& p1, const V2& p2, const V2& p3, float t) {
  float t2 = t * t, t3 = t2 * t;
  return {0.5f * ((2 * p1.x) + (-p0.x + p2.x) * t + (2 * p0.x - 5 * p1.x + 4 * p2.x - p3.x) * t2 +
                  (-p0.x + 3 * p1.x - 3 * p2.x + p3.x) * t3),
          0.5f * ((2 * p1.y) + (-p0.y + p2.y) * t + (2 * p0.y - 5 * p1.y + 4 * p2.y - p3.y) * t2 +
                  (-p0.y + 3 * p1.y - 3 * p2.y + p3.y) * t3)};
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
    for (int k = 0; k < 64 && n < MAXP; k++) {
      V2 p = catmull(p0, p1, p2, p3, k / 64.0f);
      if (first) { c[n++] = p; last = p; first = false; continue; }
      float d = lenv(p - last);
      acc += d;
      if (acc >= SPACING) { c[n++] = p; acc = 0; }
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
    len += lenv(c[(i + 1) % n] - c[i]);
    if (c[i].x < minX) minX = c[i].x;
    if (c[i].y < minY) minY = c[i].y;
    if (c[i].x > maxX) maxX = c[i].x;
    if (c[i].y > maxY) maxY = c[i].y;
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
  setMode(0);
  setTrack(0);
  st = ST_TITLE;
}

bool Game::setTrack(int idx) {
  if (idx < 0 || idx >= NUM_TRACKS) return false;
  trackIdx = idx;
  trackDef = &TRACKS[idx];
  track.build(*trackDef);
  resetCar();
  cam = car.pos;
  camYaw = car.heading;
  skidCount = 0;
  return true;
}

bool Game::setMode(int idx) {
  if (idx < 0 || idx >= NUM_MODES) return false;
  modeIdx = idx;
  modeDef = &MODES[idx];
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
  skidCount = skidHead = 0;
  for (int k = 0; k < MAX_SMOKE; k++) smoke[k].life = 0;
}

void Game::start() {
  resetCar();
  cam = car.pos;
  camYaw = car.heading;
  pendingScore = 0;
  totalScore = 0;
  multiplier = 1;
  chainTime = calmTime = driftTime = 0;
  lapNo = 1;
  raceTime = lapStart = bestLap = lastLap = 0;
  halfway = false;
  gotNewHigh = false;
  cdTime = 3.0f;
  lastCdShown = 4;
  bannerT = 0;
  st = ST_COUNTDOWN;
}

void Game::pause(bool p) {
  if (p && (st == ST_RACE || st == ST_COUNTDOWN)) st = ST_PAUSED;
  else if (!p && st == ST_PAUSED) { st = ST_COUNTDOWN; cdTime = 3.0f; lastCdShown = 4; }
}

void Game::toTitle() {
  resetCar();
  pendingScore = 0;
  bannerT = 0;
  st = ST_TITLE;
}

int Game::speedKmh() const { return (int)(car.speed * 0.94f + 0.5f); }

void Game::banner(const char* txt, uint16_t col, float t) {
  strncpy(bannerTxt, txt, sizeof(bannerTxt) - 1);
  bannerTxt[sizeof(bannerTxt) - 1] = 0;
  bannerCol = col;
  bannerT = t;
}

// ------------------------------------------------------------ physics
void Game::physics(Car& c, const Input& in, float dt, bool player) {
  const float MAXV = 215.0f;   // px/s  (~200 km/h)
  const float ACC = 210.0f;
  const float BRK = 420.0f;
  const float REV_MAX = 60.0f;

  // surface under the car
  float tt;
  c.seg = track.nearest(c.pos, c.seg, c.lat, tt);
  c.onGrass = fabsf(c.lat) > track.halfW + track.curbW * 0.6f;

  // ---- steering (rotates heading, velocity stays in world frame)
  float ch = cosf(c.heading), sh = sinf(c.heading);
  float fwd0 = c.vel.x * ch + c.vel.y * sh;
  float sp = fabsf(fwd0);
  float auth = clampf(sp / 50.0f, 0, 1) * (1.0f - 0.30f * clampf((sp - 120.0f) / 100.0f, 0, 1));
  float yaw = in.steer * 3.0f * auth * (fwd0 >= 0 ? 1.0f : -1.0f);
  if (c.drifting) yaw *= 1.2f;
  c.heading = wrapAngle(c.heading + yaw * dt);
  c.steerVis += (in.steer - c.steerVis) * clampf(12 * dt, 0, 1);

  // ---- decompose velocity in the (new) car frame
  ch = cosf(c.heading); sh = sinf(c.heading);
  V2 Fw(ch, sh), Rt(-sh, ch);
  float fwd = dot(c.vel, Fw);
  float lat = dot(c.vel, Rt);

  // ---- longitudinal forces
  float grassMul = c.onGrass ? 0.55f : 1.0f;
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
    grip = 3.0f - 1.4f * t + (fabsf(in.steer) < 0.1f ? 0.8f : 0);
  }
  else grip = 9.0f;
  if (slipNow > 1.2f) grip = fmaxf(grip, 5.0f);  // spinning: tyres scrub hard
  if (c.onGrass) grip *= 0.7f;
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

  // ---- barriers
  c.seg = track.nearest(c.pos, c.seg, c.lat, tt);
  float limit = track.wallOff - 5.0f;
  if (fabsf(c.lat) > limit) {
    float s = c.lat > 0 ? 1.0f : -1.0f;
    V2 nm = track.nrm[c.seg] * (1 - tt) + track.nrm[(c.seg + 1) % track.n] * tt;
    c.pos -= nm * ((fabsf(c.lat) - limit) * s);
    float vn = dot(c.vel, nm);
    if (vn * s > 0) {
      c.vel -= nm * (vn * 1.35f);
      c.vel = c.vel * 0.80f;
      if (player && fabsf(vn) > 45 && crashCooldown <= 0) {
        crashCooldown = 0.6f;
        emit(EV_CRASH);
        if (pendingScore > 0) {
          pendingScore = 0;
          multiplier = 1;
          chainTime = 0;
          emit(EV_WIPE);
          banner("BATEU!", COL_RED, 1.2f);
        }
      }
    }
    c.lat = s * limit;
    c.speed = lenv(c.vel);
  }

  // ---- fx
  addSkid(c);
  if ((c.drifting || (in.handbrake && c.speed > 40)) && !c.onGrass) {
    smokeAcc += dt * (12.0f + c.speed * 0.12f);
    while (smokeAcc > 1) {
      smokeAcc -= 1;
      V2 rr = c.pos - Fw * 6.0f + Rt * ((frand() - 0.5f) * 8.0f);
      spawnSmoke(rr, c.vel * 0.15f);
    }
  }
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
    skidHead = (skidHead + 1) % MAX_SKID;
    if (skidCount < MAX_SKID) skidCount++;
    *last[w] = now[w];
  }
}

void Game::spawnSmoke(const V2& p, const V2& v) {
  Smoke& s = smoke[smokeHead];
  smokeHead = (smokeHead + 1) % MAX_SMOKE;
  s.x = p.x; s.y = p.y;
  s.vx = v.x + (frand() - 0.5f) * 20; s.vy = v.y + (frand() - 0.5f) * 20;
  s.life = 1.0f;
  s.r = 1.5f + frand();
}

// ------------------------------------------------------------ autopilot
// Used for the attract-mode demo on the title screen and for tests.
void Game::autopilot(const Car& c, Input& out) {
  int n = track.n;
  int look = 3 + (int)(c.speed / 28.0f);
  V2 target = track.c[(c.seg + look) % n];
  V2 d = target - c.pos;
  float want = atan2f(d.y, d.x);
  float diff = wrapAngle(want - c.heading);
  // curvature ahead
  V2 t0 = track.c[(c.seg + 2) % n] - track.c[c.seg];
  V2 t1 = track.c[(c.seg + 14) % n] - track.c[(c.seg + 12) % n];
  float bend = fabsf(wrapAngle(atan2f(t1.y, t1.x) - atan2f(t0.y, t0.x)));

  out.steer = clampf(diff * 2.4f, -1, 1);
  out.throttle = 1.0f;
  out.brake = 0;
  out.handbrake = false;
  if (bend > 0.9f && c.speed > 150) { out.throttle = 0; out.brake = 0.6f; }
  if (bend > 0.6f && c.speed > 110 && !c.drifting) out.handbrake = true;
  if (c.slip > 0.75f) out.throttle = 0.3f;  // don't spin
}

// ------------------------------------------------------------ scoring
void Game::scoring(float dt) {
  const Car& c = car;
  bool scoringDrift = c.drifting && c.speed > 50 && !c.onGrass && c.slip > 0.18f && c.slip < 1.4f;
  if (scoringDrift) {
    float deg = c.slip * 57.3f;
    if (modeDef->driftScoring) pendingScore += c.speed * deg * 0.045f * multiplier * dt;
    chainTime += dt;
    driftTime += dt;
    calmTime = 0;
    int m = 1 + (int)(chainTime / 2.5f);
    if (m > 5) m = 5;
    if (m > multiplier) {
      multiplier = m;
      emit(EV_MULT);
    }
  } else if (pendingScore > 0) {
    calmTime += dt;
    if (c.onGrass) {
      pendingScore = 0;
      multiplier = 1;
      chainTime = 0;
      emit(EV_WIPE);
      banner("FORA DA PISTA", COL_RED, 1.2f);
    } else if (c.slip >= 1.4f && c.speed > 20) {
      pendingScore = 0;
      multiplier = 1;
      chainTime = 0;
      emit(EV_WIPE);
      banner("RODOU!", COL_RED, 1.2f);
    } else if (calmTime > 1.2f) {
      lastBanked = (uint32_t)pendingScore;
      totalScore += lastBanked;
      emit(EV_BANK);
      if (lastBanked > 6000) banner("INSANO!", COL_ORANGE, 1.2f);
      else if (lastBanked > 2500) banner("DRIFT MONSTRO!", COL_YELLOW, 1.1f);
      else if (lastBanked > 800) banner("BELO DRIFT!", COL_GREEN, 1.0f);
      pendingScore = 0;
      multiplier = 1;
      chainTime = 0;
    }
  } else {
    multiplier = 1;
    chainTime = 0;
  }
}

// ------------------------------------------------------------ update
void Game::update(float dt, const Input& inRaw) {
  time += dt;
  if (bannerT > 0) bannerT -= dt;
  if (crashCooldown > 0) crashCooldown -= dt;

  Input in = inRaw;
  bool player = true;
  switch (st) {
    case ST_TITLE:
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
  physics(car, in, dt, player);

  if (st == ST_RACE) {
    scoring(dt);
    int n = track.n;
    if (car.seg > n * 2 / 5 && car.seg < n * 3 / 5) halfway = true;
    if (halfway && prevSeg > n * 9 / 10 && car.seg < n / 10) {
      float lt = raceTime - lapStart;
      lastLap = lt;
      if (bestLap == 0 || lt < bestLap) bestLap = lt;
      lapStart = raceTime;
      halfway = false;
      if (lapNo >= laps()) {
        if (pendingScore > 0) { lastBanked = (uint32_t)pendingScore; totalScore += lastBanked; pendingScore = 0; }
        if (totalScore > hiScore) { hiScore = totalScore; gotNewHigh = true; }
        st = ST_FINISH;
        finishTimer = 0;
        emit(EV_FINISH);
      } else {
        lapNo++;
        emit(EV_LAP);
        banner(lapNo == laps() ? "ULTIMA VOLTA" : "VOLTA!", COL_CYAN, 1.2f);
      }
    }
  } else {
    pendingScore = 0;
  }
  if (st == ST_FINISH) finishTimer += dt;

  // smoke
  for (int i = 0; i < MAX_SMOKE; i++) {
    Smoke& s = smoke[i];
    if (s.life <= 0) continue;
    s.life -= dt * 1.3f;
    s.x += s.vx * dt; s.y += s.vy * dt;
    s.vx *= 0.96f; s.vy *= 0.96f;
    s.r += dt * 7.0f;
  }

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
  g.fillCircle((int)(ox + (car.pos.x - track.minX) * s), (int)(oy + (car.pos.y - track.minY) * s), 2, COL_CAR);
}

static void fmtTime(char* buf, size_t n, float t) {
  int ms = (int)(t * 1000);
  snprintf(buf, n, "%d:%02d.%d", ms / 60000, (ms / 1000) % 60, (ms / 100) % 10);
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
    uint16_t mc = MULT_COL[multiplier];
    dkFont(g, DK_FONT_MED);
    g.setTextDatum(textdatum_t::top_center);
    snprintf(buf, sizeof(buf), "+%lu", (unsigned long)pendingScore);
    shadowText(g, buf, scrW / 2, 4, car.drifting ? COL_YELLOW : COL_WHITE);
    dkFont(g, DK_FONT_SMALL);
    snprintf(buf, sizeof(buf), "DRIFT x%d", multiplier);
    shadowText(g, buf, scrW / 2, 21, mc);
    // chain bar towards next multiplier
    if (multiplier < 5) {
      float f = fmodf(chainTime, 2.5f) / 2.5f;
      g.fillRect(scrW / 2 - 20, 31, 40, 3, COL_PANEL);
      g.fillRect(scrW / 2 - 20, 31, (int)(40 * f), 3, mc);
    }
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
    snprintf(buf, sizeof(buf), "ANG %d", (int)(car.slip * 57.3f));
    shadowText(g, buf, scrW - 2, scrH - 20, COL_ORANGE);
  }

  drawMinimap(g, 3, scrH - 31, 44, 28);
}

static void centerPanel(Canvas& g, int cx, int cy, int w, int h, uint16_t border) {
  g.fillRect(cx - w / 2, cy - h / 2, w, h, COL_PANEL);
  g.drawRect(cx - w / 2, cy - h / 2, w, h, border);
}

void Game::drawTitle(Canvas& g, const NetStatus& net) {
  char buf[64];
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
  g.setTextColor(COL_CYAN);
  g.drawString("FIM DE CORRIDA", cx, cy - 52);
  dkFont(g, DK_FONT_BIG);
  // count-up animation
  float f = clampf(finishTimer / 1.5f, 0, 1);
  snprintf(buf, sizeof(buf), "%lu", (unsigned long)(totalScore * f));
  g.setTextColor(COL_YELLOW);
  g.drawString(buf, cx, cy - 34);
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
  g.setTextColor(COL_GREEN);
  g.drawString("START para correr de novo", cx, cy + 40);
}

void Game::render(Canvas& g, const NetStatus& net) {
  scrW = g.width();
  scrH = g.height();
  drawWorld3D(g);
  renderOverlay(g, net);
  dkProf.mark(PF_HUD);
}

void Game::renderOverlay(Canvas& g, const NetStatus& net) {
  switch (st) {
    case ST_TITLE:
      drawTitle(g, net);
      return;
    case ST_FINISH:
      if (finishTimer > 0.6f) { drawFinish(g); return; }
      break;
    default:
      break;
  }
  drawHud(g);

  if (st == ST_COUNTDOWN) {
    char buf[4];
    snprintf(buf, sizeof(buf), "%d", (int)ceilf(cdTime));
    centerPanel(g, scrW / 2, scrH / 2, 46, 40, COL_YELLOW);
    dkFont(g, DK_FONT_BIG);
    g.setTextDatum(textdatum_t::middle_center);
    g.setTextColor(COL_YELLOW);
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

  if (bannerT > 0 && bannerTxt[0]) {
    dkFont(g, DK_FONT_MED);
    g.setTextDatum(textdatum_t::middle_center);
    int w = (int)strlen(bannerTxt) * 9 + 14;
    int y = scrH / 2 + 26;
    g.fillRect(scrW / 2 - w / 2, y - 10, w, 20, COL_PANEL);
    g.setTextColor(bannerCol);
    g.drawString(bannerTxt, scrW / 2, y);
  }
}
