// DriftKing - career mode (see career.h and docs/CARREIRA.md).
#include "career.h"
#include "content.h"
#include "game.h"
#include <string.h>

const char* const PART_NAMES[6] = {"Motor", "Turbo", "Pneus", "Suspensao", "Esterco", "Diferencial"};

const char* const CAREER_OPENING =
    "Voce chega a cidade com o Pardal R, um hatch que ninguem leva a serio. A cidade tem uma Lista dos Reis, "
    "e quem esta no topo nunca perdeu um duelo na Cidade Neon. Vence um rival, o carro dele e seu.";

// The leagues (CARREIRA.md 4). Drift events are on the maps made of curves,
// races on the maps with straights (the two modes of the game).
const CareerEvent CAREER_EVENTS[] = {
  // Liga Novato (rival #10)
  {"Racha do Por do Sol", CF_RACE, "sol", 3, 0, 255, {0, 0, 0}},
  {"Drift Attack na Orla", CF_DRIFT, "orla", 0, 0, 255, {12000, 20000, 32000}},
  {"Trem da Grade Neon", CF_DRIFT, "neon", 3, 0, 255, {0, 0, 0}},
  {"Copa Classe D no Porto", CF_RACE, "porto", 4, 0, CLS_D, {0, 0, 0}},
  // Liga Estilo (rival #9 Mika): angle and style, the first tandems
  {"Drift Attack no Festival", CF_DRIFT, "festival", 0, 0, 255, {9000, 16000, 23000}},
  {"Tandem na Orla", CF_TANDEM, "orla", 1, 0, 255, {0, 0, 0}},
  {"Trem da Garagem", CF_DRIFT, "garagem", 3, 1, 255, {0, 0, 0}},
  {"Copa Classe D no Festival", CF_DRIFT, "festival", 3, 1, CLS_D, {0, 0, 0}},
  // Liga Asfalto (rival #8 Barbosa): clean, constant, against the clock
  {"Racha no Porto", CF_RACE, "porto", 4, 1, 255, {0, 0, 0}},
  {"Contrarrelogio no Por do Sol", CF_TIME, "sol", 0, 1, 255, {140000, 128000, 120000}},
  {"Drift Attack na Grade Neon", CF_DRIFT, "neon", 0, 1, 255, {14000, 22000, 30000}},
  {"Copa Classe C na Zigue-Zague", CF_RACE, "zigue", 4, 1, CLS_C, {0, 0, 0}},
  // Liga Serra (rival #7 Iara): glued to the bumper, downhill at night
  {"Tandem no Festival", CF_TANDEM, "festival", 1, 1, 255, {0, 0, 0}},
  {"Touge no Monte Kiri", CF_TOUGE, "kiri", 1, 1, 255, {0, 0, 0}},
  {"Drift Attack no Monte Kiri", CF_DRIFT, "kiri", 0, 1, 255, {9000, 14000, 19000}},
  {"Racha da Zigue-Zague", CF_RACE, "zigue", 4, 2, 255, {0, 0, 0}},
};

const char* const FEAT_NAMES[FT_COUNT] = {
  "1 combo de 5.000 pontos", "3 estrelas numa zona de drift", "vencer uma corrida no Porto",
  "1 volta de corrida sem tocar na grama", "10 s colado no lider num tandem", "3 transicoes num combo",
};
const int NUM_CAREER_EVENTS = sizeof(CAREER_EVENTS) / sizeof(CAREER_EVENTS[0]);

// The Lista dos Reis (CARREIRA.md 2). Only the formats that exist today make
// a rival playable: race and drift (tandem, judge and pressure come in the
// next parts).
const RivalDef RIVALS[] = {
  {10, "Duda \"Careca\"", "novato falastrao, freia tarde e erra muito", "lince", "sol",
   {{CF_RACE, "sol"}, {CF_DRIFT, "orla"}, {CF_RACE, "zigue"}}, 2, 1000, 3, "", 0,
   "Esse Pardal ai e de brinquedo? Vou te deixar no retrovisor.",
   "Cuida bem dele. Ele gosta de 40 graus.",
   "O Duda freia tarde e abre a curva: fique por dentro e passe na saida.",
   "Duda vive no Por do Sol contando vantagem. Dizem que o Lince S dele e mais rapido do que ele.",
   {250, 196, 20}, {24, 24, 28}, PT_SIDE, 0.70f, 0.40f, 0.8f, 0.85f, 0.88f, 0, 4, true},
  {9, "Mika Sato", "estilosa, angulo alto, pouca velocidade", "kitsune", "orla",
   {{CF_DRIFT, "orla"}, {CF_TANDEM, "festival"}, {CF_DRIFT, "neon"}}, 2, 1200, 2,
   "1 combo de 5.000 pontos; 3 estrelas numa zona de drift", (1 << FT_COMBO5K) | (1 << FT_ZONE3),
   "Angulo e tudo. Velocidade e para quem nao sabe andar de lado.", "Voce tem estilo. Pode ficar com ela.",
   "A Mika segura o angulo mas tira o pe: colada nela no tandem, voce ganha na proximidade.",
   "Mika anda de lado ate no estacionamento do Festival. Dizem que ela nunca endireitou o volante em publico.",
   {245, 245, 250}, {230, 40, 120}, PT_TWOTONE, 0.66f, 0.25f, 0.5f, 0.92f, 0.92f, 4, 4, true},
  {8, "Barbosa \"Daimyo\"", "pesado e constante, nunca bate", "daimyo", "porto",
   {{CF_RACE, "porto"}, {CF_TIME, "sol", 124000}, {CF_RACE, "zigue"}}, 2, 2500, 2,
   "vencer uma corrida no Porto; 1 volta sem tocar na grama", (1 << FT_PORTO_WIN) | (1 << FT_CLEAN_LAP),
   "Devagar e sempre. Quem tem pressa bate no muro.", "Voce foi mais constante que eu. O Daimyo e seu.",
   "O Barbosa e lento na saida das curvas: acelere cedo e passe na reta.",
   "Barbosa trabalha no Porto e corre com o mesmo sedan ha vinte anos. Nunca riscou a pintura.",
   {30, 32, 40}, {200, 160, 60}, PT_SIDE, 0.69f, 0.12f, 0.4f, 0.9f, 0.9f, 8, 4, true},
  {7, "Iara Vento", "mestre de tandem, cola no para-choque", "lincesx", "zigue",
   {{CF_TANDEM, "orla"}, {CF_TANDEM, "kiri"}, {CF_RACE, "zigue"}}, 3, 4000, 2,
   "10 s colado no lider num tandem; 3 transicoes num combo", (1 << FT_PROX10) | (1 << FT_TRANS3),
   "Vou estar no seu para-choque. Nao freia.", "Ninguem tinha me deixado para tras. Leva o SX.",
   "A Iara cola demais e bate quando voce freia cedo: lidere com transicoes limpas.",
   "Iara aprendeu a andar colada descendo a serra atras do pai. Diz que o para-choque dos outros e o mapa dela.",
   {40, 120, 220}, {250, 250, 250}, PT_RACING, 0.74f, 0.12f, 0.6f, 1.0f, 0.92f, 12, 4, true},
  {6, "Theo \"Professor\" Lange", "tecnico, linha perfeita, odeia erro", "toro", "neon",
   {{CF_DRIFT, "neon"}, {CF_DRIFT, "garagem"}, {CF_RACE, "sol"}}, 2, 6500, 0,
   "nota de juiz 70; 5 clipping points seguidos", 0, "A linha nao mente.", "", "", "",
   {235, 235, 235}, {20, 20, 20}, PT_HOODROOF, 0.84f, 0.05f, 0.5f, 1.05f, 0.92f, 0, 0, false},
  {5, "Nina Raio", "agressiva na reta, usa nitro no limite", "kumo", "zigue",
   {{CF_RACE, "zigue"}, {CF_RACE, "porto"}, {CF_RACE, "sol"}}, 2, 9000, 0,
   "vencer usando nitro 3 vezes; 1 drift de 300 m", 0, "Pisca e eu sumi.", "", "", "",
   {120, 20, 200}, {255, 220, 0}, PT_FRONT, 0.86f, 0.08f, 0.95f, 1.0f, 0.92f, 0, 0, false},
  {4, "Kenji Mori", "lenda do touge, desce a noite sem errar", "raijin", "kiri",
   {{CF_DRIFT, "kiri"}, {CF_DRIFT, "kiri"}, {CF_RACE, "kiri"}}, 3, 13000, 0,
   "20.000 pontos numa descida do Monte Kiri a noite", 0, "A montanha escolhe quem desce.", "", "", "",
   {245, 245, 245}, {20, 20, 20}, PT_DOOR, 0.88f, 0.03f, 0.6f, 1.1f, 0.94f, 0, 0, false},
  {3, "Tom \"Orca\"", "velocidade pura, defende posicao", "orca", "porto",
   {{CF_RACE, "porto"}, {CF_RACE, "zigue"}, {CF_DRIFT, "garagem"}}, 3, 18000, 0,
   "vencer 3 corridas de classe A", 0, "Atras de mim e o seu lugar.", "", "", "",
   {20, 20, 24}, {240, 240, 240}, PT_TWOTONE, 0.9f, 0.04f, 0.9f, 1.05f, 0.94f, 0, 0, false},
  {2, "Rex Bisao", "forca bruta, fumaca infinita", "bisao", "garagem",
   {{CF_DRIFT, "garagem"}, {CF_DRIFT, "neon"}, {CF_RACE, "sol"}}, 3, 24000, 0,
   "combo x8; vencer uma pressao sem perder 50% da barra", 0, "Fumaca e o meu idioma.", "", "", "",
   {200, 30, 20}, {20, 20, 20}, PT_RACING, 0.9f, 0.05f, 0.8f, 1.15f, 0.95f, 0, 0, false},
  {1, "O Rei", "completo; muda de estilo a cada rodada", "fera", "neon",
   {{CF_RACE, "sol"}, {CF_DRIFT, "neon"}, {CF_RACE, "zigue"}}, 3, 32000, 0,
   "todos os rivais vencidos; 30 estrelas no total", 0, "A coroa pesa. Quer mesmo?", "", "", "",
   {20, 20, 20}, {255, 200, 0}, PT_SIDE, 0.95f, 0.02f, 0.85f, 1.2f, 0.96f, 0, 0, false},
};
const int NUM_RIVALS = sizeof(RIVALS) / sizeof(RIVALS[0]);

namespace career {

int findModel(const char* id) {
  for (int m = 0; m < NUM_CAR_MODELS; m++)
    if (strcmp(CAR_MODELS[m].id, id) == 0) return m;
  return 0;
}

int findTrack(const char* id) {
  for (int t = 0; t < NUM_TRACKS; t++)
    if (strcmp(TRACKS[t].id, id) == 0) return t;
  return 0;
}

static int findModeOf(uint8_t fmt) {
  uint8_t duel = fmt == CF_TANDEM ? 1 : fmt == CF_TOUGE ? 2 : fmt == CF_PRESSURE ? 3 : 0;
  bool race = fmt == CF_RACE || fmt == CF_TIME;
  for (int m = 0; m < NUM_MODES; m++)
    if (MODES[m].duel == duel && (duel || MODES[m].race == race)) return m;
  return 0;
}

void reset(CareerSave& s) {
  memset((void*)&s, 0, sizeof s);
  s.version = VERSION;
  s.car = (uint8_t)findModel("pardal");
  s.owned = (uint16_t)(1u << s.car);
  s.credits = 1000;
  for (int m = 0; m < NUM_CAR_MODELS && m < 16; m++) car3d::paintOf(CAR_MODELS[m], s.paint[m]);
}

// the save of Partes 10 and 11 (version 1), as it was stored
struct CareerSaveV1 {
  uint8_t version, car;
  uint16_t beaten, owned;
  uint8_t prize, prizeRival, repBoost, story;
  uint16_t feats;
  uint32_t rep, credits;
  uint32_t evWon;
  uint8_t evStars[32];
  uint8_t loss[10];
  uint8_t parts[16][6];
  CarPaint paint[16];
};
int v1Size() { return (int)sizeof(CareerSaveV1); }

bool upgrade(const void* v1, int size, CareerSave& s) {
  if (size != (int)sizeof(CareerSaveV1)) return false;
  CareerSaveV1 o;
  memcpy((void*)&o, v1, sizeof o);
  if (o.version != 1) return false;
  reset(s);
  s.car = o.car;
  s.beaten = o.beaten;
  s.owned = o.owned;
  s.prize = o.prize;
  s.prizeRival = o.prizeRival;
  s.repBoost = o.repBoost;
  s.story = o.story;
  s.feats = o.feats;
  s.rep = o.rep;
  s.credits = o.credits;
  s.evWon[0] = o.evWon;
  memcpy(s.evStars, o.evStars, sizeof o.evStars);
  memcpy(s.loss, o.loss, sizeof o.loss);
  memcpy(s.parts, o.parts, sizeof o.parts);
  memcpy((void*)s.paint, (const void*)o.paint, sizeof o.paint);
  return valid(s);
}

// ---- mastery (M10)
static const uint16_t MASTERY_XP[6] = {0, 0, 60, 160, 320, 560};  // level 1 at 0 XP
int masteryLevel(uint16_t xp) {
  int l = 1;
  while (l < 5 && xp >= MASTERY_XP[l + 1]) l++;
  return l;
}
int masteryNext(int level) { return level >= 1 && level < 5 ? MASTERY_XP[level + 1] : 0; }
int addXp(CareerSave& s, int model, uint32_t points) {
  if (model < 0 || model >= 16) return 0;
  int before = masteryLevel(s.xp[model]);
  uint32_t x = s.xp[model] + points / 100;
  s.xp[model] = (uint16_t)(x > 60000 ? 60000 : x);
  int after = masteryLevel(s.xp[model]);
  return after > before ? after : 0;
}

bool valid(const CareerSave& s) { return s.version == VERSION && s.car < NUM_CAR_MODELS && (s.owned >> s.car & 1); }

int current(const CareerSave& s) {
  int r = 0;
  while (r < NUM_RIVALS && (s.beaten >> r & 1)) r++;
  return r;
}

bool owns(const CareerSave& s, int model) { return model >= 0 && model < 16 && (s.owned >> model & 1); }

// ---- performance index: 100..999 (CARREIRA.md 2)
int perfIndex(const CarSpec& sp) {
  float pi = 100 * (sp.power * 0.35f + sp.vmax * 0.4f + sp.grip * 0.15f + sp.steer * 0.1f);
  int id = (int)((pi - 80) * 12 + 100 + 0.5f);
  return id < 100 ? 100 : id > 999 ? 999 : id;
}

int classOfIndex(int id) { return id < 300 ? CLS_D : id < 400 ? CLS_C : id < 500 ? CLS_B : id < 590 ? CLS_A : CLS_S; }
static const int CLASS_TOP[5] = {299, 399, 499, 589, 999};

// what each level of each part adds (motor, turbo, tyres, suspension,
// steering, differential)
static void applyParts(const uint8_t* lv, CarSpec& o) {
  o.power *= 1 + 0.04f * lv[0] + 0.03f * lv[1];
  o.vmax *= 1 + 0.03f * lv[1];
  o.grip *= 1 + 0.04f * lv[2] + 0.02f * lv[3];
  o.steer *= 1 + 0.02f * lv[3] + 0.05f * lv[4];
  o.drift *= 1 + 0.06f * lv[5];
}

void tunedSpec(const CareerSave& s, int model, CarSpec& out) {
  out = CAR_MODELS[model].spec;
  if (model < 16) applyParts(s.parts[model], out);
  out.cls = (uint8_t)classOfIndex(perfIndex(out));
  if (out.cls < CAR_MODELS[model].spec.cls) out.cls = CAR_MODELS[model].spec.cls;
}

int carIndex(const CareerSave& s, int model) {
  CarSpec sp;
  tunedSpec(s, model, sp);
  return perfIndex(sp);
}

int partCost(int toLevel) {
  static const int COST[4] = {0, 800, 1800, 3500};
  return toLevel >= 1 && toLevel <= 3 ? COST[toLevel] : 0;
}

int buyPart(CareerSave& s, int model, int part) {
  if (!owns(s, model) || part < 0 || part > 5) return 4;
  uint8_t& lv = s.parts[model][part];
  if (lv >= MAX_PART) return 2;
  // a car may climb into the next class, never past it
  uint8_t tmp[6];
  memcpy(tmp, s.parts[model], 6);
  tmp[part]++;
  CarSpec sp = CAR_MODELS[model].spec;
  applyParts(tmp, sp);
  int base = CAR_MODELS[model].spec.cls;
  if (perfIndex(sp) > CLASS_TOP[base < 4 ? base + 1 : 4]) return 3;
  int c = partCost(lv + 1);
  if (s.credits < (uint32_t)c) return 1;
  s.credits -= c;
  lv++;
  return 0;
}

int paintCost() { return 300; }

int buyPaint(CareerSave& s, int model, const CarPaint& p) {
  if (!owns(s, model)) return 4;
  if (s.credits < (uint32_t)paintCost()) return 1;
  s.credits -= paintCost();
  s.paint[model] = p;
  return 0;
}

int leagueWins(const CareerSave& s, int rival) {
  const RivalDef& r = RIVALS[rival];
  int n = 0;
  for (int e = r.firstEvent; e < r.firstEvent + r.nEvents; e++) n += evWonAt(s, e);
  return n;
}

int totalStars(const CareerSave& s) {
  int n = 0;
  for (int e = 0; e < NUM_CAREER_EVENTS; e++) n += s.evStars[e];
  return n;
}

bool canChallenge(const CareerSave& s, int rival) {
  if (rival != current(s) || rival >= NUM_RIVALS) return false;
  const RivalDef& r = RIVALS[rival];
  return r.playable && s.rep >= r.rep && leagueWins(s, rival) >= r.needWins && featsDone(s, rival);
}

bool featsDone(const CareerSave& s, int rival) {
  return rival >= 0 && rival < NUM_RIVALS && (s.feats & RIVALS[rival].needFeats) == RIVALS[rival].needFeats;
}

uint32_t checkFeats(const Game& g, CareerSave& s, uint8_t fmt, const char* track) {
  const Game::RunStats& rs = g.runStats();
  uint32_t f = 0;
  if (rs.bestBank >= 5000) f |= 1 << FT_COMBO5K;
  if (rs.bestZone >= 3) f |= 1 << FT_ZONE3;
  bool race = fmt == CF_RACE || fmt == CF_TIME;
  if (fmt == CF_RACE && g.place() == 1 && g.racers() > 1 && strcmp(track, "porto") == 0) f |= 1 << FT_PORTO_WIN;
  if (race && rs.cleanLaps >= 1) f |= 1 << FT_CLEAN_LAP;
  if (rs.proxS >= 10.0f) f |= 1 << FT_PROX10;
  if (rs.maxTrans >= 3) f |= 1 << FT_TRANS3;
  uint32_t nw = f & ~s.feats;
  s.feats |= f;
  return nw;
}

bool eventAllows(int ev, const CareerSave& s, int model) {
  if (ev < 0 || ev >= NUM_CAREER_EVENTS || !owns(s, model)) return false;
  const CareerEvent& e = CAREER_EVENTS[ev];
  if (e.maxCls == 255) return true;
  CarSpec sp;
  tunedSpec(s, model, sp);
  return sp.cls <= e.maxCls;
}

void applyCar(Game& g, const CareerSave& s, int model) {
  g.setCar(model);
  g.setPaint(s.paint[model]);
  CarSpec sp;
  tunedSpec(s, model, sp);
  // mastery: small edges that do not change the car's class
  int lv = model < 16 ? masteryLevel(s.xp[model]) : 1;
  if (lv >= 2) sp.steer *= 1.04f;
  if (lv >= 3) sp.power *= 1.03f;
  g.setPlayerSpec(&sp);
  g.setMastery(lv);
}

void leave(Game& g) {
  g.setMastery(1);
  g.clearLineup();
  g.setPlayerSpec(nullptr);
  g.setSoloRace(false);
}

static void setupCommon(Game& g, const CareerSave& s, uint8_t fmt, const char* track, int model) {
  g.toTitle();
  int m = findModeOf(fmt);
  g.setMode(m);
  g.setSoloRace(fmt == CF_TIME);
  g.setTrack(findTrack(track));
  applyCar(g, s, model);
}

bool setupEvent(Game& g, const CareerSave& s, int ev, int model) {
  if (!eventAllows(ev, s, model)) return false;
  const CareerEvent& e = CAREER_EVENTS[ev];
  setupCommon(g, s, e.fmt, e.track, model);
  // the league's drivers: cars of the event's class (or the player's), and a
  // pace by the league's level (the Liga Novato is slower than free play's easy)
  Game::Lineup l;
  l.n = e.rivals;
  CarSpec ps;
  tunedSpec(s, model, ps);
  int cls = e.maxCls != 255 ? e.maxCls : (ps.cls > CAR_MODELS[model].spec.cls ? ps.cls : CAR_MODELS[model].spec.cls);
  int pick[16], np = 0;
  for (int m = 1; m < NUM_CAR_MODELS && np < 16; m++)
    if (CAR_MODELS[m].spec.cls <= cls && m != model) pick[np++] = m;
  if (!np) pick[np++] = model;
  static const float PACE[3] = {0.62f, 0.70f, 0.80f}, MIST[3] = {0.35f, 0.2f, 0.08f}, SKILL[3] = {0.75f, 0.9f, 1.05f};
  for (int k = 0; k < l.n; k++) {
    int m = pick[(k + ev) % np];
    l.model[k] = (uint8_t)m;
    car3d::paintOf(CAR_MODELS[m], l.paint[k]);
    float jit = ((k * 5 + ev * 3) % 5 - 2) * 0.01f;
    l.pace[k] = PACE[e.level] + jit;
    l.mistake[k] = MIST[e.level];
    l.aggr[k] = 0.4f + 0.2f * e.level;
    l.skill[k] = SKILL[e.level] + jit;
    l.thr[k] = 0.84f + 0.05f * e.level;
  }
  if (l.n) g.setLineup(l);
  else g.clearLineup();
  g.setRivals(e.level, e.rivals < 3 ? 3 : e.rivals, e.rivals);
  return true;
}

static void reward(CareerSave& s, int ev, Outcome& o, uint32_t rep, uint32_t credits) {
  o.first = o.won && !evWonAt(s, ev);
  if (evWonAt(s, ev)) { rep /= 2; credits /= 2; }  // repeating pays half
  if (s.repBoost && rep) { rep = rep * 6 / 5; s.repBoost--; }
  o.rep = rep;
  o.credits = credits;
  s.rep += rep;
  s.credits += credits;
  if (o.won) s.evWon[ev >> 5] |= 1u << (ev & 31);
  if (o.stars > s.evStars[ev]) s.evStars[ev] = (uint8_t)o.stars;
}

Outcome finishEvent(Game& g, CareerSave& s, int ev) {
  Outcome o;
  const CareerEvent& e = CAREER_EVENTS[ev];
  o.points = g.score();
  uint32_t rep, cr;
  if (e.fmt == CF_TANDEM || e.fmt == CF_TOUGE || e.fmt == CF_PRESSURE) {  // a duel: won, and how
    o.place = g.place();
    o.won = g.duelWinner() == 1;
    o.stars = o.won ? (g.duelOneMore() ? 2 : 3) : (g.duelOneMore() ? 1 : 0);
    rep = o.won ? 300 : 60;
    cr = o.won ? 800 : 150;
  } else if (e.fmt == CF_TIME) {  // alone against the clock: stars by time
    o.place = 1;
    uint32_t ms = g.raceMs();
    while (o.stars < 3 && ms <= e.goal[o.stars]) o.stars++;
    o.won = o.stars >= 2;
    rep = 100u * o.stars;
    cr = 250u * o.stars;
  } else if (e.rivals > 0) {  // by place
    static const uint32_t REP[4] = {300, 150, 80, 20}, CR[4] = {800, 400, 200, 50};
    o.place = g.place();
    int i = o.place < 4 ? o.place - 1 : 3;
    rep = REP[i];
    cr = CR[i];
    o.stars = o.place <= 3 ? 4 - o.place : 0;
    o.won = o.place == 1;
  } else {  // drift attack: by points
    while (o.stars < 3 && o.points >= e.goal[o.stars]) o.stars++;
    rep = o.points / 60 > 400 ? 400 : o.points / 60;
    cr = o.points / 20;
    o.won = o.stars >= 2;
  }
  reward(s, ev, o, rep, cr);
  o.newFeats = checkFeats(g, s, e.fmt, e.track);
  o.mastery = (uint8_t)addXp(s, g.carIndex(), o.points);
  return o;
}

bool setupRound(Game& g, const CareerSave& s, Battle& b, int model) {
  if (b.rival < 0 || b.done || !owns(s, model)) return false;
  const RivalDef& r = RIVALS[b.rival];
  const RivalRound& rd = r.round[b.round];
  setupCommon(g, s, rd.fmt, rd.track, model);
  if (rd.fmt == CF_TIME) {  // alone: his time is the target
    g.clearLineup();
    return true;
  }
  Game::Lineup l;
  l.n = 1;
  l.model[0] = (uint8_t)findModel(r.car);
  CarPaint p;
  car3d::paintOf(CAR_MODELS[l.model[0]], p);
  memcpy(p.body, r.body, 3);
  memcpy(p.vinyl, r.vinyl, 3);
  p.pattern = r.pattern;
  l.paint[0] = p;
  // after 3 defeats in a row he makes more mistakes (balance by behaviour)
  float easier = s.loss[b.rival] >= 3 ? 1.5f : 1.0f;
  l.pace[0] = r.pace;
  l.mistake[0] = r.mistake * easier;
  l.aggr[0] = r.aggr;
  l.skill[0] = r.driftSkill / (easier > 1 ? 1.1f : 1.0f);
  l.thr[0] = r.driftThr;
  g.setLineup(l);
  g.setRivals(1, 3, 1);
  return true;
}

void finishRound(Game& g, CareerSave& s, Battle& b) {
  if (b.rival < 0 || b.done) return;
  const RivalDef& r = RIVALS[b.rival];
  const RivalRound& rd = r.round[b.round];
  bool youWin = g.place() == 1;
  if (rd.fmt == CF_DRIFT) {
    b.youVal[b.round] = g.score();
    b.himVal[b.round] = g.racerPoints(1);
  } else if (rd.fmt == CF_TIME) {
    b.youVal[b.round] = g.raceMs();
    b.himVal[b.round] = rd.target;
    youWin = g.raceMs() < rd.target;
  } else if (rd.fmt == CF_TANDEM) {
    float y, h;
    g.duelTotals(y, h);
    b.youVal[b.round] = (uint32_t)(y * 10 + 0.5f);
    b.himVal[b.round] = (uint32_t)(h * 10 + 0.5f);
    youWin = g.duelWinner() == 1;
  } else if (rd.fmt == CF_PRESSURE) {  // the bars left, summed over the heats
    float y, h;
    g.duelTotals(y, h);
    b.youVal[b.round] = (uint32_t)(y + 0.5f);
    b.himVal[b.round] = (uint32_t)(h + 0.5f);
    youWin = g.duelWinner() == 1;
  } else if (rd.fmt == CF_TOUGE) {
    int yw = 0, hw = 0;
    for (int i = 0; i < g.duelHeatsDone(); i++) (g.duelHeat(i).you > g.duelHeat(i).him ? yw : hw)++;
    b.youVal[b.round] = (uint32_t)yw;
    b.himVal[b.round] = (uint32_t)hw;
    youWin = g.duelWinner() == 1;
  } else {
    float start = g.racer(0).finish - g.raceMs() / 1000.0f;
    b.youVal[b.round] = g.raceMs();
    b.himVal[b.round] = g.racer(1).finish > 0 ? (uint32_t)((g.racer(1).finish - start) * 1000) : 0;
  }
  b.newFeats |= checkFeats(g, s, rd.fmt, rd.track);
  if (int lv = addXp(s, g.carIndex(), g.score())) b.mastery = (uint8_t)lv;
  b.res[b.round] = youWin ? 1 : 0;
  if (youWin) b.you++;
  else b.them++;
  const int need = 2;  // best of 2 plus a decider, or best of 3: 2 wins
  b.round++;
  if (b.you >= need || b.them >= need || b.round >= 3) {
    b.done = true;
    b.won = b.you > b.them;
    if (b.won) {
      s.beaten |= (uint16_t)(1u << b.rival);
      int m = findModel(r.car);
      s.owned |= (uint16_t)(1u << m);
      // his car comes prepared: his paint and level 1 in every part
      memcpy(s.paint[m].body, r.body, 3);
      memcpy(s.paint[m].vinyl, r.vinyl, 3);
      s.paint[m].pattern = r.pattern;
      for (int p = 0; p < 6; p++)
        if (s.parts[m][p] < 1) s.parts[m][p] = 1;
      s.credits += 2000 + 500 * (10 - r.no);
      s.rep += 400;
      s.loss[b.rival] = 0;
      s.prize = 1;
      s.prizeRival = (uint8_t)b.rival;
    } else if (s.loss[b.rival] < 255) {
      s.loss[b.rival]++;
    }
  }
}

void takePrize(CareerSave& s, int chip) {
  if (!s.prize) return;
  s.prize = 0;
  int m = findModel(RIVALS[s.prizeRival].car);
  if (chip == 0) s.credits += 1500;
  else if (chip == 1) s.repBoost = 3;
  else {  // the engine of the car you won, as far as its class allows
    for (int k = 0; k < 3; k++) {
      uint32_t c = s.credits;
      s.credits = 1u << 30;
      int r = buyPart(s, m, 0);
      s.credits = c;
      if (r) break;
    }
  }
}

}  // namespace career
