// DriftKing - Mp4 traffic (MAPAS.md 2): civil cars riding the lanes near the
// player. Cheap: no physics, a position along the lap and a lane offset. They
// follow each other, change lanes with the blinker, stop at red lights, and
// come back ahead of the player when he leaves them behind. Deterministic: one
// seed per run, so the ghost stays valid.
//
// Scoring: a close pass while drifting (a graze) gives points and +0.5 on the
// multiplier, 3 in one combo is a weave; touching a car halves the combo and a
// real hit ends it.
#include "game.h"
#include "palette.h"
#include "scenery.h"
#include <string.h>
#ifdef DK_HOST_SIM
#include <stdio.h>
#include <stdlib.h>
#endif

static inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static inline float dot(const V2& a, const V2& b) { return a.x * b.x + a.y * b.y; }
static inline float len2(const V2& a) { return a.x * a.x + a.y * a.y; }
static inline float lenv(const V2& a) { return sqrtf(len2(a)); }


static const TCol TRAF_COLS[8] = {{236, 236, 232}, {176, 180, 188}, {40, 60, 120}, {170, 40, 36},
                                  {214, 196, 150}, {34, 34, 38}, {60, 110, 70}, {236, 190, 30}};

void Game::trafficSize(int kind, float& hl, float& hw, float& h) {
  switch (kind) {
    case TK_SEDAN: hl = 8.2f; hw = 3.6f; h = 5.4f; break;
    case TK_VAN: hl = 8.4f; hw = 3.8f; h = 8.0f; break;
    case TK_BUS: hl = 20.0f; hw = 4.6f; h = 12.0f; break;
    case TK_TRUCK: hl = 18.0f; hw = 4.5f; h = 11.0f; break;
    default: hl = 7.2f; hw = 3.5f; h = 5.6f; break;
  }
}

float Game::trafRnd() {
  trafSeed = trafSeed * 1664525u + 1013904223u;
  return (trafSeed >> 8) / 16777216.0f;
}

float Game::progressS(const Car& c) const { return track.sd[c.seg]; }

static float laneOff(const Track& tk, int seg, int lane) {
  return (lane ? -1.0f : 1.0f) * tk.halfWAt(seg) * 0.45f;  // lane 0 left, 1 right
}

void Game::trafficPlace(TrafficCar& t, float s, int lane) {
  t.on = true;
  t.s = s;
  float r = trafRnd();
  t.kind = r < 0.38f ? TK_HATCH : r < 0.7f ? TK_SEDAN : r < 0.84f ? TK_VAN : r < 0.93f ? TK_BUS : TK_TRUCK;
  t.col = (uint8_t)(trafRnd() * 8) & 7;
  float kmh = t.kind >= TK_BUS ? 32 + trafRnd() * 14 : 38 + trafRnd() * 32;
  t.vWant = kmh / 0.94f;
  t.v = t.vWant;
  t.blinkT = 0;
  t.grazed = t.touched = false;
  t.prevAlong = -1e9f;
  t.braking = false;
  // seg from the distance
  float L = track.len;
  float sw = fmodf(s, L);
  if (sw < 0) sw += L;
  int i = 0;
  while (i < track.n - 1 && track.sd[i + 1] <= sw) i++;
  t.seg = i;
  t.off = t.offT = laneOff(track, i, lane);
  trafficPose(t);  // the position and heading are read before the next step
}

// place the car on the road from its distance and lateral offset
void Game::trafficPose(TrafficCar& t) {
  const float L = track.len;
  float sw = fmodf(t.s, L);
  if (sw < 0) sw += L;
  int i = t.seg;
  for (int g = 0; g < track.n && !(track.sd[i] <= sw && (i == track.n - 1 || track.sd[i + 1] > sw)); g++) i = (i + 1) % track.n;
  t.seg = i;
  int j = (i + 1) % track.n;
  float segL = (j ? track.sd[j] : L) - track.sd[i];
  float u = segL > 0 ? (sw - track.sd[i]) / segL : 0;
  V2 nm = track.nrm[i] * (1 - u) + track.nrm[j] * u;
  t.pos = track.c[i] + (track.c[j] - track.c[i]) * u + nm * t.off;
  V2 d = track.c[j] - track.c[i];
  t.heading = atan2f(d.y, d.x) - clampf((t.offT - t.off) * 0.04f, -0.25f, 0.25f) * (t.v > 5 ? 1 : 0);
}

void Game::trafficStart() {
  ntraf = 0;
  for (int k = 0; k < MAX_TRAFFIC; k++) traf[k].on = false;
  if (!modeDef->traffic || !TRACKS[trackIdx].lanes || duelKind) return;
  ntraf = modeDef->traffic >= 2 ? 8 : 4;
  trafSeed = 0x9e3779b9u ^ (uint32_t)(trackIdx * 977 + modeIdx * 131);
  float ps = progressS(car);
  for (int k = 0; k < ntraf; k++) trafficPlace(traf[k], ps + 260 + k * (modeDef->traffic >= 2 ? 95 : 170), k & 1);
}

// how far the player is along a traffic car's direction (+ = ahead of it)
static float alongOf(const TrafficCar& t, const V2& p) {
  return (p.x - t.pos.x) * cosf(t.heading) + (p.y - t.pos.y) * sinf(t.heading);
}

void Game::trafficStep(float dt) {
  if (!ntraf) return;
  const float L = track.len;
  float ps = progressS(car);
  for (int k = 0; k < ntraf; k++) {
    TrafficCar& t = traf[k];
    // unwrap against the player: keep s within half a lap of him
    while (t.s - ps > L * 0.5f) t.s -= L;
    while (t.s - ps < -L * 0.5f) t.s += L;
    // left far behind (or too far ahead): back ahead of the player, out of sight
    if (t.s - ps < -160 || t.s - ps > 1100) {
      float at = ps + 420 + trafRnd() * 380;
      int lane = trafRnd() < 0.5f ? 0 : 1;
      bool clear = true;
      for (int o = 0; o < ntraf; o++)
        if (o != k && traf[o].on && fabsf(traf[o].s - at) < 60) clear = false;
      if (clear) trafficPlace(t, at, lane);
      else t.s = ps - 150;  // try again next frame
      continue;
    }
    // the car ahead in the same lane: follow it or change lane
    float vT = t.vWant, gapAhead = 1e9f;
    int ahead = -1;
    for (int o = 0; o < ntraf; o++) {
      if (o == k) continue;
      const TrafficCar& u = traf[o];
      float ds = u.s - t.s;
      if (ds > 0 && ds < gapAhead && fabsf(u.off - t.offT) < 9) { gapAhead = ds; ahead = o; }
    }
    float hl, hw, hh;
    trafficSize(t.kind, hl, hw, hh);
    // the racers in front of it, in its lane (a spun car, a slow drifter)
    for (int o = 0; o <= nbots; o++) {
      const Car& rc = o == 0 ? car : bots[o - 1];
      float al = alongOf(t, rc.pos);
      float sd = -(rc.pos.x - t.pos.x) * sinf(t.heading) + (rc.pos.y - t.pos.y) * cosf(t.heading);
      if (al > 0 && fabsf(sd) < hw + 6 && al < 90) {
        float gap = al - hl - 9;
        if (gap < gapAhead) { gapAhead = gap; vT = fminf(vT, fmaxf(0.0f, gap - 6) * 1.6f); }
      }
    }
    if (ahead >= 0 && gapAhead < 34 + hl * 2.2f) {
      vT = fminf(vT, traf[ahead].v * 0.9f);
      if (gapAhead < 20 + hl * 2) vT = 0;
      if (t.blinkT <= 0 && trafRnd() < dt * 0.8f) t.blinkT = 1.0f;  // wants to overtake
    } else if (t.blinkT <= 0 && trafRnd() < dt * 0.04f) {
      t.blinkT = 1.0f;
    }
    // red light ahead (Centro): stop before the line
    float stop = lightStopDist(t.s);
    if (stop >= 0 && stop < 70) vT = stop < 18 + hl ? 0 : fminf(vT, (stop - 18 - hl) * 1.4f);
    for (int q = 0; q < track.nlive; q++) {  // Mp7: the container over its lane
      int side;
      float cy;
      if (track.live[q].kind != LIVE_CRANE || (liveT(q) < 0 || liveT(q) > 8.5f)) continue;
      craneDown(q, side, cy);
      float d = track.sd[track.live[q].seg] - fmodf(t.s, track.len);
      if (d < -track.len * 0.5f) d += track.len;
      if (t.offT * side > 0 && d > 0 && d < 90) {
        vT = fminf(vT, fmaxf(0.0f, d - 24 - hl) * 1.4f);
        if (t.blinkT <= 0) t.blinkT = 0.6f;  // and tries the other lane
      }
    }
    if (t.blinkT > 0) {
      t.blinkT -= dt;
      if (t.blinkT <= 0) {
        // the other lane must be free alongside
        float other = -t.offT;
        bool free = true;
        for (int o = 0; o < ntraf; o++)
          if (o != k && fabsf(traf[o].s - t.s) < 40 && fabsf(traf[o].off - other) < 9) free = false;
        if (free) t.offT = other;
      }
    }
    t.braking = vT < t.v - 2;
    t.v += clampf(vT - t.v, -90 * dt, 30 * dt);
    if (t.v < 0) t.v = 0;
    t.s += t.v * dt;
    t.off += clampf(t.offT - t.off, -10 * dt, 10 * dt);
    trafficPose(t);
  }
  // grazes: the player passes a car sideways, close, without touching it
  bool sd = car.drifting && car.speed > 50 && !car.onGrass && car.slip > 0.18f && car.slip < 1.4f;
  for (int k = 0; k < ntraf; k++) {
    TrafficCar& t = traf[k];
    float hl, hw, hh;
    trafficSize(t.kind, hl, hw, hh);
    float along = alongOf(t, car.pos);
    float side = -(car.pos.x - t.pos.x) * sinf(t.heading) + (car.pos.y - t.pos.y) * cosf(t.heading);
    float gap = fabsf(side) - hw - 3.6f;  // space between the bodies
    if (t.prevAlong < hl && along >= hl && !t.grazed && !t.touched && sd && st == ST_RACE && gap < 7.0f && gap > -1.0f) {
      t.grazed = true;
      cur.grazes++;
      runSt.grazes++;
      if (modeDef->driftScoring) pendingScore += 250.0f * multiplier;
      addMult(0.5f);
      emit(EV_GRAZE);
      if (cur.grazes == 3) {
        runSt.weaves++;
        if (modeDef->driftScoring) pendingScore += 1500.0f * multiplier;
        emit(EV_WEAVE);
        banner("COSTURA!", COL_MAGENTA, 1.2f);
      } else {
        banner("RASPAO!", COL_CYAN, 0.8f);
      }
    }
    t.prevAlong = along;
  }
}

// circles along each body; the traffic car is heavy and barely moves
void Game::trafficCollide(Car& c, bool player) {
  if (!ntraf) return;
  const float R = 3.8f, OFF = 4.4f;
  V2 fc(cosf(c.heading), sinf(c.heading));
  for (int k = 0; k < ntraf; k++) {
    TrafficCar& t = traf[k];
    V2 dct = t.pos - c.pos;
    if (len2(dct) > 40.0f * 40.0f) continue;
    float hl, hw, hh;
    trafficSize(t.kind, hl, hw, hh);
    V2 ft(cosf(t.heading), sinf(t.heading));
    int nt = hl > 12 ? 4 : 2;
    float best = 0;
    V2 nrm, pa;
    for (int i = -1; i <= 1; i += 2)
      for (int q = 0; q < nt; q++) {
        float at = nt == 2 ? (q ? 1 : -1) * (hl - hw) : -hl + hw + (2 * hl - 2 * hw) * q / (nt - 1);
        V2 ca = c.pos + fc * (OFF * i), cb = t.pos + ft * at;
        V2 d = cb - ca;
        float l = lenv(d);
        float pen = R + hw - l;
        if (pen > best && l > 1e-3f) { best = pen; nrm = d * (1.0f / l); pa = ca; }
      }
    if (best <= 0) continue;
    c.pos -= nrm * best;
    V2 tv = ft * t.v;
    float vn = dot(tv - c.vel, nrm);
    if (vn >= 0) continue;
    float j = -(1.0f + 0.25f) * vn;
    c.vel -= nrm * j;
    V2 ra = pa - c.pos;
    c.yawRate -= (ra.x * nrm.y - ra.y * nrm.x) * j * 0.010f;
    c.speed = lenv(c.vel);
    t.v *= 0.6f;  // the civil car brakes
    t.touched = true;
    if (!player || st != ST_RACE) continue;
#ifdef DK_HOST_SIM
    if (getenv("DKTRAF") && -vn > 12 && crashCooldown <= 0)
      printf("    traf t=%.1f vn %.0f car v %.0f slip %.2f drift %d lat %.1f | tk %d s-ps %.0f along %.1f side %.1f tv %.0f\n", time, -vn, c.speed, c.slip, c.drifting, c.lat,
             t.kind, t.s - progressS(c), alongOf(t, c.pos), -(c.pos.x - t.pos.x) * sinf(t.heading) + (c.pos.y - t.pos.y) * cosf(t.heading), t.v);
#endif
    if (-vn > 60 && crashCooldown <= 0) {  // a real hit: the combo is over and the car spins
      crashCooldown = 0.6f;
      runSt.trafficHits++;
      c.yawRate += (dot(nrm, V2(-fc.y, fc.x)) > 0 ? -1.0f : 1.0f) * 3.0f;
      emit(EV_CRASH);
      if (pendingScore > 0) {
        resetChain();
        emit(EV_WIPE);
      }
      banner("BATEU NO TRANSITO!", COL_RED, 1.2f);
    } else if (-vn > 12 && crashCooldown <= 0) {  // a touch: half the combo
      crashCooldown = 0.5f;
      runSt.touches++;
      pendingScore *= 0.5f;
      emit(EV_TOUCH);
      banner("ENCOSTOU! -50%", COL_ORANGE, 1.0f);
    }
  }
}

// a lateral shift (px, + = left) that takes a car past the traffic ahead of it
float Game::trafficAvoid(const Car& c, float lookPx, float* dist) const {
  if (dist) *dist = 1e9f;
  if (!ntraf && !track.nlive) return 0;
  V2 fc(cosf(c.heading), sinf(c.heading));
  if (c.speed > 20) fc = c.vel * (1.0f / c.speed);  // where it is going (drifting: not where it points)
  float best = 1e9f, shift = 0;
  for (int k = 0; k < ntraf; k++) {
    const TrafficCar& t = traf[k];
    V2 d = t.pos - c.pos;
    float along = dot(d, fc);
    if (along < -4 || along > lookPx || along > best) continue;
    float hl, hw, hh;
    trafficSize(t.kind, hl, hw, hh);
    float tl = dot(t.pos - track.c[c.seg], track.nrm[c.seg]);  // its lateral offset
    if (fabsf(tl - c.lat) > hw + 11) continue;  // not in my way
    best = along;
    // pass on the side with more room, leaving a graze-sized gap
    float roomL = track.halfWAt(c.seg) - (tl + hw), roomR = (tl - hw) + track.halfWAt(c.seg);
    float want = roomL > roomR ? tl + hw + 8.5f : tl - hw - 8.5f;
    shift = want - c.lat;
    if (dist) *dist = along - hl;
  }
  for (int k = 0; k < track.nlive && !c.onBr; k++) {  // Mp7: the container over a lane
    int side;
    float y;
    if (track.live[k].kind != LIVE_CRANE) continue;
    craneDown(k, side, y);
    float t = liveT(k);
    if (t < 0 || t > 8.5f) continue;  // up, or about to come down too late to matter
    float along = track.sd[track.live[k].seg] - track.sd[c.seg];
    if (along < -track.len * 0.5f) along += track.len;
    if (along < -18 || along > lookPx || along > best) continue;
    if (c.lat * side < -3) continue;  // already in the free lane
    best = along;
    shift = -side * track.halfWAt(c.seg) * 0.5f - c.lat;  // the middle of the free lane
    if (dist) *dist = along + 40;  // it does not move: go around it, never wait behind it
  }
  return shift;
}

// ---- drawing: boxes in the same low-poly style as the cars
void Game::drawTraffic(Canvas& g, const Cam3D& cam, const Fog& fog, int i, float depth, bool night) {
  const TrafficCar& t = traf[i];
  float hl, hw, hh;
  trafficSize(t.kind, hl, hw, hh);
  const float tx = cosf(t.heading), tz = sinf(t.heading);
  const float sun = live.sunAngle;
  const TCol& body = TRAF_COLS[t.col];
  const TCol glass{40, 52, 70}, dark{24, 24, 28};
  auto box = [&](float a0, float a1, float w, float y0, float y1, const TCol& col, bool top = true) {
    float mid = (a0 + a1) * 0.5f;
    drawBox(g, cam, fog, t.pos.x + tx * mid, t.pos.y + tz * mid, tx, tz, a1 - a0, w, y0, y1 - y0, col, sun, top);
  };
  box(-hl + 0.6f, hl - 0.6f, hw * 1.7f, 0, 1.2f, dark, false);  // wheels / underbody
  switch (t.kind) {
    case TK_BUS: {
      TCol bus = t.col & 1 ? TCol{230, 200, 40} : TCol{40, 120, 200};
      box(-hl, hl, hw * 2, 1.0f, hh, bus);
      if (depth < 160) box(-hl + 3, hl - 1.5f, hw * 2 + 0.3f, hh * 0.55f, hh * 0.82f, glass, false);
      break;
    }
    case TK_TRUCK: {
      box(hl - 9, hl, hw * 2, 1.0f, hh * 0.72f, body);
      box(-hl, hl - 10, hw * 2.05f, 1.2f, hh, TCol{210, 210, 206});
      break;
    }
    case TK_VAN:
      box(-hl, hl, hw * 2, 1.0f, hh, body);
      if (depth < 160) box(hl - 5, hl - 3.5f, hw * 2 + 0.3f, hh * 0.55f, hh * 0.85f, glass, false);
      break;
    default: {
      box(-hl, hl, hw * 2, 1.0f, hh * 0.55f, body);
      float c0 = t.kind == TK_SEDAN ? -hl * 0.45f : -hl * 0.7f, c1 = hl * 0.35f;
      box(c0, c1, hw * 1.75f, hh * 0.55f, hh, depth < 160 ? glass : body);
      break;
    }
  }
  // tail lights, and the blinker before a lane change
  if (depth < 220) {
    float nx = -tz, nz = tx;
    for (int sd = -1; sd <= 1; sd += 2) {
      Vec3 p = cam.toCam(Vec3{t.pos.x - tx * (hl + 0.2f) + nx * sd * hw * 0.75f, 3.0f, t.pos.y - tz * (hl + 0.2f) + nz * sd * hw * 0.75f});
      if (p.z < cam.nearZ + 1) continue;
      float sx, sy;
      cam.project(p, sx, sy);
      bool blink = t.blinkT > 0 && fmodf(time * 3, 1.0f) < 0.5f && ((t.offT > t.off) == (sd > 0));
      uint16_t col = blink ? RGB(255, 170, 20) : (t.braking || night) ? RGB(255, 40, 30) : RGB(150, 20, 16);
      int r = depth < 70 ? 2 : 1;
      g.fillRect((int)sx - r / 2, (int)sy - r / 2, r + (r == 1 ? 1 : 0), r, col);
      if (night && depth < 120) fillCircleAdd(g, (int)sx, (int)sy, (int)(50 / depth) + 1, RGB(70, 6, 3));
    }
  }
}
