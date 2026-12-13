#include <cstring>
// Host simulator: runs the game core headless, checks the track and the
// physics, and dumps frames (PPM + text calls JSON) for sim/render.py.
//   g++ -O2 -std=c++17 -DDK_HOST_SIM -I DriftKing sim/sim.cpp DriftKing/game.cpp DriftKing/game3d.cpp DriftKing/render3d.cpp -o sim/dksim
#include "game.h"
#include <cstdio>
#include <cmath>
#include <string>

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

  printf(fails ? "\n%d FAILURES\n" : "\nALL OK\n", fails);
  return fails ? 1 : 0;
}
