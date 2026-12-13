#include <cstring>
// Host simulator: runs the game core headless, checks the track and the
// physics, and dumps frames (PPM + text calls JSON) for sim/render.py.
//   g++ -O2 -std=c++17 -DDK_HOST_SIM -I DriftKing sim/sim.cpp DriftKing/game.cpp DriftKing/game3d.cpp DriftKing/render3d.cpp -o sim/dksim
#include "game.h"
#include <cstdio>
#include <cmath>
#include <string>
#include <chrono>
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

int main(int argc, char** argv) {
  const char* out = argc > 1 ? argv[1] : "sim/out";
  int fails = 0;
  game.begin(12345);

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

  // ---- 6. every map: overlap check, bot race, captures and drawing cost
  {
    printf("\nmaps:\n");
    double baseMs = 0;
    int allClips = 0, starZones = 0;
    for (int k = 0; k < NUM_TRACKS; k++) {
      game.toTitle();
      game.setTrack(k);
      game.setMode(0);
      const Track& tk = game.track;
      float md = 1e9f;
      for (int i = 0; i < tk.n; i++)
        for (int j = i + 1; j < tk.n; j++) {
          int d = std::min(j - i, tk.n - (j - i));
          if (d * 12 < 260) continue;
          float dx = tk.c[i].x - tk.c[j].x, dy = tk.c[i].y - tk.c[j].y;
          md = std::min(md, std::sqrt(dx * dx + dy * dy));
        }
      if (md < 2 * tk.wallOff + 8) { printf("FAIL: %s overlaps itself (%.0f)\n", TRACKS[k].id, md); fails++; }
      game.start();
      float ts = 0;
      int bk = 0, wp = 0, cr = 0, frames = 0, zonesDone = 0, clipsHit = 0;
      double ms = 0, worst = 0;
      bool shotA = false, shotB = false;
      std::string zs;  // zone results: 0 failed, 1..4 = 0..3 stars
      float clipMin[8];
      for (float& v : clipMin) v = 1e9f;
      while (game.state() != ST_FINISH && ts < 400) {
        Input in = game.demoInput();
        game.update(dt, in);
        ts += dt;
        uint16_t ev = game.takeEvents();
        if (ev & (1 << EV_BANK)) bk++;
        if (ev & (1 << EV_WIPE)) wp++;
        if (ev & (1 << EV_CRASH)) cr++;
        if (ev & (1 << EV_ZONE)) { zonesDone++; zs += (char)('0' + game.lastZoneStars() + 1); }
        for (int q = 0; q < tk.nclips; q++) {
          const Car& cc = game.testCar();
          float fx = cc.pos.x + cosf(cc.heading) * 9 - tk.clips[q].x, fz = cc.pos.y + sinf(cc.heading) * 9 - tk.clips[q].z;
          clipMin[q] = std::min(clipMin[q], std::sqrt(fx * fx + fz * fz));
        }
        if (ev & (1 << EV_CLIP)) clipsHit++;
        if (game.state() == ST_RACE && ((int)(ts * 120) % 24) == 0) {  // time 5 renders per second
          auto t0 = std::chrono::high_resolution_clock::now();
          canvas.clearCalls();
          game.render(canvas, net);
          double e = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now() - t0).count();
          ms += e; worst = std::max(worst, e); frames++;
        }
        char nm[48];
        if (!shotA && ts > 22) { snprintf(nm, sizeof nm, "09_map_%s_a", TRACKS[k].id); dump(out, nm, net); shotA = true; }
        if (!shotB && ts > 58) { snprintf(nm, sizeof nm, "09_map_%s_b", TRACKS[k].id); dump(out, nm, net); shotB = true; }
      }
      double avg = frames ? ms / frames : 0;
      if (k == 0) baseMs = avg;
      printf("  %-6s %3d pts %4.0f px, %3d objects | race %.1fs score %u banks %d wipes %d crashes %d zones %d clips %d | "
             "draw %.2f ms (x%.2f of Por do Sol), worst %.2f\n",
             TRACKS[k].id, tk.n, tk.len, tk.nprops, ts, game.score(), bk, wp, cr, zonesDone, clipsHit, avg,
             baseMs > 0 ? avg / baseMs : 1.0, worst);
      printf("         zone results %s, closest pass to each clip:", zs.c_str());
      for (int q = 0; q < tk.nclips; q++) printf(" %.0f", clipMin[q]);
      printf("\n");
      if (game.state() != ST_FINISH) { printf("FAIL: bot did not finish %s\n", TRACKS[k].id); fails++; }
      allClips += clipsHit;
      if (zs.find_first_of("234") != std::string::npos) starZones++;
      if (bk == 0) { printf("FAIL: no drift banked on %s\n", TRACKS[k].id); fails++; }
      if (baseMs > 0 && avg > baseMs * 1.6) { printf("FAIL: %s is too heavy to draw\n", TRACKS[k].id); fails++; }
    }
    if (allClips == 0) { printf("FAIL: the bot never hit a clipping point\n"); fails++; }
    if (starZones < NUM_TRACKS / 2) { printf("FAIL: drift zones give no stars on most maps\n"); fails++; }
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

  printf(fails ? "\n%d FAILURES\n" : "\nALL OK\n", fails);
  return fails ? 1 : 0;
}
