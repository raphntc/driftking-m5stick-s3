#include <cstring>
#include <vector>
// Host simulator: runs the game core headless, checks the track and the
// physics, and dumps frames (PPM + text calls JSON) for sim/render.py.
//   ./sim/run.sh builds it (see there for the file list)
#include "game.h"
#include "career.h"
#include "engine.h"
#include <cstdio>
#include <cmath>
#include <string>
#include <chrono>
#include <ctime>
#include <algorithm>

static Game game;
static Canvas canvas(240, 135);

static void dump(const char* dir, const char* name, const NetStatus& net) {
  canvas.clearCalls();
  game.render(canvas, net);
  std::string base = std::string(dir) + "/" + name;
  FILE* f = fopen((base + ".ppm").c_str(), "wb");
  fprintf(f, "P6 %d %d 255\n", canvas.w, canvas.h);
  for (uint16_t c : canvas.fb) {
    uint8_t rgb[3] = {(uint8_t)((c >> 11) << 3), (uint8_t)(((c >> 5) & 63) << 2), (uint8_t)((c & 31) << 3)};
    fwrite(rgb, 1, 3, f);
  }
  fclose(f);
  f = fopen((base + ".json").c_str(), "w");
  fprintf(f, "{\"texts\":[");
  for (size_t i = 0; i < canvas.texts.size(); i++) {
    auto& t = canvas.texts[i];
    std::string s;
    for (char ch : t.s) { if (ch == '"' || ch == '\\') s += '\\'; s += ch; }
    fprintf(f, "%s{\"x\":%d,\"y\":%d,\"d\":%d,\"f\":%d,\"c\":%u,\"s\":\"%s\"}", i ? "," : "", t.x, t.y, t.datum, t.font, t.color, s.c_str());
  }
  fprintf(f, "],\"qrs\":[");
  for (size_t i = 0; i < canvas.qrs.size(); i++) {
    auto& q = canvas.qrs[i];
    fprintf(f, "%s{\"x\":%d,\"y\":%d,\"w\":%d,\"s\":\"%s\"}", i ? "," : "", q.x, q.y, q.w, q.s.c_str());
  }
  fprintf(f, "]}\n");
  fclose(f);
}

// ---- draw cost. Host timings drift with the load of the machine, so each
// measured frame is timed next to a fixed reference frame (Por do Sol) and
// the cost is given as a ratio of the two.
static Game refGame;
static double cpuMs(Game& g, const NetStatus& net) {
  double e = 1e9;  // best of 3: ignores hiccups
  for (int r = 0; r < 3; r++) {
    timespec a, b;  // CPU time of this thread: other processes do not count
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &a);
    canvas.clearCalls();
    g.render(canvas, net);
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &b);
    e = std::min(e, (b.tv_sec - a.tv_sec) * 1e3 + (b.tv_nsec - a.tv_nsec) * 1e-6);
  }
  return e;
}
struct DrawCost {
  double x = 0, ref = 0, worst = 0;
  int n = 0;
  std::vector<double> xs, refs;
  void sample(const NetStatus& net) {
    double e = cpuMs(game, net), r = cpuMs(refGame, net);
    x += e; worst = std::max(worst, e); n++;
    ref += r;
    xs.push_back(e);
    refs.push_back(r);
  }
  double ms() const { return n ? x / n : 0; }
  double ratio() const { return ref > 0 ? x / ref : 0; }
  // the same with medians: a slow burst on a shared machine does not move it
  static double median(std::vector<double> v) {
    if (v.empty()) return 0;
    std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end());
    return v[v.size() / 2];
  }
  double medRatio() const { double r = median(refs); return r > 0 ? median(xs) / r : 0; }
};
static void initRef() {
  refGame.begin(0);
  refGame.setTrack(0);
  refGame.start();
  for (int i = 0; i < 120 * 26; i++) refGame.update(1 / 120.0f, refGame.demoInput());
}

int main(int argc, char** argv) {
  const char* out = argc > 1 ? argv[1] : "sim/out";
  int fails = 0;
  game.begin(12345);
  game.setRivals(1, 5, 0);  // drift alone unless a test asks for rivals
  initRef();

  // ---- 1. track sanity: non-adjacent parts of the track must not overlap
  const Track& t = game.track;
  float minD = 1e9; int mi = 0, mj = 0;
  for (int i = 0; i < t.n; i++)
    for (int j = 0; j < t.n; j++) {
      int d = std::abs(i - j); d = std::min(d, t.n - d);
      if (d * 12 < 260) continue;  // close along the track
      float dx = t.c[i].x - t.c[j].x, dy = t.c[i].y - t.c[j].y;
      float dd = std::sqrt(dx * dx + dy * dy);
      if (dd < minD) { minD = dd; mi = i; mj = j; }
    }
  printf("track: %d pts, length %.0f px, bbox %.0f..%.0f x %.0f..%.0f, min sep %.1f (%d,%d) need > %.0f\n",
         t.n, t.len, t.minX, t.maxX, t.minY, t.maxY, minD, mi, mj, 2 * t.wallOff + 8);
  if (minD < 2 * t.wallOff + 8) { printf("FAIL: track overlaps itself\n"); fails++; }

  NetStatus net;
  net.ssid = "DriftKing-A1B2";
  net.pass = "drift1234";
  const float dt = 1.0f / 120.0f;

  if (!getenv("DKCAREER")) {  // DKCAREER=1: only the career (quick runs while tuning it)
  // ---- 2. title / attract mode
  for (int i = 0; i < 120 * 4; i++) game.update(dt, Input());
  dump(out, "01_title_wifi", net);
  net.stations = 1;
  dump(out, "02_title_url", net);
  net.controller = true;
  dump(out, "03_title_ready", net);
  // attract mode cycle (demo, TOP 10, how to play)
  {
    const char* ini[] = {"RAF", "ACE", "K1D", "ZZZ", "MAX"};
    for (int i = 0; i < 5; i++) game.top.insert(9000 - i * 1500, ini[i]);
    const char* names[] = {"", "03b_demo", "03c_top10", "03d_howto"};
    int seen = 0;
    for (int i = 0; i < 120 * 40 && seen < 3; i++) {
      int ph = game.attractPhase();
      game.update(dt, Input());
      if (game.attractPhase() != ph && game.attractPhase() > 0) {
        for (int k = 0; k < 240; k++) game.update(dt, Input());
        dump(out, names[game.attractPhase()], net);
        seen++;
      }
    }
    if (seen < 3) { printf("FAIL: attract mode did not cycle\n"); fails++; }
  }

  // ---- 3. race driven by the bot as "player"
  game.start();
  int frame = 0;
  float maxSlip = 0, driftT = 0, grassT = 0;
  int banks = 0, wipes = 0, crashes = 0, laps = 0;
  bool dumpedDrift = false, dumpedCd = false;
  float tsim = 0;
  while (game.state() != ST_FINISH && tsim < 300) {
    Input in = game.demoInput();
    game.update(dt, in);
    tsim += dt;
    uint16_t ev = game.takeEvents();
    if (ev & (1 << EV_BANK)) { banks++; }
    if (ev & (1 << EV_WIPE)) wipes++;
    if (ev & (1 << EV_CRASH)) crashes++;
    if (ev & (1 << EV_LAP)) { laps++; printf("  lap -> %d at %.1fs score %u\n", game.lap(), tsim, game.score()); }
    if (game.drifting()) { driftT += dt; maxSlip = std::max(maxSlip, game.carSlip()); }
    if (game.carOnGrass()) grassT += dt;
    if (!dumpedCd && game.state() == ST_COUNTDOWN && tsim > 1.2f) { dump(out, "04_countdown", net); dumpedCd = true; }
    if (!dumpedDrift && game.state() == ST_RACE && game.drifting() && game.pending() > 150 && game.mult() >= 1.4f) {
      dump(out, "05_drift", net); dumpedDrift = true;
    }
    if (game.state() == ST_RACE && (++frame % 1800) == 0) {
      char nm[32]; snprintf(nm, sizeof nm, "06_race_%02d", frame / 1800);
      dump(out, nm, net);
    }
  }
  printf("race: %.1fs score %u, best lap %.2fs, drift %.1fs (max slip %.0f deg), grass %.1fs, banks %d wipes %d crashes %d\n",
         tsim, game.score(), game.bestLapMs() / 1000.0f, driftT, maxSlip * 57.3f, grassT, banks, wipes, crashes);
  if (game.state() != ST_FINISH) { printf("FAIL: bot did not finish the race\n"); fails++; }
  if (banks == 0) { printf("FAIL: no drift points banked\n"); fails++; }
  for (int i = 0; i < 120; i++) game.update(dt, Input());
  dump(out, "07_finish", net);
  if (game.topRank() < 0) { printf("FAIL: race score did not enter the TOP 10\n"); fails++; }
  else {
    int r = game.topRank();
    game.enterInitials("sim");
    if (strcmp(game.top.e[r].ini, "SIM") != 0) { printf("FAIL: initials not stored\n"); fails++; }
    else printf("top10: #%d SIM %u\n", r + 1, game.top.e[r].score);
  }

  // ---- 4. pause/resume + manual handbrake drift from standstill
  game.start();
  for (int i = 0; i < 120 * 4; i++) game.update(dt, Input());
  game.pause(true);
  dump(out, "08_paused", net);
  game.pause(false);
  for (int i = 0; i < 120 * 4; i++) game.update(dt, Input());
  Input in; in.throttle = 1;
  for (int i = 0; i < 120 * 2; i++) game.update(dt, in);
  int kmh = game.speedKmh();
  in.steer = 1; in.handbrake = true;
  for (int i = 0; i < 30; i++) game.update(dt, in);
  in.handbrake = false; in.steer = -0.4f;
  bool drifted = false;
  for (int i = 0; i < 60; i++) { game.update(dt, in); drifted |= game.drifting(); }
  printf("manual: %d km/h after 2s throttle, handbrake drift %s\n", kmh, drifted ? "OK" : "NO");
  if (!drifted) { printf("FAIL: handbrake did not start a drift\n"); fails++; }

  // ---- 5b. Parte 15 · Mp9/Mp10: the maps made on the device. Every day of a
  // year gives a valid Pista do Dia (no curve tighter than 55 px, no part
  // touching another, 3.6 to 6.5 km of the game), the same date gives the
  // same map, the bot drives a week of them; a street route with square
  // corners becomes Sua Rua and a route that goes and comes back along the
  // same street is refused
  {
    printf("\nmaps made on the device:\n");
    static const int MD[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int bad = 0, tries = 0, maxTry = 0, themes = 0;
    float minR = 1e9f, minD = 1e9f, lmin = 1e9f, lmax = 0;
    uint32_t seenTheme = 0;
    int16_t first[2] = {0, 0};
    for (int m = 0, day = 0; m < 12; m++)
      for (int dd = 1; dd <= MD[m]; dd++, day++) {
        uint32_t ymd = 20270000u + (m + 1) * 100 + dd;
        game.toTitle();
        bool ok = game.makeDaily(ymd);
        game.setTrack(TRACK_DAILY);
        float r, md;
        bool v = Game::trackValid(game.track, &r, &md);
        if (!ok || !v) { printf("  %u: not valid (R %.0f, gap %.0f)\n", ymd, r, md); bad++; }
        tries += game.genTries();
        maxTry = std::max(maxTry, game.genTries());
        minR = std::min(minR, r);
        minD = std::min(minD, md);
        lmin = std::min(lmin, game.track.len);
        lmax = std::max(lmax, game.track.len);
        seenTheme |= 1u << (TRACKS[TRACK_DAILY].theme - THEMES);
        if (day == 0) { first[0] = GEN_CTRL[0][2][0]; first[1] = GEN_CTRL[0][2][1]; }
        if (day % 52 == 0) {  // a week of them driven by the bot, start to finish
          game.setMode(0);
          game.start();
          float ts = 0;
          int bk = 0;
          while (game.state() != ST_FINISH && ts < 400) { game.update(dt, game.demoInput()); ts += dt; bk += (game.takeEvents() >> EV_BANK) & 1; }
          printf("  %u: %-24s %3d pts %4.0f px, R %3.0f, %d clips %d zones, bot %.0fs %u pts %d banks\n", ymd,
                 TRACKS[TRACK_DAILY].theme->name, game.track.n, game.track.len, r, TRACKS[TRACK_DAILY].nclips,
                 TRACKS[TRACK_DAILY].nzones, ts, game.score(), bk);
          char nm[32];
          snprintf(nm, sizeof nm, "10_dia_%u", ymd);
          if (day == 0 || day == 156) dump(out, nm, net);
          if (game.state() != ST_FINISH || !bk) { printf("FAIL: the bot cannot drive the Pista do Dia %u\n", ymd); fails++; }
        }
      }
    for (int i = 0; i < 32; i++) themes += (seenTheme >> i) & 1;
    game.toTitle();
    game.makeDaily(20270101);
    bool same = GEN_CTRL[0][2][0] == first[0] && GEN_CTRL[0][2][1] == first[1];
    printf("  365 days: %d not valid, %.2f tries a day (max %d), tightest curve %.0f px, closest parts %.0f px, "
           "laps %.0f..%.0f px, %d sceneries; the same date gives the same map: %s\n",
           bad, tries / 365.0, maxTry, minR, minD, lmin, lmax, themes, same ? "yes" : "NO");
    if (bad || !same || themes < 6) { printf("FAIL: Pista do Dia\n"); fails++; }
    // Sua Rua: a block of a city, square corners, in metres
    static const int16_t BLOCK[][2] = {{0, 0}, {420, 0}, {420, 180}, {300, 180}, {300, 320}, {520, 320},
                                       {520, 560}, {0, 560}, {0, 300}, {120, 300}, {120, 150}, {0, 150}};
    bool s1 = game.makeStreet(BLOCK, 12);
    game.setTrack(TRACK_STREET);
    float r, md;
    bool v1 = Game::trackValid(game.track, &r, &md);
    printf("  Sua Rua (a city block): %s after %d tries, %.0f px, tightest curve %.0f px, %d clips %d zones\n",
           s1 && v1 ? "ok" : "REFUSED", game.genTries(), game.track.len, r, TRACKS[TRACK_STREET].nclips, TRACKS[TRACK_STREET].nzones);
    game.setMode(0);
    game.start();
    float ts = 0;
    while (game.state() != ST_FINISH && ts < 400) { game.update(dt, game.demoInput()); ts += dt; game.takeEvents(); }
    dump(out, "10_rua", net);
    printf("  Sua Rua driven by the bot in %.0f s, %u pts\n", ts, game.score());
    if (!s1 || !v1 || game.state() != ST_FINISH) { printf("FAIL: Sua Rua from a city block\n"); fails++; }
    game.toTitle();
    static const int16_t BACK[][2] = {{0, 0}, {500, 0}, {1000, 0}, {1000, 8}, {500, 8}, {0, 8}};  // there and back
    bool s2 = game.makeStreet(BACK, 6);
    printf("  a route there and back along the same street: %s\n", s2 ? "ACCEPTED" : "refused");
    if (s2) { printf("FAIL: Sua Rua took a route that cannot be a lap\n"); fails++; }
    game.makeStreet(BLOCK, 12);  // the city block for the map checks below
    game.makeDaily(20261214);
    game.setTrack(0);
  }

  // ---- 6. every map: overlap check, bot race, captures and drawing cost
  {
    printf("\nmaps:\n");
    double baseRel = 0;
    int allClips = 0, starZones = 0;
    for (int k = 0; k < NUM_TRACKS; k++) {
      game.toTitle();
      game.setMode(0);
      game.setTrack(k);
      const Track& tk = game.track;
      float md = 1e9f;
      for (int i = 0; i < tk.n; i++)
        for (int j = i + 1; j < tk.n; j++) {
          int d = std::min(j - i, tk.n - (j - i));
          if (d * 12 < 260) continue;
          if (std::fabs(tk.h[i] - tk.h[j]) > 24) continue;  // different decks of a garage / bridge
          float dx = tk.c[i].x - tk.c[j].x, dy = tk.c[i].y - tk.c[j].y;
          md = std::min(md, std::sqrt(dx * dx + dy * dy));
        }
      if (md < 2 * tk.wallOff + 8) { printf("FAIL: %s overlaps itself (%.0f)\n", TRACKS[k].id, md); fails++; }
      game.start();
      float ts = 0;
      int bk = 0, wp = 0, cr = 0, zonesDone = 0, clipsHit = 0;
      DrawCost cost;
      bool shotA = false, shotB = false;
      std::string zs;  // zone results: 0 failed, 1..4 = 0..3 stars
      std::string medals;  // hairpin medals: 0 none .. 3 gold
      int gutters = 0, cheers = 0;
      float clipMin[8];
      for (float& v : clipMin) v = 1e9f;
      while (game.state() != ST_FINISH && ts < 400) {
        Input in = game.demoInput();
        game.update(dt, in);
        ts += dt;
        uint32_t ev = game.takeEvents();
        if (ev & (1u << EV_CROWD)) {
          cheers++;
          for (int u = 0; u < 30; u++) game.update(dt, game.demoInput());  // the stands mid-jump
          if (cheers == 1) { char cn[48]; snprintf(cn, sizeof cn, "09_map_%s_torcida", TRACKS[k].id); dump(out, cn, net); }
        }
        if (ev & (1 << EV_BANK)) bk++;
        if (ev & (1 << EV_WIPE)) wp++;
        if (ev & (1 << EV_CRASH)) cr++;
        if (ev & (1 << EV_ZONE)) { zonesDone++; zs += (char)('0' + game.lastZoneStars() + 1); if (getenv("ZPTS")) printf("    zone pts %.0f\n", game.lastZonePts()); }
        for (int q = 0; q < tk.nclips; q++) {
          const Car& cc = game.testCar();
          float fx = cc.pos.x + cosf(cc.heading) * 9 - tk.clips[q].x, fz = cc.pos.y + sinf(cc.heading) * 9 - tk.clips[q].z;
          clipMin[q] = std::min(clipMin[q], std::sqrt(fx * fx + fz * fz));
        }
        if (ev & (1 << EV_CLIP)) clipsHit++;
        if (ev & (1 << EV_MEDAL)) medals += (char)('0' + game.lastMedalTier());
        if (ev & (1 << EV_GUTTER)) gutters++;
        if (game.state() == ST_RACE && ((int)(ts * 120) % 24) == 0) cost.sample(net);  // 5 renders per second
        char nm[48];
        if (!shotA && ts > 22) { snprintf(nm, sizeof nm, "09_map_%s_a", TRACKS[k].id); dump(out, nm, net); shotA = true; }
        if (!shotB && ts > 58) { snprintf(nm, sizeof nm, "09_map_%s_b", TRACKS[k].id); dump(out, nm, net); shotB = true; }
      }
      double avg = cost.ms(), worst = cost.worst, rel = cost.ratio();
      if (k == 0) baseRel = rel;
      printf("  %-6s %3d pts %4.0f px, %3d objects | race %.1fs score %u banks %d wipes %d crashes %d zones %d clips %d | "
             "draw %.2f ms (x%.2f of Por do Sol), worst %.2f\n",
             TRACKS[k].id, tk.n, tk.len, tk.nprops, ts, game.score(), bk, wp, cr, zonesDone, clipsHit, avg,
             baseRel > 0 ? rel / baseRel : 1.0, worst);
      if (TRACKS[k].crowd) {
        printf("         the crowd cheered %d times (x5 combos)\n", cheers);
        if (!cheers) { printf("FAIL: the crowd never cheers on %s\n", TRACKS[k].id); fails++; }
      }
      if (tk.nhair) printf("         hairpin medals %s, gutter buzzes %d\n", medals.c_str(), gutters);
      if (tk.nhair && (int)medals.size() < tk.nhair * 3) { printf("FAIL: hairpin medals missing on %s\n", TRACKS[k].id); fails++; }
      if (tk.gutter && gutters == 0) { printf("FAIL: the gutter is never used on %s\n", TRACKS[k].id); fails++; }
      printf("         zone results %s, closest pass to each clip:", zs.c_str());
      for (int q = 0; q < tk.nclips; q++) printf(" %.0f", clipMin[q]);
      printf("\n");
      if (game.state() != ST_FINISH) { printf("FAIL: bot did not finish %s\n", TRACKS[k].id); fails++; }
      allClips += clipsHit;
      if (zs.find_first_of("234") != std::string::npos) starZones++;
      if (bk == 0) { printf("FAIL: no drift banked on %s\n", TRACKS[k].id); fails++; }
      if (baseRel > 0 && rel > baseRel * 1.6) { printf("FAIL: %s is too heavy to draw\n", TRACKS[k].id); fails++; }
    }
    if (allClips == 0) { printf("FAIL: the bot never hit a clipping point\n"); fails++; }
    if (starZones < NUM_TRACKS / 2) { printf("FAIL: drift zones give no stars on most maps\n"); fails++; }
    game.toTitle();
    game.setTrack(0);
  }

  // ---- 6b. Mp5 / G6: time of day and weather. The same map at 4 hours,
  // rain and fog; Monte Kiri at night in the rain must stay cheap to draw.
  {
    struct Amb { const char* id; int tod, weather; };
    static const Amb AMB[] = {{"sol", 1, 0}, {"sol", 2, 0}, {"sol", 3, 0}, {"sol", 0, 1}, {"sol", 0, 2},
                              {"orla", 3, 1}, {"neon", 0, 1}, {"kiri", 3, 1}, {"kiri", 1, 2}, {"zigue", 2, 1},
                              {"zigue", 0, 3}, {"kiri", 3, 3}};
    double ambBase = 0;
    for (const Amb& a : AMB) {
      int k = 0;
      while (k < NUM_TRACKS && strcmp(TRACKS[k].id, a.id) != 0) k++;
      game.toTitle();
      game.setMode(0);
      game.setTrack(k);
      game.setAmbient(a.tod, a.weather);
      game.setGhost(nullptr, 0, 0);  // the weather alone (drift alone races a ghost)
      game.start();
      float ts = 0;
      DrawCost cost;
      int laps0 = 0;
      bool shot = false;
      while (game.state() != ST_FINISH && ts < (a.weather == 3 ? 100 : 75)) {
        Input in = game.demoInput();
        game.update(dt, in);
        ts += dt;
        if (game.state() == ST_RACE && game.lap() <= 1 && ((int)(ts * 120) % 24) == 0) cost.sample(net);
        if (game.lap() > 1) laps0++;
        if (!shot && ts > 24) {
          char nm[48];
          snprintf(nm, sizeof nm, "10_amb_%s_%d%d", a.id, a.tod, a.weather);
          dump(out, nm, net);
          shot = true;
        }
      }
      double avg = cost.ms(), rel = cost.ratio();
      if (ambBase == 0) ambBase = rel;  // Por do Sol by day, first lap
      printf("  amb %-5s hour %d weather %d: draw %.2f ms (x%.2f), lap 1 %s\n", a.id, a.tod, a.weather, avg,
             rel / ambBase, laps0 ? "done" : "NOT done");
      if (rel > ambBase * 1.6) { printf("FAIL: %s hour %d weather %d is too heavy to draw\n", a.id, a.tod, a.weather); fails++; }
      if (!laps0) { printf("FAIL: bot did not finish lap 1 on %s hour %d weather %d\n", a.id, a.tod, a.weather); fails++; }
    }
    game.setAmbient(0, 0);
    game.toTitle();
    game.setTrack(0);
  }

  // ---- 6d. Mp3 slopes and Mp5 rain physics
  {
    auto toRace = [&](int k, int tod, int wx) {
      game.toTitle();
      game.setMode(0);
      game.setTrack(k);
      game.setAmbient(tod, wx);
      game.start();
      for (int i = 0; i < 120 * 5 && game.state() != ST_RACE; i++) game.update(dt, Input());
    };
    int kiri = 0;
    while (kiri < NUM_TRACKS && strcmp(TRACKS[kiri].id, "kiri") != 0) kiri++;
    // a car let go on the steepest part of Monte Kiri rolls downhill
    toRace(kiri, 0, 0);
    const Track& tk = game.track;
    int steep = 0;
    float worst = 0;
    for (int i = 0; i < tk.n; i++) {
      int j = (i + 4) % tk.n;
      float run = std::sqrt((tk.c[j].x - tk.c[i].x) * (tk.c[j].x - tk.c[i].x) + (tk.c[j].y - tk.c[i].y) * (tk.c[j].y - tk.c[i].y));
      float g = (tk.h[j] - tk.h[i]) / (run > 1 ? run : 1);
      if (g < worst) { worst = g; steep = i; }
    }
    auto roll = [&](bool uphill) {
      Car& c = game.testCar();
      int j = (steep + 2) % tk.n;
      V2 d = tk.c[(steep + 4) % tk.n] - tk.c[steep];
      c.pos = tk.c[j];
      c.heading = atan2f(d.y, d.x) + (uphill ? 3.14159f : 0);
      c.vel = V2(0, 0);
      c.yawRate = 0;
      c.seg = j;
      for (int i = 0; i < 120 * 2; i++) game.update(dt, Input());
      V2 f(cosf(c.heading), sinf(c.heading));
      return c.vel.x * f.x + c.vel.y * f.y;  // forward speed
    };
    float down = roll(false), up = roll(true);
    printf("slope: steepest %.0f%% at %d, let go 2 s facing down %.1f, facing up %.1f px/s\n", -worst * 100, steep, down, up);
    if (worst > -0.05f) { printf("FAIL: Monte Kiri has no real slope\n"); fails++; }
    if (!(down > 8 && up < -8)) { printf("FAIL: the slope does not pull the car downhill\n"); fails++; }
    // rain: the same steering at the same speed slides more
    auto slide = [&](int wx) {
      toRace(0, 0, wx);
      Car& c = game.testCar();
      int j = 5;
      V2 d = game.track.c[j + 1] - game.track.c[j];
      c.pos = game.track.c[j];
      c.heading = atan2f(d.y, d.x);
      c.vel = V2(cosf(c.heading), sinf(c.heading)) * 160.0f;
      c.yawRate = 0;
      c.seg = j;
      float mx = 0;
      Input in;
      in.steer = 1;
      in.throttle = 0.6f;
      for (int i = 0; i < 60; i++) { game.update(dt, in); mx = std::max(mx, game.testCar().slip); }
      return mx;
    };
    float dry = slide(0), wet = slide(1), snow = slide(3);
    printf("rain: max slip in the same turn dry %.1f deg, wet %.1f deg, snow %.1f deg\n", dry * 57.3f, wet * 57.3f, snow * 57.3f);
    if (!(wet > dry * 1.1f)) { printf("FAIL: rain does not make the car slide more\n"); fails++; }
    if (!(snow > wet)) { printf("FAIL: snow does not slide more than rain\n"); fails++; }

    // M6 / F7: Zigue-Zague has a dirt stretch; on it the same turn slides more
    int zig = 0;
    while (zig < NUM_TRACKS && strcmp(TRACKS[zig].id, "zigue") != 0) zig++;
    toRace(zig, 0, 0);
    int nd = 0, firstDirt = -1, firstAsph = -1;
    for (int i = 0; i < game.track.n; i++) {
      if (game.track.surf[i]) { nd++; if (firstDirt < 0) firstDirt = i; }
      else if (firstAsph < 0 && i > 3) firstAsph = i;
    }
    auto slideAt = [&](int j) {
      toRace(zig, 0, 0);
      Car& c = game.testCar();
      V2 d = game.track.c[(j + 1) % game.track.n] - game.track.c[j];
      c.pos = game.track.c[j];
      c.heading = atan2f(d.y, d.x);
      c.vel = V2(cosf(c.heading), sinf(c.heading)) * 160.0f;
      c.yawRate = 0;
      c.seg = j;
      float mx = 0;
      Input in;
      in.steer = 1;
      in.throttle = 0.6f;
      for (int i = 0; i < 60; i++) { game.update(dt, in); mx = std::max(mx, game.testCar().slip); }
      return mx;
    };
    float sA = firstAsph >= 0 ? slideAt(firstAsph) : 0, sD = firstDirt >= 0 ? slideAt(firstDirt + 2) : 0;
    if (firstDirt >= 0) {  // a picture of the dirt stretch with the dust
      toRace(zig, 2, 0);
      Car& c = game.testCar();
      int j = firstDirt + 6;
      V2 d = game.track.c[(j + 1) % game.track.n] - game.track.c[j];
      c.pos = game.track.c[j]; c.heading = atan2f(d.y, d.x); c.vel = V2(cosf(c.heading), sinf(c.heading)) * 150.0f; c.seg = j;
      Input in; in.steer = 0.7f; in.throttle = 1; in.handbrake = true;
      for (int i = 0; i < 40; i++) { game.update(dt, in); in.handbrake = i < 10; }
      dump(out, "10_dirt_zigue", net);
    }
    printf("dirt: %d of %d points on Zigue-Zague, max slip asphalt %.1f deg, dirt %.1f deg\n", nd, game.track.n,
           sA * 57.3f, sD * 57.3f);
    if (nd < game.track.n / 8) { printf("FAIL: Zigue-Zague has no dirt stretch\n"); fails++; }
    if (!(sD > sA * 1.05f)) { printf("FAIL: dirt does not slide more than asphalt\n"); fails++; }

    // M6 / F3-F4: a clutch kick (lift and stab the throttle) throws the tail out
    // and is counted as a special initiation; a plain turn is not
    auto kick = [&](bool doKick) {
      toRace(0, 0, 0);
      Car& c = game.testCar();
      int j = 5;
      V2 d = game.track.c[j + 1] - game.track.c[j];
      c.pos = game.track.c[j];
      c.heading = atan2f(d.y, d.x);
      c.vel = V2(cosf(c.heading), sinf(c.heading)) * 150.0f;
      c.yawRate = 0;
      c.seg = j;
      int inits0 = game.initsCount();
      float mx = 0;
      for (int i = 0; i < 60; i++) {
        Input in;
        in.steer = 0.5f;
        float t = i * dt;
        in.throttle = doKick ? ((t < 0.08f || (t > 0.16f && t < 0.24f) || t > 0.32f) ? 1.0f : 0.0f) : 1.0f;
        game.update(dt, in);
        mx = std::max(mx, game.testCar().slip);
      }
      return std::make_pair(mx, game.initsCount() - inits0);
    };
    auto plain = kick(false), kk = kick(true);
    printf("clutch kick: max slip plain %.1f deg (inits %d), kicked %.1f deg (inits %d)\n", plain.first * 57.3f,
           plain.second, kk.first * 57.3f, kk.second);
    if (!(kk.first > plain.first * 1.2f)) { printf("FAIL: the clutch kick does not throw the tail out\n"); fails++; }
    if (kk.second < 1 || plain.second != 0) { printf("FAIL: the clutch kick is not counted as an initiation\n"); fails++; }
    game.setAmbient(0, 0);
    game.toTitle();
    game.setTrack(0);
  }

  // ---- 6c. G8 cameras: chase, bumper, top-down, each also looking back
  {
    static const char* CAMS[] = {"chase", "bumper", "top"};
    for (int k : {0, 5}) {
      game.toTitle();
      game.setMode(0);
      game.setTrack(k);
      game.start();
      for (int i = 0; i < 120 * 30; i++) game.update(dt, game.demoInput());
      for (int cm = 0; cm < Game::CAM_COUNT; cm++)
        for (int lb = 0; lb < 2; lb++) {
          game.setCamera(cm);
          game.setLookBack(lb);
          char nm[48];
          snprintf(nm, sizeof nm, "11_cam_%s_%s%s", TRACKS[k].id, CAMS[cm], lb ? "_back" : "");
          dump(out, nm, net);
        }
      // every camera must keep the cost of the chase camera (+40%)
      game.setLookBack(false);
      double base = 0;
      for (int cm = 0; cm < Game::CAM_COUNT; cm++) {
        game.setCamera(cm);
        DrawCost cost;
        for (int i = 0; i < 40; i++) { for (int u = 0; u < 12; u++) game.update(dt, game.demoInput()); cost.sample(net); }
        if (cm == 0) base = cost.ratio();
        printf("  camera %-6s on %-5s: x%.2f of chase\n", CAMS[cm], TRACKS[k].id, cost.ratio() / base);
        if (cost.ratio() > base * 1.4) { printf("FAIL: camera %s too heavy\n", CAMS[cm]); fails++; }
      }
      game.setCamera(0);
    }
    game.toTitle();
    game.setTrack(0);
  }

  // ---- 7. Drift Solo: stars, ghost recorded on the 1st run and racing on the 2nd
  {
    game.toTitle();
    game.setTrack(0);
    int solo = -1;
    for (int m = 0; m < NUM_MODES; m++) if (MODES[m].ghost) solo = m;
    if (solo < 0) { printf("FAIL: no ghost mode\n"); fails++; }
    else {
      game.setMode(solo);
      game.setGhost(nullptr, 0, 0);
      float ts = 0;
      int starsEv = 0;
      game.start();
      while (game.state() != ST_FINISH && ts < 300) {
        game.update(dt, game.demoInput());
        ts += dt;
        if (game.takeEvents() & (1 << EV_STAR)) starsEv++;
      }
      int gn; uint32_t gs;
      game.ghostData(gn, gs);
      bool saved = game.takeGhostSaved();
      printf("solo: run 1 %.1fs score %u stars %d (event %d), ghost %d samples (%.1f KB) saved %d\n", ts, game.score(),
             game.runStars(), starsEv, gn, gn * sizeof(GhostSample) / 1024.0f, saved);
      if (!saved || gn < 100 || gs != game.score()) { printf("FAIL: ghost not recorded\n"); fails++; }
      if (game.runStars() < 0 || starsEv != 1) { printf("FAIL: solo stars not given\n"); fails++; }
      // run 2: lift off for 3 s so the ghost gets ahead, then race it
      game.start();
      ts = 0;
      int vis = 0, ticks = 0;
      float maxGap = 0;
      bool shot = false;
      while (game.state() != ST_FINISH && ts < 300) {
        Input in = game.demoInput();
        if (game.state() == ST_RACE && game.raceMs() < 3000) in.throttle = 0.3f;
        game.update(dt, in);
        ts += dt;
        if (game.state() == ST_RACE) {
          ticks++;
          if (game.ghostVisible()) vis++;
        }
        if (!shot && game.raceMs() > 6000) {
          dump(out, "10_ghost", net);
          shot = true;
        }
      }
      (void)maxGap;
      printf("solo: run 2 ghost visible %.0f%% of the race, score %u, ghost kept %d\n", 100.0f * vis / (ticks ? ticks : 1),
             game.score(), !game.takeGhostSaved());
      if (vis < ticks / 2) { printf("FAIL: ghost does not race alongside\n"); fails++; }
    }
    game.toTitle();
    game.setMode(0);
  }

  // ---- 8. garage (K5): every car drives differently; Trem de Drift (1.2):
  // 5 bots on the track, car-to-car contacts, drawing cost with 6 cars
  {
    printf("\ncars:\n");
    float vD = 0, vS = 0;
    int nD = 0, nS = 0;
    for (int m = 0; m < NUM_CAR_MODELS; m++) {
      game.toTitle();
      game.setMode(0);
      game.setTrack(0);
      game.setCar(m);
      // straight line in empty space: 2 s and 10 s of throttle
      game.noWalls = true;
      Car& tc = game.testCar();
      tc = Car();
      tc.model = (uint8_t)m;
      Input full;
      full.throttle = 1;
      float v2 = 0;
      for (int i = 0; i < 120 * 10; i++) {
        game.testStep(full, dt);
        if (i == 239) v2 = tc.speed;
      }
      float v10 = tc.speed;
      game.noWalls = false;
      // a race with the autopilot
      game.toTitle();
      game.start();
      float ts = 0;
      int cr = 0;
      while (game.state() != ST_FINISH && ts < 400) {
        game.update(dt, game.demoInput());
        ts += dt;
        if (game.takeEvents() & (1 << EV_CRASH)) cr++;
      }
      const CarSpec& sp = CAR_MODELS[m].spec;
      printf("  %-13s %s  %3.0f km/h after 2 s, top %3.0f km/h | race %.1fs score %6u crashes %d\n", CAR_MODELS[m].name,
             CLASS_NAMES[sp.cls], v2 * 0.94f, v10 * 0.94f, ts, game.score(), cr);
      if (game.state() != ST_FINISH) { printf("FAIL: %s does not finish the race\n", CAR_MODELS[m].id); fails++; }
      if (sp.cls == CLS_D) { vD += v10; nD++; }
      if (sp.cls == CLS_S) { vS += v10; nS++; }
    }
    if (nD && nS && vS / nS < vD / nD * 1.2f) { printf("FAIL: class S is not faster than class D\n"); fails++; }
    game.setCar(0);

    // collision: two cars nose to nose, closing at 120 px/s
    game.toTitle();
    game.setTrack(0);
    game.testSpawnBots(1);
    {
      Car& a = game.testCar();
      Car& b = game.testBot(0);
      a.pos = V2(500, 500); a.heading = 0; a.vel = V2(60, 0); a.yawRate = 0;
      b.pos = V2(512, 501); b.heading = 3.14159f; b.vel = V2(-60, 0); b.yawRate = 0;
      int h0 = game.carHits();
      game.testCollide();
      float gap = std::sqrt((b.pos.x - a.pos.x) * (b.pos.x - a.pos.x) + (b.pos.y - a.pos.y) * (b.pos.y - a.pos.y));
      printf("collision: gap %.1f px, speeds after %.0f / %.0f px/s, spin %.2f / %.2f, hits %d\n", gap, a.vel.x, b.vel.x,
             a.yawRate, b.yawRate, game.carHits() - h0);
      if (game.carHits() - h0 != 1 || a.vel.x > 0 || b.vel.x < 0 || gap < 12.5f) { printf("FAIL: car-to-car collision\n"); fails++; }
    }

    int trem = -1;
    for (int m = 0; m < NUM_MODES; m++) if (!MODES[m].race && !MODES[m].duel && !MODES[m].traffic) trem = m;  // drift with 5 rivals
    if (trem < 0) { printf("FAIL: no drift mode\n"); fails++; }
    game.setRivals(1, 5, 5);
    const char* MAPS[] = {"sol", "orla", "kiri"};
    for (const char* id : MAPS) {
      if (trem < 0) break;
      int k = 0;
      while (k < NUM_TRACKS && strcmp(TRACKS[k].id, id) != 0) k++;
      game.toTitle();
      game.setMode(trem);
      game.setTrack(k);
      game.start();
      float ts = 0, travel[5] = {};
      int lastSeg[5];
      for (int b = 0; b < game.botCount(); b++) lastSeg[b] = game.bot(b).seg;
      DrawCost cost, bare;  // the same frames with and without the bots drawn
      bool shot = false, bad = false;
      int near = 0;
      while (game.state() != ST_FINISH && ts < 400) {
        game.update(dt, game.demoInput());
        ts += dt;
        game.takeEvents();
        const Track& tk = game.track;
        int inView = 0;
        for (int b = 0; b < game.botCount(); b++) {
          const Car& bc = game.bot(b);
          if (!(bc.pos.x == bc.pos.x) || !(bc.speed < 1000)) bad = true;
          int d = (bc.seg - lastSeg[b] + tk.n) % tk.n;
          if (d < tk.n / 4) travel[b] += d;
          lastSeg[b] = bc.seg;
          float dx = bc.pos.x - game.testCar().pos.x, dz = bc.pos.y - game.testCar().pos.y;
          if (dx * dx + dz * dz < 160 * 160) inView++;
        }
        if (game.state() == ST_RACE && ((int)(ts * 120) % 24) == 0 && inView >= 2) {
          cost.sample(net);
          game.hideBots = true;
          bare.sample(net);
          game.hideBots = false;
          near++;
        }
        if (!shot && game.state() == ST_RACE && game.raceMs() > 4000) {
          char nm[48];
          snprintf(nm, sizeof nm, "11_trem_%s", id);
          dump(out, nm, net);
          shot = true;
        }
      }
      float minLaps = 1e9f;
      for (int b = 0; b < game.botCount(); b++) minLaps = std::min(minLaps, travel[b] / game.track.n);
      double carsAdd = cost.medRatio() - bare.medRatio();
      printf("trem %-5s: %d bots, race %.1fs score %u, slowest bot %.1f laps, contacts %d, draw x%.2f of Por do Sol "
             "(map x%.2f + cars x%.2f, %d frames with 3+ cars)\n",
             id, game.botCount(), ts, game.score(), minLaps, game.carHits(), cost.ratio(), bare.ratio(), carsAdd, near);
      if (game.botCount() != 5) { printf("FAIL: trem without 5 bots\n"); fails++; }
      if (bad) { printf("FAIL: a bot went NaN\n"); fails++; }
      if (game.state() != ST_FINISH) { printf("FAIL: trem race on %s not finished\n", id); fails++; }
      if (minLaps < 1.5f) { printf("FAIL: a bot got stuck on %s\n", id); fails++; }
      // the 5 bots in view may add up to 0.40x of Por do Sol to the same
      // frames (the maps alone must stay under 1.6x, section 6). The frames
      // themselves differ between machines (the race is not bit-identical), so
      // the cars are measured against the very same frames without them.
      // (0.40: the grid start puts 5 big cars right in front of the camera;
      // the CPU-time ratio also moves ~0.05 between machines. Medians, as a
      // slow burst on the CI machine once made the mean x0.46 for x0.14)
      if (carsAdd > 0.40) { printf("FAIL: 6 cars too heavy to draw on %s\n", id); fails++; }
      if (cost.ratio() > 2.0) { printf("FAIL: %s with 6 cars over 2x of Por do Sol\n", id); fails++; }
    }

    // ---- Mp4: Hora do Rush. The autopilot rides the city with the traffic:
    // grazes happen, the traffic is the same run after run (one seed), and the
    // Orla with 8 civil cars stays cheap to draw (>= 25 fps, PLANO Parte 12)
    int rush = -1, grazesAll = 0;
    for (int m = 0; m < NUM_MODES; m++) if (MODES[m].traffic >= 2) rush = m;
    if (rush < 0) { printf("FAIL: no rush hour mode\n"); fails++; }
    game.setRivals(1, 5, 0);
    const char* RMAPS[] = {"orla", "porto", "sol", "centro"};
    for (const char* id : RMAPS) {
      if (rush < 0) break;
      int k = 0;
      while (k < NUM_TRACKS && strcmp(TRACKS[k].id, id) != 0) k++;
      uint32_t sc[2] = {};
      int grazes = 0, weaves = 0, touches = 0, hits = 0, maxView = 0, redStops = 0;
      float ts = 0;
      DrawCost cost, bare;
      std::vector<uint32_t> trace;  // the state, frame by frame, of the first run
      bool diverged = false;
      for (int rep = 0; rep < 2; rep++) {
        game.toTitle();
        game.setMode(rush);
        game.setTrack(k);
        game.start();
        ts = 0;
        bool shot = false, bad = false;
        int evG = 0, frame = 0;
        while (game.state() != ST_FINISH && ts < 300) {
          game.update(dt, game.demoInput());
          ts += dt;
          uint32_t ev = game.takeEvents();
          if (ev & (1u << EV_GRAZE)) evG++;
          {  // where does the second run part from the first?
            auto mix = [](uint32_t h, float f) { uint32_t u; memcpy(&u, &f, 4); return (h ^ u) * 16777619u; };
            const Car& pc = game.testCar();
            uint32_t hp = mix(mix(mix(2166136261u, pc.pos.x), pc.pos.y), pc.heading), hb = 2166136261u, ht = 2166136261u;
            for (int q = 0; q < game.botCount(); q++) hb = mix(mix(hb, game.bot(q).pos.x), game.bot(q).pos.y);
            for (int q = 0; q < game.trafficCount(); q++) ht = mix(mix(ht, game.traffic(q).s), game.traffic(q).off);
            size_t fi = (size_t)frame++;
            if (rep == 0) { trace.push_back(hp); trace.push_back(hb); trace.push_back(ht); }
            else if (!diverged && fi * 3 + 2 < trace.size() &&
                     (trace[fi * 3] != hp || trace[fi * 3 + 1] != hb || trace[fi * 3 + 2] != ht)) {
              diverged = true;
              printf("rush  %s: the second run parts at %.2fs:%s%s%s\n", id, ts, trace[fi * 3] != hp ? " player" : "",
                     trace[fi * 3 + 1] != hb ? " rival" : "", trace[fi * 3 + 2] != ht ? " traffic" : "");
            }
          }
          int inView = 0;
          for (int q = 0; q < game.trafficCount(); q++) {
            const TrafficCar& tc = game.traffic(q);
            if (!(tc.pos.x == tc.pos.x)) bad = true;
            float dx = tc.pos.x - game.testCar().pos.x, dz = tc.pos.y - game.testCar().pos.y;
            if (dx * dx + dz * dz < 200 * 200) inView++;
          }
          maxView = std::max(maxView, inView);
          for (int q = 0; q < game.trafficCount() && game.lightCount(); q++) {  // Mp6: waiting at a red light
            const TrafficCar& tc = game.traffic(q);
            float d = game.lightStopDistAt(tc.s);
            if (tc.v < 1 && d >= 0 && d < 60) redStops++;
          }
          if (rep == 0 && !strcmp(id, "orla") && game.state() == ST_RACE && ((int)(ts * 120) % 24) == 0 && inView >= 2) {
            cost.sample(net);
            game.hideTraffic = true;
            bare.sample(net);
            game.hideTraffic = false;
          }
          if (rep == 0 && !shot && game.state() == ST_RACE && inView >= 3 && game.raceMs() > 6000) {
            char nm[48];
            snprintf(nm, sizeof nm, "17_rush_%s", id);
            dump(out, nm, net);
            shot = true;
          }
        }
        if (bad) { printf("FAIL: a traffic car went NaN on %s\n", id); fails++; }
        if (game.state() != ST_FINISH) { printf("FAIL: rush hour on %s not finished\n", id); fails++; }
        sc[rep] = game.score();
        const Game::RunStats& rs = game.runStats();
        if (rep == 0) { grazes = rs.grazes; weaves = rs.weaves; touches = rs.touches; hits = rs.trafficHits; }
        if (rep == 0 && evG != rs.grazes) { printf("FAIL: graze events %d for %d grazes\n", evG, rs.grazes); fails++; }
      }
      printf("rush  %-5s: %d civil cars (up to %d near), %.1fs score %u, grazes %d weaves %d touches %d hits %d",
             id, game.trafficCount(), maxView, ts, sc[0], grazes, weaves, touches, hits);
      if (cost.n) printf(", draw x%.2f of Por do Sol (traffic x%.2f, %d frames)", cost.medRatio(), cost.medRatio() - bare.medRatio(), cost.n);
      if (game.lightCount()) printf(", %.1fs of cars waiting at red lights", redStops * dt / 2);
      printf("\n");
      if (game.lightCount() && redStops < 120) { printf("FAIL: the traffic does not stop at the red lights on %s\n", id); fails++; }
      if (game.trafficCount() != 8) { printf("FAIL: rush hour without 8 civil cars on %s\n", id); fails++; }
      if (sc[0] != sc[1]) { printf("FAIL: rush hour on %s not repeatable (%u vs %u)\n", id, sc[0], sc[1]); fails++; }
      if (maxView < 3) { printf("FAIL: no traffic around the player on %s\n", id); fails++; }
      if (hits > 3) { printf("FAIL: the autopilot crashes into the traffic on %s (%d)\n", id, hits); fails++; }
      if (cost.n && cost.medRatio() > 1.6) { printf("FAIL: the Orla with traffic over 1.6x of Por do Sol (25 fps)\n"); fails++; }
      grazesAll += grazes;
    }
    if (rush >= 0 && grazesAll < 3) { printf("FAIL: rush hour without grazes (%d)\n", grazesAll); fails++; }

    // ---- G10: the Elevado passes over itself. With the depth buffer the
    // viaduct's underside never covers the road seen from the deck (the
    // dashed centre line stays in sight), and it stays cheap to draw
    {
      int ke = 0;
      while (ke < NUM_TRACKS && strcmp(TRACKS[ke].id, "elevado") != 0) ke++;
      int race = -1;
      for (int m = 0; m < NUM_MODES; m++) if (MODES[m].race && !MODES[m].sprint) race = m;
      game.setRivals(1, 3, 0);
      game.toTitle();
      game.setMode(race);
      game.setTrack(ke);
      game.start();
      float ts = 0;
      int deckFrames = 0, errZ = 0, errNoZ = 0, shot = 0;
      DrawCost cost, costNZ;
      static std::vector<uint16_t> ref;
      // pixels of the road ahead (below the horizon, around the car) that the
      // viaduct's slab and pillars changed: on the deck they must not show there
      auto deckDiff = [&](bool depth) {
        game.hideDeck = true;
        game.render(canvas, net);
        ref = canvas.fb;
        game.hideDeck = false;
        game.noDepth = !depth;
        game.render(canvas, net);
        game.noDepth = false;
        int cnt = 0;
        for (int y = 75; y < 135; y++)
          for (int x = 50; x < 190; x++) cnt += canvas.fb[y * 240 + x] != ref[y * 240 + x];
        return cnt;
      };
      while (game.state() != ST_FINISH && ts < 200) {
        game.update(dt, game.demoInput());
        ts += dt;
        game.takeEvents();
        const Car& c = game.testCar();
        if (game.state() != ST_RACE || ((int)(ts * 120) % 12) != 0) continue;
        cost.sample(net);
        game.noDepth = true;
        costNZ.sample(net);
        game.noDepth = false;
        if (game.track.h[c.seg] > 30) {
          deckFrames++;
          errZ += deckDiff(true) > 40;
          errNoZ += deckDiff(false) > 40;
          if (!shot) { dump(out, "19_elevado_viaduto", net); shot = 1; }
        }
        float pm = c.seg * 1000.0f / game.track.n;
        if (shot == 1 && pm > 690 && pm < 700) { dump(out, "19_elevado_embaixo", net); shot = 2; }
      }
      printf("elevado: race %.1fs, %d frames on the viaduct, drawing errors on the road in %d (%d with the painter's order alone), "
             "draw x%.2f of Por do Sol (x%.2f without the depth buffer)\n", game.raceMs() / 1000.0f, deckFrames, errZ, errNoZ,
             cost.medRatio(), costNZ.medRatio());
      if (game.state() != ST_FINISH) { printf("FAIL: Elevado race not finished\n"); fails++; }
      if (deckFrames < 10 || errZ > 0) { printf("FAIL: drawing error on the Elevado viaduct\n"); fails++; }
      if (cost.medRatio() > 1.6) { printf("FAIL: the Elevado over 1.6x of Por do Sol\n"); fails++; }
    }

    // ---- Mp7: live events. The train at the Centro's level crossing, the
    // Porto's drawbridge (detour or wait) and crane, the Cidade Neon blackout.
    // Nobody goes through a closed road, the races end, the city goes dark.
    {
      struct LiveRun { const char* map; int mode; bool detour; };
      int rmode = -1, smode = -1, dmode = -1;
      for (int m = 0; m < NUM_MODES; m++) {
        if (MODES[m].race && !MODES[m].sprint) rmode = m;
        if (MODES[m].sprint) smode = m;
        if (!MODES[m].race && !MODES[m].duel && !MODES[m].traffic && dmode < 0) dmode = m;
      }
      const LiveRun RUNS[] = {{"centro", smode, false}, {"porto", rmode, true}, {"porto", rmode, false}, {"cneon", dmode, false}, {"patio", rmode, false}};
      for (const LiveRun& R : RUNS) {
        int k = 0;
        while (k < NUM_TRACKS && strcmp(TRACKS[k].id, R.map) != 0) k++;
        game.setRivals(1, R.mode == dmode ? 0 : 3, 0);
        game.toTitle();
        game.setMode(R.mode);
        game.setTrack(k);
        game.noDetour = !R.detour;
        game.start();
        const Track& tk = game.track;
        float ts = 0, inBlock = 0, detourT = 0, waitT = 0, lumOn = 0, lumOff = 0;
        int evLive = 0, kinds = 0, trainBonus = 0, crashes = 0, shots = 0, nOn = 0, nOff = 0;
        auto lum = [&]() {
          double s = 0;
          for (int y = 0; y < 100; y++)
            for (int x = 0; x < 240; x += 2) {
              uint16_t p = canvas.fb[y * 240 + x];
              s += ((p >> 11) << 3) + (((p >> 5) & 63) << 2) + ((p & 31) << 3);
            }
          return (float)(s / (100 * 120 * 3));
        };
        while (game.state() != ST_FINISH && ts < 260) {
          game.update(dt, game.demoInput());
          ts += dt;
          uint32_t ev = game.takeEvents();
          if (ev & (1u << EV_LIVE)) { evLive++; kinds |= 1 << game.liveKind(); }
          if (ev & (1u << EV_TRAIN)) trainBonus++;
          if (ev & (1u << EV_CRASH)) crashes++;
          if (game.state() != ST_RACE) continue;
          for (int q = 0; q <= game.botCount(); q++) {  // nobody inside a closed stretch
            const Car& c = q ? game.bot(q - 1) : game.testCar();
            if (c.onBr) continue;
            for (int L = 0; L < tk.nlive; L++) {
              float f, t;
              if (!game.liveBlock(L, f, t)) continue;
              float s = tk.sd[c.seg], d = s - (f + t) * 0.5f;
              if (d > tk.len / 2) d -= tk.len;
              if (d < -tk.len / 2) d += tk.len;
              if (fabsf(d) < (t - f) * 0.5f - 2) inBlock += dt;
            }
          }
          const Car& c = game.testCar();
          bool stopping = false;
          for (int L = 0; L < tk.nlive; L++) stopping |= tk.live[L].kind == LIVE_BRIDGE && game.liveStopping(L);
          if (stopping && c.onBr) detourT += dt;
          if (c.speed < 3) waitT += dt;
          if (((int)(ts * 120) % 24) == 0) {
            for (int L = 0; L < tk.nlive; L++) {
              const Track::LiveInst& Lv = tk.live[L];
              int d = (Lv.seg - c.seg + tk.n) % tk.n;
              char nm[48] = "";
              if (Lv.kind == LIVE_TRAIN && d < 22 && fabsf(game.trainPos(L)) < 90 && !(shots & 1)) { snprintf(nm, 48, "20_%s_trem", R.map); shots |= 1; }
              if (Lv.kind == LIVE_BRIDGE && !R.detour && d < 16 && game.bridgeAngle(L) > 0.6f && !(shots & 2)) { snprintf(nm, 48, "20_%s_ponte", R.map); shots |= 2; }
              int side; float y;
              if (Lv.kind == LIVE_CRANE && d > 3 && d < 16 && game.craneDown(L, side, y) && !(shots & 4)) { snprintf(nm, 48, "20_%s_guindaste", R.map); shots |= 4; }
              if (nm[0]) dump(out, nm, net);
            }
            float bo = game.blackout();
            if (tk.nlive && tk.live[0].kind == LIVE_BLACKOUT && (bo == 1 || bo == 0) && (nOn + nOff) < 400) {
              game.render(canvas, net);
              if (bo > 0) { lumOff += lum(); nOff++; if (!(shots & 8) && game.liveT(0) > 5) { dump(out, "20_cneon_apagao", net); shots |= 8; } }
              else { lumOn += lum(); nOn++; }
            }
          }
        }
        game.noDetour = false;
        printf("live  %-6s%s: race %.1fs, place %d, events %d (kinds %x), inside a closed road %.1fs, on the detour %.1fs, "
               "stopped %.1fs, train bonus %d, crashes %d", R.map, R.detour ? "" : (strcmp(R.map, "porto") ? "" : " (waits)"),
               game.raceMs() / 1000.0f, game.place(), evLive, kinds, inBlock, detourT, waitT, trainBonus, crashes);
        if (nOff) printf(", blackout brightness x%.2f", (lumOff / nOff) / (lumOn / fmaxf(1, nOn)));
        printf("\n");
        if (game.state() != ST_FINISH) { printf("FAIL: %s with live events not finished\n", R.map); fails++; }
        if (!evLive) { printf("FAIL: no live event on %s\n", R.map); fails++; }
        if (inBlock > 0.2f) { printf("FAIL: a car went through the closed road on %s\n", R.map); fails++; }
        if (!strcmp(R.map, "porto") && R.detour && detourT < 2) { printf("FAIL: no detour around the raised bridge\n"); fails++; }
        if (!strcmp(R.map, "porto") && !R.detour && waitT < 2) { printf("FAIL: nobody waited at the raised bridge\n"); fails++; }
        if (!strcmp(R.map, "porto") && !(kinds & (1 << LIVE_CRANE))) { printf("FAIL: the crane never moved\n"); fails++; }
        if (!strcmp(R.map, "cneon") && (!nOff || lumOff / nOff > 0.75f * lumOn / fmaxf(1, nOn))) { printf("FAIL: the blackout does not darken the city\n"); fails++; }
      }
    }

    // ---- Mp6: Sprint A->B across the Centro against 3 rivals, with and
    // without the shortcut: it ends at B (not a lap), the shortcut is road
    // (no wall hit on it) and saves time
    int sprint = -1;
    for (int m = 0; m < NUM_MODES; m++) if (MODES[m].sprint) sprint = m;
    if (sprint < 0) { printf("FAIL: no sprint mode\n"); fails++; }
    else {
      int k = firstTrackOf(sprint);
      float tm[2] = {}, tj[2] = {};  // tj: time to just past the shortcut's exit (before the train)
      game.setRivals(1, 3, 0);
      for (int sc = 0; sc < 2; sc++) {
        game.toTitle();
        game.setMode(sprint);
        game.setTrack(k);
        game.takeShortcut = sc;
        game.start();
        float ts = 0;
        int took = 0, crash = 0, onBrT = 0, shot = 0;
        while (game.state() != ST_FINISH && ts < 150) {
          game.update(dt, game.demoInput());
          ts += dt;
          uint32_t ev = game.takeEvents();
          if (ev & (1u << EV_SHORTCUT)) took++;
          const Car& c = game.testCar();
          if (c.onBr) { onBrT++; if (ev & (1u << EV_CRASH)) crash++; }
          if (!tj[sc] && !c.onBr && c.seg > game.track.bTo + 20 && c.seg < game.track.bTo + 60) tj[sc] = ts;
          if (sc && c.onBr && c.bseg > game.track.bn / 2 && !shot) { dump(out, "18_centro_atalho", net); shot = 1; }
          if (!sc && shot < 2 && game.state() == ST_RACE && (game.track.lightSeg[1] - c.seg + game.track.n) % game.track.n == 7) {
            dump(out, "18_centro_semaforo", net);
            shot = 2;
          }
        }
        tm[sc] = game.raceMs() / 1000.0f;
        int endSeg = game.testCar().seg;
        printf("sprint %s %s: %.1fs, place %d of %d, shortcut taken %d (%.1fs on it, %d wall hits there), ended at point %d (B = %d of %d)\n",
               TRACKS[k].id, sc ? "with the shortcut" : "around the block", tm[sc], game.place(), game.botCount() + 1, took,
               onBrT * dt, crash, endSeg, game.track.sprintEnd, game.track.n);
        if (game.state() != ST_FINISH) { printf("FAIL: sprint not finished\n"); fails++; }
        if (std::abs(endSeg - game.track.sprintEnd) > 40) { printf("FAIL: the sprint did not end at B\n"); fails++; }
        if (sc && (!took || onBrT * dt < 1)) { printf("FAIL: the autopilot did not take the shortcut\n"); fails++; }
        if (!sc && took) { printf("FAIL: shortcut without asking\n"); fails++; }
        if (crash) { printf("FAIL: wall hits on the shortcut\n"); fails++; }
      }
      game.takeShortcut = false;
      printf("sprint: time to the shortcut's exit %.1fs around vs %.1fs through\n", tj[0], tj[1]);
      if (!tj[0] || !tj[1] || tj[1] > tj[0] - 3) { printf("FAIL: the shortcut does not save time (%.1f vs %.1f)\n", tj[1], tj[0]); fails++; }
      if (tm[1] > tm[0]) { printf("FAIL: the shortcut loses the sprint (%.1f vs %.1f)\n", tm[1], tm[0]); fails++; }
    }

    // ---- Parte 9: race against the AI (MECANICAS 6.4)
    int corrida = -1;
    for (int m = 0; m < NUM_MODES; m++) if (MODES[m].race && !MODES[m].sprint) corrida = m;
    if (corrida < 0) { printf("FAIL: no race mode\n"); fails++; }
    else {
      int raceMaps[16], nRaceMaps = 0;
      for (int t = 0; t < NUM_TRACKS; t++) if (modeHasTrack(corrida, t)) raceMaps[nRaceMaps++] = t;
      // 50 races: 3 levels, 3..5 rivals, every map, a few cars; the player is
      // the autopilot (a steady, average driver)
      int wins = 0, losses = 0, races = 0, dnf = 0, stuck = 0;
      int placeHist[7] = {};
      double lvlT[3] = {}; int lvlN[3] = {};
      for (int r = 0; r < 50; r++) {
        int lvl = r % 3, cnt = 3 + (r / 3) % 3, tk = raceMaps[r % nRaceMaps], cm = (r * 5) % NUM_CAR_MODELS;
        game.toTitle();
        game.setMode(corrida);
        game.setTrack(tk);
        game.setCar(cm);
        game.setRivals(lvl, cnt);
        game.start();
        float ts = 0, after = 0;
        bool bad = false;
        while (ts < 600) {
          game.update(dt, game.demoInput());
          ts += dt;
          game.takeEvents();
          for (int b = 0; b < game.botCount(); b++) {
            const Car& bc = game.bot(b);
            if (!(bc.pos.x == bc.pos.x) || !(bc.speed < 1000)) bad = true;
          }
          if (r == 1 && game.state() == ST_RACE && game.raceMs() > 9000 && game.raceMs() < 9000 + 10) dump(out, "12_corrida", net);
          if (game.state() == ST_FINISH) {
            bool all = true;
            for (int b = 1; b < game.racers(); b++) all = all && game.racer(b).finish > 0;
            after += dt;
            if (all || after > 90) break;
          }
        }
        if (r == 1) dump(out, "13_corrida_fim", net);
        races++;
        if (bad) { printf("FAIL: AI went NaN (race %d)\n", r); fails++; }
        if (game.state() != ST_FINISH) { printf("FAIL: race %d not finished by the player\n", r); fails++; continue; }
        if (game.botCount() != cnt) { printf("FAIL: race %d with %d rivals, asked %d\n", r, game.botCount(), cnt); fails++; }
        int p = game.place();
        placeHist[p]++;
        if (getenv("DKRACE")) {
          printf("  r%02d lvl%d trk%d car%-2d place %d player %.1f:", r, lvl, tk, cm, p, game.raceMs() / 1000.0f);
          for (int b = 1; b < game.racers(); b++) printf(" %.1f", game.racer(b).finish - (game.racer(0).finish - game.raceMs() / 1000.0f));
          printf("\n");
        }
        if (p == 1) wins++;
        if (p == game.racers()) losses++;
        stuck += game.stuckEvents();
        for (int b = 1; b < game.racers(); b++) {
          const Racer& rc = game.racer(b);
          if (rc.finish <= 0) { dnf++; continue; }
          lvlT[lvl] += rc.finish - (game.racer(0).finish - game.raceMs() / 1000.0f);
          lvlN[lvl]++;
        }
      }
      // the levels alone (no balance by the gap): the same maps and cars
      for (int i = 0; i < 3; i++) lvlT[i] = lvlN[i] = 0;
      game.aiBand = false;
      int spins = 0, aiLaps = 0;
      bool spinning[Game::MAX_BOTS] = {};
      for (int r = 0; r < 3 * nRaceMaps; r++) {  // every map at the three levels
        int lvl = r % 3, tk = raceMaps[(r / 3) % nRaceMaps];
        game.toTitle();
        game.setMode(corrida);
        game.setTrack(tk);
        game.setCar(0);
        game.setRivals(lvl, 5);
        game.start();
        float ts = 0;
        while (ts < 600) {
          game.update(dt, game.demoInput());
          ts += dt;
          game.takeEvents();
          for (int b = 0; b < game.botCount(); b++) {  // a spin: going sideways or backwards at speed
            const Car& bc = game.bot(b);
            float va = std::atan2(bc.vel.y, bc.vel.x), d = std::fabs(std::remainder(va - bc.heading, 6.2831853f));
            bool sp = bc.speed > 60 && d > 1.57f && game.racer(b + 1).finish <= 0;
            if (sp && !spinning[b] && getenv("DKSPIN") && spins < 20)
              printf("  spin bot %d lvl %d trk %d t %.1f seg %d speed %.0f\n", b, lvl, tk, ts, bc.seg, bc.speed);
            if (sp && !spinning[b]) spins++;
            spinning[b] = sp;
          }
          bool all = game.state() == ST_FINISH;
          for (int b = 1; b < game.racers(); b++) all = all && game.racer(b).finish > 0;
          if (all) break;
        }
        float start = game.racer(0).finish - game.raceMs() / 1000.0f;
        for (int b = 1; b < game.racers(); b++)
          if (game.racer(b).finish > 0) { lvlT[lvl] += game.racer(b).finish - start; lvlN[lvl]++; aiLaps += game.laps(); }
      }
      printf("corrida: %d AI laps on every map, %d spins\n", aiLaps, spins);
      if (spins > aiLaps / 50) { printf("FAIL: AI spins too often\n"); fails++; }
      game.aiBand = true;
      double t0 = lvlT[0] / std::max(1, lvlN[0]), t1 = lvlT[1] / std::max(1, lvlN[1]), t2 = lvlT[2] / std::max(1, lvlN[2]);
      printf("corrida: %d races, player places 1..6 = %d %d %d %d %d %d, AI not finishing %d, AI put back %d\n", races,
             placeHist[1], placeHist[2], placeHist[3], placeHist[4], placeHist[5], placeHist[6], dnf, stuck);
      printf("corrida: AI race time by level %.1f / %.1f / %.1f s (gaps %.1f%%, %.1f%%)\n", t0, t1, t2,
             (t0 / t1 - 1) * 100, (t1 / t2 - 1) * 100);
      if (dnf) { printf("FAIL: AI cars did not finish\n"); fails++; }
      if (stuck > races / 2) { printf("FAIL: AI stuck too often\n"); fails++; }
      if (wins == 0 || losses == 0) { printf("FAIL: the player always wins or never wins\n"); fails++; }
      if (t0 / t1 < 1.03 || t0 / t1 > 1.08 || t1 / t2 < 1.03 || t1 / t2 > 1.08) {
        printf("FAIL: AI levels not 3-8%% apart\n"); fails++;
      }
    }
    game.setCar(0);
    // ---- Drift with rivals: they score like the player, the most points wins
    {
      int dm = -1;
      for (int m = 0; m < NUM_MODES; m++) if (!MODES[m].race && !MODES[m].duel && !MODES[m].traffic) dm = m;
      int dMaps[16], nd = 0, wins = 0, losses = 0, zero = 0, races = 0;
      for (int t = 0; t < NUM_TRACKS; t++) if (modeHasTrack(dm, t)) dMaps[nd++] = t;
      double lv[3] = {}; int lvn[3] = {};
      for (int r = 0; r < 3 * nd; r++) {  // every map at the three levels
        int lvl = r % 3, cnt = 1 + (r / 3) % 5, tk = dMaps[(r / 3) % nd];
        game.setRivals(lvl, 5, cnt);
        game.toTitle();
        game.setMode(dm);
        game.setTrack(tk);
        game.setCar((r * 7) % NUM_CAR_MODELS);
        game.start();
        float ts = 0;
        while (game.state() != ST_FINISH && ts < 400) { game.update(dt, game.demoInput()); ts += dt; game.takeEvents(); }
        if (game.state() != ST_FINISH || game.botCount() != cnt) { printf("FAIL: drift race %d (%d rivals)\n", r, game.botCount()); fails++; continue; }
        races++;
        int p = game.place();
        wins += p == 1;
        losses += p == game.racers();
        for (int b = 1; b < game.racers(); b++) {
          uint32_t pts = game.racerPoints(b);
          if (pts == 0) zero++;
          lv[lvl] += pts; lvn[lvl]++;
        }
        if (getenv("DKRACE")) {
          printf("  d%02d lvl%d %-8s place %d/%d  you %u:", r, lvl, TRACKS[tk].id, p, game.racers(), game.score());
          for (int b = 1; b < game.racers(); b++) printf(" %u", game.racerPoints(b));
          printf("\n");
        }
        if (r == 4) dump(out, "14_drift_rivais_fim", net);
      }
      double a0 = lv[0] / std::max(1, lvn[0]), a1 = lv[1] / std::max(1, lvn[1]), a2 = lv[2] / std::max(1, lvn[2]);
      printf("drift: %d races with 1-5 rivals, player won %d and was last %d, rival points by level %.0f / %.0f / %.0f\n",
             races, wins, losses, a0, a1, a2);
      if (zero) { printf("FAIL: %d drift rivals made no points\n", zero); fails++; }
      if (wins == 0 || losses == 0) { printf("FAIL: drift: the player always wins or never wins\n"); fails++; }
      if (!(a0 < a1 && a1 < a2)) { printf("FAIL: drift rival levels out of order\n"); fails++; }
    }
    game.setRivals(1, 5, 0);
    game.toTitle();
    game.setMode(0);
    game.setTrack(0);
  }

  // ---- 8b. phone HUD (Ct3): gears go up with the speed, the rpm stays in the
  // dial and the drift angle shows up while drifting
  {
    game.setMode(0);
    game.setTrack(0);
    game.start();
    int maxGear = 0, maxAng = 0, minRpm = 99999, maxRpm = 0, gearAtTop = 0, topKmh = 0, bad = 0;
    for (float ts = 0; ts < 60 && game.state() != ST_FINISH; ts += dt) {
      game.update(dt, game.demoInput());
      game.takeEvents();
      if (game.state() != ST_RACE) continue;
      int g, r, a;
      game.hudGauges(g, r, a);
      if (g < 0 || g > 5 || r < 800 || r > 8400 || a < -180 || a > 180) bad++;
      maxGear = std::max(maxGear, g);
      minRpm = std::min(minRpm, r);
      maxRpm = std::max(maxRpm, r);
      if (game.drifting()) maxAng = std::max(maxAng, abs(a));
      if (game.speedKmh() > topKmh) { topKmh = game.speedKmh(); gearAtTop = g; }
    }
    printf("\nphone HUD: gears up to %d (%d at the top %d km/h), rpm %d..%d, drift angle up to %d deg\n", maxGear, gearAtTop, topKmh,
           minRpm, maxRpm, maxAng);
    if (bad || maxGear < 3 || maxAng < 15 || maxRpm < 6000) { printf("FAIL: phone HUD gauges\n"); fails++; }
    game.toTitle();
  }

  // ---- 8c. duels (MECANICAS 6.2, Mp3b): tandem on the Orla and touge down
  // the Monte Kiri against rivals of three skills; two heats each, the roles
  // swap, a tie gives "MAIS UMA!"
  {
    printf("\nduels:\n");
    int wins[3] = {0, 0, 0}, runs[3] = {0, 0, 0}, bad = 0;
    float minBar = 100;
    for (int kind = DUEL_TANDEM; kind <= DUEL_PRESSURE; kind++)
      for (int lv = 0; lv < 3; lv++) {
        static const float SK[3] = {0.75f, 0.92f, 1.08f}, PC[3] = {0.74f, 0.86f, 0.97f};
        Game::Lineup L;
        L.n = 1;
        L.model[0] = (uint8_t)career::findModel("lince");
        car3d::paintOf(CAR_MODELS[L.model[0]], L.paint[0]);
        static const float PCP[3] = {0.60f, 0.70f, 0.82f};  // pressure: a road duel against the race AI
        L.pace[0] = kind == DUEL_PRESSURE ? PCP[lv] : PC[lv]; L.mistake[0] = 0.2f - lv * 0.07f; L.aggr[0] = 0.6f; L.skill[0] = SK[lv]; L.thr[0] = 0.86f + lv * 0.04f;
        game.toTitle();
        int dmode = 0;
        for (int m = 0; m < NUM_MODES; m++) if (MODES[m].duel == kind) dmode = m;
        game.setMode(dmode);
        game.setTrack(career::findTrack(kind == DUEL_TANDEM ? "orla" : kind == DUEL_PRESSURE ? "zigue" : "kiri"));
        game.setCar(L.model[0]);  // the same car on both sides
        game.setLineup(L);
        game.start();
        float ts = 0, proxMax = 0;
        int heatEv = 0;
        while (game.state() != ST_FINISH && ts < 900) {
          game.update(dt, game.demoInput());
          ts += dt;
          if (game.takeEvents() & (1u << EV_HEAT)) heatEv++;
          proxMax = std::max(proxMax, game.duelProx());
          if (kind == DUEL_PRESSURE && game.state() == ST_RACE) {
            float p0 = game.duelPress(0), p1 = game.duelPress(1);
            if (p0 < -0.01f || p0 > 100.01f || p1 < -0.01f || p1 > 100.01f) bad++;
            minBar = std::min(minBar, std::min(p0, p1));
          }
          if (heatEv == 1 && !getenv("DKNOSHOT") && game.state() == ST_COUNTDOWN && lv == 1) {
            char nm[40];
            snprintf(nm, sizeof nm, "16_%s_bateria", kind == DUEL_TANDEM ? "tandem" : kind == DUEL_PRESSURE ? "pressao" : "touge");
            dump(out, nm, net);
            heatEv++;
          }
        }
        float you, him;
        game.duelTotals(you, him);
        printf("  %-7s rival skill %.2f: %s in %.0fs, heats %d%s, total %.1f x %.1f",
               kind == DUEL_TANDEM ? "tandem" : kind == DUEL_PRESSURE ? "pressao" : "touge",
               SK[lv], game.duelWinner() == 1 ? "YOU WIN " : "HE WINS ", ts, game.duelHeatsDone(), game.duelOneMore() ? " (MAIS UMA)" : "",
               you, him);
        for (int h = 0; h < game.duelHeatsDone(); h++) {
          const DuelHeat& H = game.duelHeat(h);
          if (kind == DUEL_TANDEM) printf(" | %s %.0f-%.0f L%d A%d E%d P%d", H.youLead ? "lead" : "chase", H.you, H.him, H.line, H.ang, H.style, H.prox);
          else if (kind == DUEL_PRESSURE) printf(" | %s bars %.0f-%.0f%s", H.youLead ? "lead" : "chase", H.you, H.him, H.pass ? " out" : "");
          else printf(" | %s %+.1fs%s", H.youLead ? "lead" : "chase", H.you, H.pass ? " pass" : "");
          if (kind == DUEL_TANDEM && (H.you < 0 || H.you > 100 || H.him < 0 || H.him > 100)) bad++;
        }
        printf("\n");
        if (kind == DUEL_TANDEM) printf("         best proximity %.2f\n", proxMax);
        if (game.state() != ST_FINISH || game.duelHeatsDone() < 2 || !game.duelWinner()) bad++;
        runs[kind - 1]++;
        wins[kind - 1] += game.duelWinner() == 1;
      }
    printf("  you won %d/%d tandems, %d/%d touges and %d/%d pressure duels\n", wins[0], runs[0], wins[1], runs[1], wins[2], runs[2]);
    if (bad) { printf("FAIL: duels (%d problems)\n", bad); fails++; }
    for (int k = 0; k < 3; k++)
      if (wins[k] == 0 || wins[k] == runs[k]) { printf("FAIL: a duel kind is always won or always lost\n"); fails++; break; }
    if (minBar > 0.01f) { printf("FAIL: no pressure bar ever ran out\n"); fails++; }
    game.setDuel(DUEL_OFF);
    game.clearLineup();
    game.setCar(0);
    game.toTitle();
    game.setMode(0);
    game.setTrack(0);
  }

    // ---- Parte 14: the engine sound of the M5Stick speaker on a race: the
    // note follows the rpm, the gears go up, the tyres squeal only sideways,
    // the exhaust pops when the throttle is lifted at high rpm
    {
      int cm = 0;
      for (int m = 0; m < NUM_MODES; m++) if (MODES[m].race && !MODES[m].sprint && !MODES[m].traffic && !MODES[m].duel) { cm = m; break; }
      game.toTitle();
      game.setMode(cm);
      game.setTrack(0);
      game.setCar(0);
      game.setRivals(1, 3, 0);
      game.start();
      EngineSound es;
      es.reset();
      float ts = 0, minHz = 1e9f, maxHz = 0;
      double hzLo = 0, hzHi = 0, sqDrift = 0, sqGrip = 0;
      int nLo = 0, nHi = 0, nDrift = 0, nGrip = 0;
      while (game.state() != ST_FINISH && ts < 300) {
        game.update(dt, game.demoInput());
        ts += dt;
        game.takeEvents();
        if (game.state() != ST_RACE) continue;
        EngineIn ei;
        game.engineInput(ei);
        EngineOut eo = es.step(ei, dt);
        minHz = std::min(minHz, eo.engHz);
        maxHz = std::max(maxHz, eo.engHz);
        if (es.rpmSmooth() < 3000) { hzLo += eo.engHz; nLo++; }
        if (es.rpmSmooth() > 6000) { hzHi += eo.engHz; nHi++; }
        if (ei.drifting && ei.slipDeg > 20 && ei.speed > 60 && ei.onRoad) { sqDrift += eo.tyreVol; nDrift++; }
        if (!ei.drifting) { sqGrip += eo.tyreVol; nGrip++; }
      }
      hzLo /= std::max(1, nLo);
      hzHi /= std::max(1, nHi);
      sqDrift /= std::max(1, nDrift);
      sqGrip /= std::max(1, nGrip);
      printf("engine: note %.0f..%.0f Hz (%.0f under 3000 rpm, %.0f over 6000), %d gear changes, %d exhaust pops, "
             "tyres %.0f in a drift / %.0f gripping\n", minHz, maxHz, hzLo, hzHi, es.shifts, es.pops, sqDrift, sqGrip);
      if (!(hzHi > hzLo * 1.5) || minHz < 90 || maxHz > 700) { printf("FAIL: the engine note does not follow the rpm\n"); fails++; }
      if (es.shifts < 3 || es.pops < 2) { printf("FAIL: no gear changes or exhaust pops\n"); fails++; }
      if (sqDrift < 40 || sqGrip > 0) { printf("FAIL: the tyre squeal is not the drift's\n"); fails++; }
    }

    // ---- Parte 14 · G9: the animated HUD: a curtain wipes the scene changes,
    // the countdown punches in, the banked combo rises and the multiplier
    // punches when it goes up
    {
      game.toTitle();
      game.setMode(0);
      game.setTrack(0);
      game.setCar(0);
      game.setRivals(0, 3, 0);
      game.start();
      float w0 = game.wipe();
      int wipeOff = -1, pops = 0, punches = 0, shot = 0;
      bool popSeen = false, punchSeen = false;
      for (int f = 0; f < 120 * 90 && game.state() != ST_FINISH; f++) {
        game.update(dt, game.demoInput());
        game.takeEvents();
        if (wipeOff < 0 && game.wipe() <= 0) wipeOff = f;
        if (f == 6) dump(out, "g9_wipe", net);
        if (game.state() == ST_COUNTDOWN && f == 70 && !shot++) dump(out, "g9_countdown", net);
        bool p = game.comboPop() > 0.6f, q = game.punch() > 0;
        if (p && !popSeen) { pops++; if (pops == 2) dump(out, "g9_combo", net); }
        if (q && !punchSeen) { punches++; if (punches == 3) dump(out, "g9_punch", net); }
        popSeen = p;
        punchSeen = q;
      }
      printf("g9: wipe %.2f s at the start, gone after %d frames; %d combo pop-ups, %d multiplier punches\n", w0, wipeOff, pops, punches);
      if (w0 < 0.4f || wipeOff < 0 || wipeOff > 60) { printf("FAIL: no scene wipe\n"); fails++; }
      if (pops < 2 || punches < 3) { printf("FAIL: the combo pop-ups / multiplier punches do not show\n"); fails++; }
      game.toTitle();
      if (game.wipe() < 0.4f) { printf("FAIL: no wipe back to the title\n"); fails++; }
      game.setRivals(0, 3, 0);
    }

    // ---- Parte 14 · G11: the replay of the best drift from the TV cameras,
    // and the photo mode orbiting the car
    {
      game.toTitle();
      game.setMode(0);
      game.setTrack(0);
      game.setCar(0);
      game.setRivals(1, 3, 3);
      game.start();
      float ts = 0;
      while (game.state() != ST_FINISH && ts < 400) { game.update(dt, game.demoInput()); game.takeEvents(); ts += dt; }
      for (int i = 0; i < 120; i++) game.update(dt, Input());
      V2 before = game.player().pos;
      bool ok = game.replayStart();
      float secs = game.replaySeconds();
      int seen = 0, frames = 0, camSeen = 0, shots = 0;
      float moved = 0;
      V2 last = game.player().pos;
      for (int f = 0; f < 120 * 14; f++) {
        game.update(dt, Input());
        const Car& c = game.player();
        moved += sqrtf((c.pos.x - last.x) * (c.pos.x - last.x) + (c.pos.y - last.y) * (c.pos.y - last.y));
        last = c.pos;
        camSeen |= 1 << game.replayCam();
        // the car in the picture: in front of the camera, inside the frame
        float dx = c.pos.x - game.camOvX, dz = c.pos.y - game.camOvZ;
        float cy = cosf(game.camOvYaw), sy = sinf(game.camOvYaw);
        float zc = dx * cy + dz * sy, xc = -dx * sy + dz * cy;
        frames++;
        if (zc > 2 && fabsf(xc / zc) * 0.58f * game.camOvZoom < 0.5f) seen++;
        if (f % 120 == 60 && shots < 4 && (camSeen >> game.replayCam()) & 1) {
          static int shotCam = 0;
          if (!(shotCam & (1 << game.replayCam()))) {
            shotCam |= 1 << game.replayCam();
            char nm[24];
            snprintf(nm, sizeof(nm), "g11_replay_cam%d", game.replayCam());
            dump(out, nm, net);
            shots++;
          }
        }
      }
      // photo: frozen, the wheel orbits and the pedals zoom
      game.photo(true);
      V2 frozen = game.player().pos;
      float x0 = game.camOvX;
      Input orbit;
      orbit.steer = 1;
      for (int i = 0; i < 60; i++) game.update(dt, orbit);
      float x1 = game.camOvX;
      dump(out, "g11_photo", net);
      Input zoom;
      zoom.throttle = 1;
      for (int i = 0; i < 60; i++) game.update(dt, zoom);
      dump(out, "g11_photo_zoom", net);
      bool stay = game.player().pos.x == frozen.x && game.player().pos.y == frozen.y;
      game.photo(false);
      game.replayStop();
      bool back = game.player().pos.x == before.x && game.player().pos.y == before.y && !game.camOv;
      printf("g11: replay %s, %.1f s of the best drift, %d cuts (cameras %x), the car in the picture %d%% of %d frames, "
             "moved %.0f px; photo frozen %d, orbit %.0f px, back to the finish %d\n", ok ? "on" : "OFF", secs, game.replayCuts(),
             camSeen, frames ? seen * 100 / frames : 0, frames, moved, stay, fabsf(x1 - x0), back);
      if (!ok || secs < 4 || secs > 10.01f) { printf("FAIL: no replay of the best drift\n"); fails++; }
      if (game.replayCuts() < 4 || camSeen != 15) { printf("FAIL: the TV cameras do not cut\n"); fails++; }
      if (seen < frames * 85 / 100 || moved < 500) { printf("FAIL: the replay does not follow the car\n"); fails++; }
      if (!stay || fabsf(x1 - x0) < 5) { printf("FAIL: the photo mode does not orbit a frozen scene\n"); fails++; }
      if (!back) { printf("FAIL: the replay does not give the finish back\n"); fails++; }
      game.toTitle();
      game.setRivals(0, 3, 0);
    }
  }  // !DKCAREER
  // ---- 9. career (CARREIRA.md C1..C5): a new career with the Pardal R, the
  // Liga Novato, the battle against Duda, his Lince S, parts and the save
  {
    printf("\ncareer:\n");
    CareerSave cs;
    career::reset(cs);
    int pardal = career::findModel("pardal"), lince = career::findModel("lince");
    printf("  new: car %s ID %d (%s), %u credits, save %d bytes\n", CAR_MODELS[cs.car].name, career::carIndex(cs, cs.car),
           CLASS_NAMES[career::classOfIndex(career::carIndex(cs, cs.car))], cs.credits, (int)sizeof(CareerSave));
    if (cs.car != pardal || !career::valid(cs) || career::canChallenge(cs, 0)) { printf("FAIL: new career\n"); fails++; }
    // IDs and classes of the cars as they come
    for (int m = 1; m < NUM_CAR_MODELS; m++)
      if (career::classOfIndex(career::perfIndex(CAR_MODELS[m].spec)) != CAR_MODELS[m].spec.cls) {
        printf("FAIL: %s ID %d is not class %s\n", CAR_MODELS[m].id, career::perfIndex(CAR_MODELS[m].spec), CLASS_NAMES[CAR_MODELS[m].spec.cls]);
        fails++;
      }
    double simT = 0;  // minutes of racing
    int tries = 0;
    auto play = [&](void) {
      float ts = 0;
      if (game.state() != ST_COUNTDOWN) game.start();
      while (game.state() != ST_FINISH && ts < 400) { game.update(dt, game.demoInput()); ts += dt; game.takeEvents(); }
      simT += ts / 60.0;
      return game.state() == ST_FINISH;
    };
    // the league until Duda accepts (events in turn, repeating if needed);
    // a lost battle costs REP, so it is back to the league before a new try
    int evNo = 0;
    auto league = [&](int rv, int atLeast = 0) {
      for (int k = 0; k < 24 && (k < atLeast || !career::canChallenge(cs, rv)); k++) {
        int ev = RIVALS[rv].firstEvent + evNo++ % RIVALS[rv].nEvents;
        // the best car of the garage the event allows
        int use = -1;
        for (int m = 0; m < NUM_CAR_MODELS; m++)
          if (career::eventAllows(ev, cs, m) && (use < 0 || career::carIndex(cs, m) > career::carIndex(cs, use))) use = m;
        if (use < 0) continue;
        career::setupEvent(game, cs, ev, use);
        if (!play()) { printf("FAIL: career event %d not finished\n", ev); fails++; break; }
        career::Outcome o = career::finishEvent(game, cs, ev);
        printf("  %-30s %-8s place %d points %6u time %5.1f stars %d won %d -> +%u REP +%u cr (REP %u, %u cr)%s\n", CAREER_EVENTS[ev].name,
               CAR_MODELS[use].id, o.place, o.points, game.raceMs() / 1000.0, o.stars, o.won, o.rep, o.credits, cs.rep, cs.credits,
               o.newFeats ? " +FEITO" : "");
        if (getenv("DKFEAT")) {
          const Game::RunStats& q = game.runStats();
          printf("    run: bank %u zone %d trans %d clean %d prox %.1f judge %d clips %d drift %.0fm mult %.1f nitro %d press %.0f aWins %d\n",
                 q.bestBank, q.bestZone, q.maxTrans, q.cleanLaps, q.proxS, q.bestJudge, q.bestClipRun, q.bestDriftM, q.maxMult, q.nitroUses,
                 q.minPress, cs.aWins);
        }
        if (o.newFeats) for (int f = 0; f < FT_COUNT; f++) if (o.newFeats >> f & 1) printf("    feito: %s\n", FEAT_NAMES[f]);
        // spend: the cheapest part that fits
        for (int p = 0; p < 6; p++) if (career::buyPart(cs, use, p) == 0) printf("  bought %s %d -> %s ID %d\n", PART_NAMES[p], cs.parts[use][p], CAR_MODELS[use].id, career::carIndex(cs, use));
      }
    };
    league(0);
    if (!career::canChallenge(cs, 0)) { printf("FAIL: Duda never accepts (REP %u, wins %d)\n", cs.rep, career::leagueWins(cs, 0)); fails++; }
    // the battle (retry until won, at most 6 times)
    career::Battle bt;
    while (career::canChallenge(cs, 0) && tries < 6) {
      tries++;
      bt = career::Battle();
      bt.rival = 0;
      while (!bt.done) {
        career::setupRound(game, cs, bt, cs.car);
        game.start();
        if (game.botCount() != 1 || game.bot(0).model != lince) { printf("FAIL: Duda is not in his Lince S (%d bots, model %d)\n", game.botCount(), game.botCount() ? game.bot(0).model : -1); fails++; break; }
        if (!play()) { printf("FAIL: battle round not finished\n"); fails++; break; }
        career::finishRound(game, cs, bt);
        printf("  battle try %d round %d (%s): you %u him %u -> %s\n", tries, bt.round, RIVALS[0].round[bt.round - 1].fmt == CF_RACE ? "corrida" : "drift",
               bt.youVal[bt.round - 1], bt.himVal[bt.round - 1], bt.res[bt.round - 1] ? "voce" : "Duda");
      }
      if (fails || bt.won) break;
      league(0);
    }
    printf("  Duda beaten %d after %d tries, %.0f minutes of racing; garage has the Lince S %d\n", bt.won, tries, simT, career::owns(cs, lince));
    if (!bt.won || !career::owns(cs, lince) || career::current(cs) != 1) { printf("FAIL: Duda not beaten / car not won\n"); fails++; }
    if (simT < 10 || simT > 40) { printf("FAIL: %.0f min to beat Duda (aim 15-30)\n", simT); fails++; }
    // prize chip, the won car comes with his paint and parts
    career::takePrize(cs, 2);
    printf("  Lince S: ID %d, motor %d, paint %02x%02x%02x\n", career::carIndex(cs, lince), cs.parts[lince][0], cs.paint[lince].body[0],
           cs.paint[lince].body[1], cs.paint[lince].body[2]);
    if (cs.parts[lince][0] < 2 || memcmp(cs.paint[lince].body, RIVALS[0].body, 3) != 0) { printf("FAIL: the won car is not prepared\n"); fails++; }
    // switch off / on: the save as bytes
    uint8_t bytes[sizeof(CareerSave)];
    memcpy(bytes, &cs, sizeof cs);
    CareerSave back;
    career::reset(back);
    memcpy(&back, bytes, sizeof back);
    if (!career::valid(back) || memcmp(&back, &cs, sizeof cs) != 0) { printf("FAIL: career save does not reload\n"); fails++; }
    {  // a save of version 1 (Partes 10 and 11) still opens, with everything in it
      std::vector<uint8_t> v1(career::v1Size(), 0);
      v1[0] = 1;                       // version
      v1[1] = (uint8_t)lince;          // car
      v1[2] = 1;                       // beaten: Duda
      v1[4] = (uint8_t)((1 << pardal) | (1 << lince));  // owned (low byte)
      v1[5] = (uint8_t)(((1 << pardal) | (1 << lince)) >> 8);
      v1[10] = 0x05;                   // feats
      uint32_t rep1 = 4321, cr1 = 777, won1 = 0x9;
      memcpy(&v1[12], &rep1, 4);
      memcpy(&v1[16], &cr1, 4);
      memcpy(&v1[20], &won1, 4);
      v1[24 + 3] = 2;                  // stars of event 3
      CareerSave up;
      bool okUp = career::upgrade(v1.data(), (int)v1.size(), up);
      printf("  save v1 (%d bytes) -> v2 (%d bytes): %s, rep %u, credits %u, car %d, event 3 won %d stars %d\n", career::v1Size(),
             (int)sizeof(CareerSave), okUp ? "ok" : "REFUSED", up.rep, up.credits, up.car, (int)career::evWonAt(up, 3), up.evStars[3]);
      if (!okUp || up.rep != 4321 || up.credits != 777 || up.car != lince || !career::evWonAt(up, 3) || career::evWonAt(up, 1) ||
          up.evStars[3] != 2 || up.feats != 5 || up.beaten != 1 || !career::owns(up, lince)) {
        printf("FAIL: a version 1 save does not open\n");
        fails++;
      }
    }
    {  // M10 mastery: style points make the car's level go up, with its edges
      CareerSave mx;
      career::reset(mx);
      int lv2 = 0, ups = 0;
      for (int k = 0; k < 200 && career::masteryLevel(mx.xp[pardal]) < 5; k++)
        if ((lv2 = career::addXp(mx, pardal, 5000))) ups++;
      career::applyCar(game, mx, pardal);
      printf("  mastery: %d levels up to %d (XP %u), the game's level %d\n", ups, career::masteryLevel(mx.xp[pardal]), mx.xp[pardal], game.mastery());
      if (ups != 4 || game.mastery() != 5 || career::masteryLevel(0) != 1) { printf("FAIL: mastery\n"); fails++; }
      career::leave(game);
    }
    // drive the Lince S with its parts
    back.car = (uint8_t)lince;
    career::setupEvent(game, back, 0, lince);
    bool ok = play();
    printf("  driving the Lince S: %s, score %u, top spec power %.2f\n", ok ? "finished" : "NOT finished", game.score(), game.specOf(game.testCar()).power);
    if (!ok || game.testCar().model != lince || game.specOf(game.testCar()).power <= CAR_MODELS[lince].spec.power) { printf("FAIL: the Lince S does not drive with its parts\n"); fails++; }
    // class limit: a part that would go past the next class is refused
    CareerSave t2;
    career::reset(t2);
    t2.credits = 1000000;
    int refused = 0;
    int kit = career::findModel("kitsune");
    t2.owned |= 1u << kit;
    for (int p = 0; p < 6; p++) for (int k = 0; k < 3; k++) refused += career::buyPart(t2, kit, p) == 3;
    printf("  Kitsune G fully tuned: ID %d (%s), %d parts refused by the class limit\n", career::carIndex(t2, kit),
           CLASS_NAMES[career::classOfIndex(career::carIndex(t2, kit))], refused);
    if (career::carIndex(t2, kit) > 399 || refused == 0) { printf("FAIL: the class limit of the parts\n"); fails++; }
    // the challenge screen of the next rival (#9) and of Duda's car, now yours
    {
      game.toTitle();
      const RivalDef& r = RIVALS[0];
      CarPaint p = cs.paint[lince];
      game.showChallenge(lince, p, "#10 DA LISTA DOS REIS", r.name, "Lince S  classe D  Por do Sol", r.taunt);
      for (int i = 0; i < 120; i++) game.update(dt, Input());
      dump(out, "15_desafio_duda", net);
      DrawCost dc;
      dc.sample(net);
      printf("  challenge screen: draw x%.2f of Por do Sol\n", dc.ratio());
      if (dc.ratio() > 1.6) { printf("FAIL: the challenge screen is too heavy\n"); fails++; }
      game.hideChallenge();
    }
    // ---- C6/C7: rivals #9 to #1 (tandem, time attack, touge, pressure,
    // feats), each in his league and battle, with the best car of the garage,
    // up to O Rei: the whole career without a progression wall
    if (!fails) {
      cs.car = (uint8_t)lince;
      int from = 1;
      if (getenv("DKFROM")) {  // tuning: start at that rival with the ones before beaten, their cars at parts level 2
        from = atoi(getenv("DKFROM"));
        if (from >= NUM_RIVALS) for (int e = 0; e < NUM_CAREER_EVENTS; e++) cs.evStars[e] = 3;  // DKFROM=10: straight to the post game
        for (int q = 1; q < from; q++) {
          int m = career::findModel(RIVALS[q].car);
          cs.beaten |= 1u << q;
          cs.owned |= 1u << m;
          for (int pp = 0; pp < 6; pp++) cs.parts[m][pp] = 2;
          cs.xp[m] = 200;
        }
        cs.rep = RIVALS[from - 1].rep;
      }
      for (int rv = from; rv < NUM_RIVALS && !fails; rv++) {
        const RivalDef& R = RIVALS[rv];
        double t0 = simT;
        int tr = 0;
        bool won = false;
        while (!won && tr < 8) {
          league(rv, tr ? 2 : 0);  // after a defeat, two events of the league to earn parts
          if (!career::canChallenge(cs, rv)) {
            printf("FAIL: %s never accepts (REP %u/%u, wins %d/%d, feats %s, stars %d/%d)\n", R.name, cs.rep, R.rep, career::leagueWins(cs, rv),
                   R.needWins, career::featsDone(cs, rv) ? "ok" : "missing", career::totalStars(cs), R.needStars);
            for (int f = 0; f < FT_COUNT; f++)
              if ((R.needFeats >> f & 1) && !(cs.feats >> f & 1)) printf("    missing: %s\n", FEAT_NAMES[f]);
            fails++;
            break;
          }
          int use = cs.car;
          for (int m = 0; m < NUM_CAR_MODELS; m++)
            if (career::owns(cs, m) && career::carIndex(cs, m) > career::carIndex(cs, use)) use = m;
          tr++;
          career::Battle b;
          b.rival = (int8_t)rv;
          while (!b.done) {
            career::setupRound(game, cs, b, use);
            game.start();
            if (!play()) { printf("FAIL: %s round not finished\n", R.name); fails++; break; }
            career::finishRound(game, cs, b);
            static const char* FN[6] = {"corrida", "drift", "tandem", "touge", "contrarrelogio", "pressao"};
            printf("  %s try %d round %d (%s, %s): you %u him %u -> %s\n", R.name, tr, b.round, FN[R.round[b.round - 1].fmt],
                   CAR_MODELS[use].id, b.youVal[b.round - 1], b.himVal[b.round - 1], b.res[b.round - 1] ? "voce" : "rival");
          }
          if (fails) break;
          won = b.won;
        }
        int m = career::findModel(R.car);
        printf("  #%d %s beaten %d after %d tries, %.0f min (total %.0f); garage has the %s %d\n", R.no, R.name, won, tr, simT - t0, simT,
               CAR_MODELS[m].name, career::owns(cs, m));
        if (!won || !career::owns(cs, m) || career::current(cs) != rv + 1) { printf("FAIL: %s not beaten\n", R.name); fails++; }
        else if (simT - t0 > 45) { printf("FAIL: %.0f min to beat %s (aim 15-30)\n", simT - t0, R.name); fails++; }
        career::takePrize(cs, rv % 3);
        // drive the car just won when it is the best of the garage
        int best = cs.car;
        for (int q = 0; q < NUM_CAR_MODELS; q++)
          if (career::owns(cs, q) && career::carIndex(cs, q) > career::carIndex(cs, best)) best = q;
        cs.car = (uint8_t)best;
      }
      printf("  career: %d rivals beaten, feats %04x, %d stars, %.0f minutes of racing\n", career::current(cs), cs.feats,
             career::totalStars(cs), simT);
      if (career::current(cs) < NUM_RIVALS) { printf("FAIL: the career is not finished (%d rivals beaten)\n", career::current(cs)); fails++; }
      else printf("  O REI foi vencido: a coroa e sua (%d carros na garagem)\n", __builtin_popcount(cs.owned));
      // ---- Parte 15 · C8: the rematch with the rival at his best (the Lenda
      // car) and Nova Coroa+ (the list again, garage kept, stronger rivals)
      if (career::crowned(cs)) {
        int use = cs.car;
        for (int m = 0; m < NUM_CAR_MODELS; m++)
          if (career::owns(cs, m) && career::carIndex(cs, m) > career::carIndex(cs, use)) use = m;
        const int rv = 0;
        const RivalDef& R = RIVALS[rv];
        int m = career::findModel(R.car);
        bool won = false;
        int tr = 0;
        career::Battle b;
        while (!won && tr < 6 && !fails) {
          b = career::Battle();
          b.rival = rv;
          b.rematch = true;
          tr++;
          while (!b.done) {
            career::setupRound(game, cs, b, use);
            game.start();
            if (!play()) { printf("FAIL: rematch round not finished\n"); fails++; break; }
            career::finishRound(game, cs, b);
          }
          won = b.won;
        }
        bool maxed = true;
        for (int p = 0; p < 6; p++) maxed &= cs.parts[m][p] == career::MAX_PART;
        printf("  C8 rematch vs %s: won %d after %d tries, Lenda %d, %s parts maxed %d, gold %d,%d,%d, rematches won %d\n", R.name, won, tr,
               career::remWon(cs, rv), CAR_MODELS[m].name, maxed, cs.paint[m].body[0], cs.paint[m].body[1], cs.paint[m].body[2],
               career::remWins(cs));
        if (!won || !career::remWon(cs, rv) || !maxed || career::current(cs) != NUM_RIVALS) { printf("FAIL: the rematch gives no Lenda car\n"); fails++; }
        uint16_t owned = cs.owned;
        uint32_t cr = cs.credits;
        if (!career::newCrown(cs) || cs.plus != 1 || cs.beaten || career::current(cs) != 0 || cs.owned != owned || cs.credits != cr ||
            !career::remWon(cs, rv) || career::canRematch(cs, rv) || career::leagueWins(cs, 0)) {
          printf("FAIL: Nova Coroa+ does not start the list again with the garage kept\n");
          fails++;
        }
        CareerSave fresh;
        career::reset(fresh);
        if (career::newCrown(fresh) || sizeof(CareerSave) != sizeof(fresh)) { printf("FAIL: Nova Coroa+ without the crown\n"); fails++; }
        printf("  Nova Coroa+%d: %d rivals to beat again, %d cars kept, rewards x%.2f, save %d bytes\n", cs.plus, NUM_RIVALS,
               __builtin_popcount(cs.owned), career::plusScale(cs), (int)sizeof(CareerSave));
      }
    }
    career::leave(game);
    game.toTitle();
    game.setMode(0);
    game.setTrack(0);
    game.setCar(0);
  }

  printf(fails ? "\n%d FAILURES\n" : "\nALL OK\n", fails);
  return fails ? 1 : 0;
}
