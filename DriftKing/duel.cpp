// DriftKing - duels (MECANICAS 6.2 tandem, 6.3 pressure, MAPAS Mp3b touge).
//
// A duel is one rival and two heats with the roles swapped (the rival leads
// the first one). Both are run by the game: after a heat its result stays on
// screen, then the next countdown starts by itself. A tie after the two heats
// means "MAIS UMA!": two more heats, once.
//
//  Tandem: each car is judged on line (curves taken sideways), angle (the
//  mean drift angle) and style (transitions, speed, no faults). The chaser
//  also scores proximity to the leader and how well it copies the leader's
//  angle; a hit on the other car is a fault.
//  Touge: the gap at the line, in seconds. Passing the leader and staying
//  ahead for 1.5 s ends the heat (worth 5 s); a leader that gets away by far
//  ends it too.
//  Pressure (M10): each one has a bar of 100. Whoever is behind loses
//  pressure every second, faster the farther back, and faster still while the
//  one ahead drifts. A hit, the grass or a spin takes a chunk. A bar at zero,
//  or a gap of 400 px, ends the heat; the bars left are the result.
#include "game.h"
#include "palette.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

static inline float clampd(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

float Game::progressPx(int idx) const {
  const Racer& r = rac[idx];
  const Car& c = idx == 0 ? car : bots[idx - 1];
  int lap = idx == 0 ? lapNo : r.lap;
  return ((lap - 1) * track.n + c.seg) * (track.len / track.n);
}

void Game::duelTotals(float& you, float& him) const {
  you = him = 0;
  int from = oneMore && heatsDone > 2 ? 2 : 0;  // after "MAIS UMA!" only the new heats count
  for (int i = from; i < heatsDone; i++) { you += heats[i].you; him += heats[i].him; }
}

// both cars on the line, the leader a few lengths ahead
void Game::duelPlace() {
  if (nbots < 1) return;
  int gs = (int)(36.0f / (track.len / track.n) + 0.5f);
  if (gs < 2) gs = 2;
  int iL = 2 + gs, iC = 2;
  auto put = [&](Car& c, int i) {
    c.pos = track.c[i] + track.nrm[i] * (float)track.lineOff[i] * 0.5f;
    V2 d = track.c[(i + 1) % track.n] - track.c[i];
    c.heading = atan2f(d.y, d.x);
    c.seg = i;
    c.vel = V2(0, 0);
    c.speed = 0;
    c.yawRate = 0;
  };
  put(duelLead ? car : bots[0], iL);
  put(duelLead ? bots[0] : car, iC);
  jdg[0] = JudgeAcc();
  jdg[1] = JudgeAcc();
  hits0 = hits;
  passT = 0;
  gapPx = gapS = proxNow = 0;
  for (int i = 0; i < 2; i++) {
    press[i] = 100;
    pressSpd[i] = 0;
    pressOff[i] = pressSpin[i] = false;
    pressHitCool[i] = 0;
  }
}

// M10: the bars. Returns true when the heat is over (endHeat was called).
bool Game::pressureStep(float dt) {
  const float segL = track.len / track.n;
  float d = progressPx(0) - progressPx(1);  // + = you ahead
  float gap = fabsf(d);
  for (int i = 0; i < 2; i++) {
    const Car& c = i == 0 ? car : bots[0];
    const Car& o = i == 0 ? bots[0] : car;
    bool behind = i == 0 ? d < -segL : d > segL;  // side by side: nobody loses
    if (behind && rac[i].finish == 0) {
      bool sd = o.drifting && o.speed > 50 && !o.onGrass && o.slip > 0.18f;
      float rate = 1.0f + gap / 50.0f;  // % per second
      if (sd) rate *= 1.5f;
      press[i] -= rate * dt;
    }
    // chunks: a hit (the speed falls in one step), the grass, a spin
    if (pressHitCool[i] > 0) pressHitCool[i] -= dt;
    if (pressSpd[i] - c.speed > 25 && pressHitCool[i] <= 0) { press[i] -= 12; pressHitCool[i] = 0.8f; }
    pressSpd[i] = c.speed;
    bool off = c.onGrass && c.speed > 20, spin = c.slip >= 1.4f && c.speed > 20;
    if (off && !pressOff[i]) press[i] -= 10;
    if (spin && !pressSpin[i]) press[i] -= 15;
    pressOff[i] = off;
    pressSpin[i] = spin;
    if (press[i] < 0) press[i] = 0;
    if (i == 0 && press[0] < runSt.minPress) runSt.minPress = press[0];
  }
  if (gap > 400 && rac[0].finish == 0 && rac[1].finish == 0) press[d > 0 ? 1 : 0] = 0;  // got away
  if (press[0] <= 0 || press[1] <= 0) { endHeat(press[1] <= 0 ? 1 : 2); return true; }
  return false;
}

// the rival as the chaser in tandem: hold a gap behind you that depends on
// his skill; as the leader: a touch calmer so a good chaser can stay close
void Game::chaseCtl(Input& in, float skill) const {
  const int C = duelLead ? 1 : 0, L = 1 - C;
  const Car& cc = C == 0 ? car : bots[0];
  float gap = progressPx(L) - progressPx(C);  // + = the chaser is behind
  float want = 22.0f + clampd(1.1f - skill, 0, 0.4f) * 90.0f;
  float k = clampd(1.0f + (gap - want) * 0.015f, 0.25f, 1.0f);
  in.throttle = clampd(in.throttle * k, 0, 1);
  if (gap < want * 0.55f && cc.speed > 40) { in.throttle = 0; in.brake = 0.3f; }
}

void Game::duelAi(Input& bi, float dt) {
  (void)dt;
  if (duelLead) {
    bi.throttle /= fmaxf(0.5f, ai[0].driftThr);  // chasing: the full throttle, held by the gap
    chaseCtl(bi, ai[0].driftSkill);
  }
}

void Game::judgeStep(JudgeAcc& J, const Car& c, float dt) {
  bool curve = track.bend[c.seg] != 0;
  bool sd = c.drifting && c.speed > 50 && !c.onGrass && c.slip > 0.18f && c.slip < 1.4f;
  if (curve) {
    J.curveT += dt;
    if (sd) J.curveDriftT += dt;
  }
  if (!sd) {
    J.calm += dt;
    if (J.calm > 0.5f) J.side = 0;  // a new drift later is not a transition
  } else {
    if (!J.wasDrift && c.initKind >= 2) J.inits++;  // drift started with technique (M6)
    J.calm = 0;
    J.driftT += dt;
    J.angSum += c.slip * 57.3f * dt;
    J.kmhSum += c.speed * 0.94f * dt;
    float lat = -c.vel.x * sinf(c.heading) + c.vel.y * cosf(c.heading);
    int8_t side = lat > 0 ? 1 : -1;
    if (J.side && side != J.side) J.trans++;
    J.side = side;
  }
  bool off = c.onGrass, spin = c.slip >= 1.4f && c.speed > 20;
  if (off && !J.wasOff) J.faults++;
  if (spin && !J.wasSpin) J.faults++;
  J.wasDrift = sd;
  J.wasOff = off;
  J.wasSpin = spin;
}

// judge's note 0..100: line 40%, angle 35%, style 25%
float Game::judgeNote(const JudgeAcc& J, uint8_t* line, uint8_t* ang, uint8_t* style) const {
  float ln = J.curveT > 0 ? 100.0f * J.curveDriftT / J.curveT : 0;
  float deg = J.driftT > 0 ? J.angSum / J.driftT : 0, kmh = J.driftT > 0 ? J.kmhSum / J.driftT : 0;
  float an = 100.0f * clampd(deg / 38.0f, 0, 1) - fmaxf(0, deg - 55) * 3;
  float sty = 35 + (J.trans < 8 ? J.trans : 8) * 5 + (kmh - 50) * 0.5f + (J.inits < 4 ? J.inits : 4) * 4 - J.faults * 15;
  ln = clampd(ln, 0, 100);
  an = clampd(an, 0, 100);
  sty = clampd(sty, 0, 100);
  if (line) *line = (uint8_t)ln;
  if (ang) *ang = (uint8_t)an;
  if (style) *style = (uint8_t)sty;
  return 0.4f * ln + 0.35f * an + 0.25f * sty;
}

void Game::duelStep(float dt) {
  if (st != ST_RACE || nbots < 1) return;
  const int L = duelLead ? 0 : 1, C = 1 - L;  // racer indexes of leader and chaser
  const Car& lc = L == 0 ? car : bots[0];
  const Car& cc = C == 0 ? car : bots[0];
  gapPx = progressPx(L) - progressPx(C);
  gapS = gapPx / fmaxf(60.0f, cc.speed);

  if (duelKind == DUEL_TANDEM) {
    if (rac[0].finish == 0) judgeStep(jdg[0], car, dt);
    if (rac[1].finish == 0) judgeStep(jdg[1], bots[0], dt);
    proxNow = 0;
    if (rac[L].finish == 0 && rac[C].finish == 0 && (track.bend[lc.seg] != 0 || lc.drifting)) {
      V2 d = lc.pos - cc.pos;
      float dist = sqrtf(d.x * d.x + d.y * d.y);
      float prox = gapPx > 0 ? clampd((110.0f - dist) / 80.0f, 0, 1) : 0;
      proxNow = prox;
      float match;
      if (lc.drifting && cc.drifting) match = 1 - clampd(fabsf(lc.slip - cc.slip) * 57.3f / 30.0f, 0, 1);
      else match = lc.drifting == cc.drifting ? 1.0f : 0.0f;
      JudgeAcc& J = jdg[C];
      if (C == 0 && prox > 0.5f) runSt.proxS += dt;
      J.proxT += dt;
      J.proxSum += prox * dt;
      J.matchSum += match * prox * dt;
    }
  } else if (duelKind == DUEL_PRESSURE) {
    if (pressureStep(dt)) return;
  } else {  // touge: passing ends the heat; so does getting away by far
    if (gapPx < -3.0f * (track.len / track.n) && rac[L].finish == 0) passT += dt;
    else passT = 0;
    if (passT > 1.5f) { endHeat(C == 0 ? 1 : 2); return; }
    if (gapPx > 900 && rac[C].finish == 0) { endHeat(0); return; }
  }
  // the heat is over when both crossed the line, or 12 s after the first
  float f0 = rac[0].finish, f1 = rac[1].finish;
  if ((f0 > 0 && f1 > 0) || (f0 > 0 && time - f0 > 12) || (f1 > 0 && time - f1 > 12)) endHeat(0);
}

void Game::endHeat(int passBy) {
  DuelHeat& H = heats[heatsDone];
  H = DuelHeat();
  H.youLead = duelLead;
  H.pass = (uint8_t)passBy;
  const int L = duelLead ? 0 : 1, C = 1 - L;
  if (duelKind == DUEL_TANDEM) {
    for (int i = 0; i < 2; i++) {
      JudgeAcc& J = jdg[i];
      if (i == C) J.faults += hits - hits0;  // touching the leader
      uint8_t ln, an, sy;
      float note = judgeNote(J, &ln, &an, &sy);
      if (i == 1) note *= clampd(ai[0].driftSkill, 0.5f, 1.1f);  // the rival's skill
      float prox = 0;
      if (i == C) {
        prox = J.proxT > 0 ? 100.0f * J.proxSum / J.proxT : 0;
        float match = J.proxSum > 0 ? 100.0f * J.matchSum / J.proxSum : 0;
        note = 0.45f * note + 0.4f * prox + 0.15f * match;
      }
      note = clampd(note, 0, 100);
#ifdef DK_HOST_SIM
      if (getenv("DKDUELDBG"))
        printf("    heat %d car %d %s: line %d ang %d style %d (trans %d faults %d kmh %.0f deg %.0f) prox %.0f -> %.1f\n", heatsDone, i,
               i == L ? "lead" : "chase", ln, an, sy, J.trans, J.faults, J.driftT > 0 ? J.kmhSum / J.driftT : 0,
               J.driftT > 0 ? J.angSum / J.driftT : 0, prox, note);
#endif
      if (i == 0 && note > runSt.bestJudge) runSt.bestJudge = (uint8_t)note;
      if (i == 0) { H.you = note; H.line = ln; H.ang = an; H.style = sy; H.prox = (uint8_t)prox; }
      else H.him = note;
    }
  } else if (duelKind == DUEL_PRESSURE) {  // the bars left
    H.you = press[0];
    H.him = press[1];
  } else {
    float fl = rac[L].finish, fc = rac[C].finish;
    float gap;
    if (passBy) gap = -5.0f;                       // the chaser got past: 5 s for him
    else if (fl > 0 && fc > 0) gap = fc - fl;
    else if (fl > 0) gap = fmaxf(12.0f, time - fl);
    else if (fc > 0) gap = -fmaxf(1.0f, time - fc);  // the leader never made it
    else gap = clampd(gapS, -12, 12);              // got away
    gap = clampd(gap, -12, 12);
    H.you = duelLead ? gap : -gap;
    H.him = -H.you;
  }
  heatsDone++;
  emit(EV_HEAT);

  // after two heats (or four with "MAIS UMA!"), who won?
  bool more = heatsDone < 2 || (oneMore && heatsDone < 4);
  if (!more) {
    float you, him;
    duelTotals(you, him);
    float tie = duelKind == DUEL_TANDEM ? 4.0f : duelKind == DUEL_PRESSURE ? 5.0f : 0.3f;
    if (fabsf(you - him) < tie && !oneMore) {
      oneMore = true;
      more = true;
      banner("MAIS UMA!", COL_YELLOW, 2.5f);
    } else {
      duelWin = you >= him ? 1 : 2;
    }
  }
  if (!more || heatsDone >= MAX_HEATS) {
    if (!duelWin) duelWin = 1;
    finishRace();
    return;
  }
  // next heat: the roles swap; the game state starts over, the duel goes on
  DuelHeat keep[MAX_HEATS];
  memcpy(keep, heats, sizeof keep);
  int hd = heatsDone;
  bool om = oneMore, lead = !duelLead;
  RunStats rs = runSt;  // the feats count over the whole duel
  start();
  runSt = rs;
  memcpy(heats, keep, sizeof keep);
  heatsDone = hd;
  heatNo = hd;
  oneMore = om;
  duelLead = lead;
  duelPlace();
  heatPause = 3.5f;
}

// ------------------------------------------------------------ drawing
static void dshadow(Canvas& g, const char* s, int x, int y, uint16_t col) {
  g.setTextColor(COL_BLACK);
  g.drawString(s, x + 1, y + 1);
  g.setTextColor(col);
  g.drawString(s, x, y);
}

// under the score: who leads, and the proximity (tandem) or the gap (touge)
void Game::drawDuelHud(Canvas& g) {
  char buf[32];
  dkFont(g, DK_FONT_SMALL);
  g.setTextDatum(textdatum_t::top_left);
  snprintf(buf, sizeof buf, "%s %d%s", duelLead ? "LIDER" : "PERSEG.", heatNo + 1, oneMore ? "+" : "");
  dshadow(g, buf, 3, 27, duelLead ? COL_YELLOW : COL_CYAN);
  int bx = 3, by = 39, bw = 44;
  if (duelKind == DUEL_PRESSURE) {  // the two bars: yours, his
    for (int i = 0; i < 2; i++) {
      float p = press[i] / 100.0f;
      uint16_t pc = i ? COL_RED : (p > 0.5f ? COL_GREEN : p > 0.25f ? COL_YELLOW : ((int)(time * 6) & 1) ? COL_RED : COL_ORANGE);
      g.fillRect(bx, by + i * 8, bw, 5, COL_PANEL);
      g.fillRect(bx, by + i * 8, (int)(bw * p), 5, pc);
    }
    return;
  }
  if (duelKind == DUEL_TANDEM) {
    // proximity bar: full = on the bumper
    float p = proxNow;
    uint16_t pc = p > 0.7f ? COL_GREEN : p > 0.35f ? COL_YELLOW : COL_RED;
    g.fillRect(bx, by, bw, 4, COL_PANEL);
    g.fillRect(bx, by, (int)(bw * p), 4, pc);
    snprintf(buf, sizeof buf, "%d px", (int)fabsf(gapPx));
    dshadow(g, buf, bx, by + 6, COL_GREY);
  } else {
    float s = duelLead ? gapS : -gapS;  // + = good for you
    snprintf(buf, sizeof buf, "%+.1fs", s);
    dshadow(g, buf, bx, by, s >= 0 ? COL_GREEN : COL_RED);
  }
}

// the result of the heats so far (between heats) or of the duel (the end)
void Game::drawDuelPanel(Canvas& g, bool final) {
  char buf[40];
  int cx = scrW / 2, w = 200, h = final ? 112 : 92, y = scrH / 2 - h / 2;
  g.fillRect(cx - w / 2, y, w, h, COL_PANEL);
  uint16_t bc = final ? (duelWin == 1 ? COL_YELLOW : COL_RED) : COL_CYAN;
  g.drawRect(cx - w / 2, y, w, h, bc);
  g.setTextDatum(textdatum_t::top_center);
  dkFont(g, DK_FONT_MED);
  g.setTextColor(bc);
  if (final) g.drawString(duelWin == 1 ? "VOCE VENCEU O DUELO" : "DERROTA", cx, y + 4);
  else g.drawString(duelKind == DUEL_TANDEM ? "TANDEM" : duelKind == DUEL_PRESSURE ? "PRESSAO" : "TOUGE", cx, y + 4);
  dkFont(g, DK_FONT_SMALL);
  int ly = y + 24;
  for (int i = 0; i < heatsDone && i < MAX_HEATS; i++) {
    const DuelHeat& H = heats[i];
    if (duelKind == DUEL_TANDEM)
      snprintf(buf, sizeof buf, "B%d %s  voce %d x %d", i + 1, H.youLead ? "lider" : "perseg", (int)H.you, (int)H.him);
    else if (duelKind == DUEL_PRESSURE)
      snprintf(buf, sizeof buf, "B%d barra %d%% x %d%%%s", i + 1, (int)H.you, (int)H.him,
               H.pass == 1 ? " ESGOTOU ELE" : H.pass == 2 ? " ESGOTOU" : "");
    else
      snprintf(buf, sizeof buf, "B%d %s  %+.1fs%s", i + 1, H.youLead ? "lider" : "perseg", H.you,
               H.pass == 1 ? " PASSOU!" : H.pass == 2 ? " PASSADO" : "");
    g.setTextColor(H.you >= H.him ? COL_GREEN : COL_RED);
    g.drawString(buf, cx, ly);
    ly += 11;
  }
  if (duelKind == DUEL_TANDEM && heatsDone > 0) {
    const DuelHeat& H = heats[heatsDone - 1];
    g.setTextColor(COL_GREY);
    if (H.youLead) snprintf(buf, sizeof buf, "linha %d  angulo %d  estilo %d", H.line, H.ang, H.style);
    else snprintf(buf, sizeof buf, "proximidade %d  angulo %d", H.prox, H.ang);
    g.drawString(buf, cx, ly + 2);
    ly += 13;
  }
  if (oneMore && heatsDone == 2 && !final) {
    g.setTextColor(((int)(time * 4)) & 1 ? COL_YELLOW : COL_ORANGE);
    g.drawString("EMPATE: MAIS UMA!", cx, ly + 2);
  } else if (!final) {
    g.setTextColor(COL_WHITE);
    g.drawString(duelLead ? "agora VOCE lidera" : "agora voce PERSEGUE", cx, ly + 2);
  } else {
    float you, him;
    duelTotals(you, him);
    g.setTextColor(COL_WHITE);
    if (duelKind == DUEL_TANDEM) snprintf(buf, sizeof buf, "total %d x %d", (int)you, (int)him);
    else if (duelKind == DUEL_PRESSURE) snprintf(buf, sizeof buf, "barras %d x %d", (int)you, (int)him);
    else snprintf(buf, sizeof buf, "saldo %+.1fs", you);
    g.drawString(buf, cx, ly + 4);
    g.setTextColor(COL_GREEN);
    g.drawString("START para correr de novo", cx, y + h - 13);
  }
}
