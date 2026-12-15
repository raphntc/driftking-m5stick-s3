// Parte 16 · the showcase: films the real game core (the same code that runs
// on the M5StickS3) into frames for the README: a banner per map, the hero
// banner, short GIFs of the mechanics and the trailer. Frames are PPM + a
// JSON of the text calls; tools/showcase/make_all.py turns them into PNG,
// GIF and MP4.
//   ./showcase <outdir> <job>      job: maps | hero | clips | trailer
// A tool, not the game: it opens Game's private members to move the camera
// (the replay's TV cameras use the same override) and to skip the HUD.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <string>
#include <vector>
#include <sys/stat.h>
#define private public
#include "game.h"
#undef private
#include "content.h"
#include "cars.h"

static Game game;
static Canvas canvas(240, 135);
static NetStatus net;
static const float DT = 1 / 120.0f;

struct Frame { std::vector<uint16_t> fb; std::string json; };

static Frame grab(bool hud) {
  canvas.clearCalls();
  if (hud) game.render(canvas, net);
  else {
    game.scrW = canvas.width();
    game.scrH = canvas.height();
    game.drawWorld3D(canvas);
  }
  Frame f;
  f.fb = canvas.fb;
  std::string s = "{\"texts\":[";
  for (size_t i = 0; i < canvas.texts.size(); i++) {
    auto& t = canvas.texts[i];
    std::string e;
    for (char ch : t.s) { if (ch == '"' || ch == '\\') e += '\\'; e += ch; }
    char b[160];
    snprintf(b, sizeof b, "%s{\"x\":%d,\"y\":%d,\"d\":%d,\"f\":%d,\"c\":%u,\"s\":\"", i ? "," : "", t.x, t.y, t.datum, t.font, t.color);
    s += b + e + "\"}";
  }
  s += "],\"qrs\":[]}\n";
  f.json = s;
  return f;
}

static void save(const std::string& dir, const std::string& name, const Frame& f) {
  mkdir(dir.c_str(), 0755);
  std::string base = dir + "/" + name;
  FILE* o = fopen((base + ".ppm").c_str(), "wb");
  fprintf(o, "P6 %d %d 255\n", canvas.w, canvas.h);
  for (uint16_t c : f.fb) {
    uint8_t rgb[3] = {(uint8_t)((c >> 11) << 3), (uint8_t)(((c >> 5) & 63) << 2), (uint8_t)((c & 31) << 3)};
    fwrite(rgb, 1, 3, o);
  }
  fclose(o);
  o = fopen((base + ".json").c_str(), "w");
  fputs(f.json.c_str(), o);
  fclose(o);
}

static int modeFor(int track) {
  // the map's own kind of race: drift where it is listed, else the first mode that has it
  (void)track;
  return 0;
}

static void race(int track, int car, int tod, int wx, int rivals) {
  game.toTitle();
  game.setMode(modeFor(track));
  game.setTrack(track);
  game.setCar(car);
  game.setAmbient(tod, wx);
  game.setRivals(1, rivals, rivals);
  game.setCamera(0);
  game.start();
}

static uint32_t step(int ticks = 1) {
  uint32_t ev = 0;
  for (int i = 0; i < ticks; i++) {
    game.update(DT, game.demoInput());
    ev |= game.takeEvents();
  }
  return ev;
}

// a TV camera on the side of the road, ahead of the car, that follows it
struct TvCam { float x = 0, z = 0, h = 0; bool on = false; };
static void tvPlace(TvCam& tv, int ahead, float side) {
  const Track& t = game.track;
  int s = (game.car.seg + ahead) % t.n;
  V2 a = t.c[s], b = t.c[(s + 1) % t.n];
  V2 d = b - a;
  float l = sqrtf(d.x * d.x + d.y * d.y);
  if (l < 1e-3f) l = 1;
  tv.x = a.x - d.y / l * side;
  tv.z = a.y + d.x / l * side;
  tv.h = game.groundAt(game.car.pos, game.car.seg) + 7;
  tv.on = true;
}
static void tvAim(const TvCam& tv, float zoom) {
  float carH = game.groundAt(game.car.pos, game.car.seg);
  float dx = game.car.pos.x - tv.x, dz = game.car.pos.y - tv.z, d = sqrtf(dx * dx + dz * dz);
  game.camOv = true;
  game.camOvX = tv.x;
  game.camOvY = tv.h;
  game.camOvZ = tv.z;
  game.camOvYaw = atan2f(dz, dx);
  game.camOvPitch = atan2f(tv.h - (carH + 2.5f), d > 1 ? d : 1);
  game.camOvZoom = zoom > 0 ? zoom : std::min(3.0f, std::max(1.0f, d / 50.0f));
}
// orbit around the car (a turntable)
static void orbit(float yaw, float dist, float lift) {
  float carH = game.groundAt(game.car.pos, game.car.seg);
  float x = game.car.pos.x + cosf(yaw) * dist, z = game.car.pos.y + sinf(yaw) * dist, h = carH + lift;
  float dx = game.car.pos.x - x, dz = game.car.pos.y - z, d = sqrtf(dx * dx + dz * dz);
  game.camOv = true;
  game.camOvX = x;
  game.camOvY = h;
  game.camOvZ = z;
  game.camOvYaw = atan2f(dz, dx);
  game.camOvPitch = atan2f(h - (carH + 2.0f), d);
  game.camOvZoom = 1;
}

// ---- a banner per map: the car sliding through a corner, no HUD
static void jobMaps(const std::string& out) {
  FILE* idx = fopen((out + "/maps.txt").c_str(), "w");
  for (int t = 0; t < NUM_TRACKS; t++) {
    race(t, t % 4 == 0 ? 8 : t % 4 == 1 ? 5 : t % 4 == 2 ? 10 : 6, 0, 0, 0);
    float best = 0;
    Frame keep;
    bool have = false;
    for (int f = 0; f < 120 * 22 && game.state() != ST_FINISH; f++) {
      step();
      if (f > 120 * 5 && f % 12 == 0 && game.car.drifting && game.car.slip > best) {
        best = game.car.slip;
        keep = grab(false);
        have = true;
        if (best > 0.55f && f > 120 * 8) break;
      }
    }
    if (!have) keep = grab(false);
    save(out + "/maps", TRACKS[t].id, keep);
    fprintf(idx, "%s|%s|%s\n", TRACKS[t].id, TRACKS[t].name, TRACKS[t].theme->name);
    printf("map %-10s slip %.2f\n", TRACKS[t].id, best);
  }
  fclose(idx);
}

// a low camera on the flank, on the side the car slides out (the replay's CAM 4)
static void flank(float side, float dist, float lift) {
  float carH = game.groundAt(game.car.pos, game.car.seg);
  float yw = game.car.heading + 2.5f * side;
  float x = game.car.pos.x + cosf(yw) * dist, z = game.car.pos.y + sinf(yw) * dist, h = carH + lift;
  float dx = game.car.pos.x - x, dz = game.car.pos.y - z, d = sqrtf(dx * dx + dz * dz);
  game.camOv = true;
  game.camOvX = x;
  game.camOvY = h;
  game.camOvZ = z;
  game.camOvYaw = atan2f(dz, dx);
  game.camOvPitch = atan2f(h - (carH + 2.5f), d > 1 ? d : 1);
  game.camOvZoom = 1;
}

// ---- the hero banner: a long drift at dusk, a low camera on its flank
static void jobHero(const std::string& out) {
  race(1, 8, 2, 0, 0);  // Orla at dusk, Raijin 7
  step(120 * 9);
  // wait for a drift with angle, then film 3 s at 20 fps from the chase cam
  int guard = 0;
  while (!(game.car.drifting && game.car.slip > 0.4f) && guard++ < 120 * 20) step();
  float side = 0;
  for (int k = 0; k < 60; k++) {
    float want = sinf(atan2f(game.car.vel.y, game.car.vel.x) - game.car.heading) >= 0 ? 1.0f : -1.0f;
    side += (want - side) * (k ? 0.08f : 1.0f);
    flank(side, 19, 3.6f);
    char n[16];
    snprintf(n, sizeof n, "%04d", k);
    save(out + "/hero", n, grab(false));
    game.camOv = false;
    step(6);
  }
}

// ---- the mechanics, 4 to 5 s each at 20 fps with the HUD: a ring of the
// last frames is kept and written when the event happens
struct Clip { const char* name; int track, car, tod, wx, rivals; uint32_t evMask; float after, before; float minT; int force5; };
static void film(const std::string& out, const Clip& c) {
  race(c.track, c.car, c.tod, c.wx, c.rivals);
  std::deque<Frame> ring;
  const int keepN = (int)(c.before * 20);
  int left = -1, f = 0;
  for (; f < 120 * 120 && game.state() != ST_FINISH; f++) {
    if (c.force5 && game.raceTime > 3 && game.multiplier < 5) game.multiplier = 5;
    uint32_t ev = step();
    if (f % 6 == 0) {
      ring.push_back(grab(true));
      if ((int)ring.size() > keepN + (int)(c.after * 20) + 2) ring.pop_front();
    }
    if (left < 0 && f > c.minT * 120 && (c.evMask == 0 || (ev & c.evMask))) left = (int)(c.after * 120);
    if (left >= 0 && --left <= 0) break;
  }
  int k = 0;
  for (auto& fr : ring) {
    char n[16];
    snprintf(n, sizeof n, "%04d", k++);
    save(out + "/clip_" + c.name, n, fr);
  }
  printf("clip %-8s %d frames, at %.1f s%s\n", c.name, k, f / 120.0f, left < 0 ? " (no event)" : "");
}

static void jobFarois(const std::string& out) {
  // pop-up headlights: the Pardal R parked at dusk, the camera turns around it,
  // the night falls and the lights come up
  race(0, 1, 1, 0, 0);
  step(120 * 4);
  float yaw = game.car.heading + 1.3f;  // from the side round to the front 3/4
  for (int k = 0; k < 70; k++) {
    if (k == 24) game.setAmbient(3, 0);
    // the car stays parked: the camera turns, the night falls
    game.camOv = false;
    orbit(yaw - k * 0.02f, 15, 3.5f);
    char n[16];
    snprintf(n, sizeof n, "%04d", k);
    save(out + "/clip_farois", n, grab(false));
  }
  printf("clip farois 70 frames\n");
}

static void jobClips(const std::string& out) {
  const Clip CL[] = {
      {"combo", 1, 5, 0, 0, 0, 1u << EV_MULT, 1.2f, 3.5f, 14, 0},
      {"zona", 0, 8, 0, 0, 0, 1u << EV_ZONE, 1.6f, 3.4f, 6, 0},
      {"kiri", 5, 8, 0, 0, 0, 1u << EV_MEDAL, 1.6f, 3.4f, 6, 0},
      {"chuva", 8, 6, 3, 1, 3, 0, 0.1f, 4.5f, 12, 0},
      {"trem", 12, 9, 0, 0, 0, 1u << EV_LIVE, 3.6f, 1.4f, 4, 0},  // the train crossing (the live event of the Patio)
      {"fumaca", 0, 10, 2, 0, 0, 0, 0.1f, 4.5f, 16, 1},
      {"corrida", 0, 9, 0, 0, 5, 0, 0.1f, 4.5f, 9, 0},
  };
  for (const Clip& c : CL) film(out, c);
  jobFarois(out);
}

// ---- the trailer: 16 shots of 1.875 s (4 beats at 128 BPM), 25 fps, with
// the chase, bumper, top and TV cameras; the titles go on in Python
struct Shot { int track, car, tod, wx, rivals; int cam; float warm; const char* tag; };
static void jobTrailer(const std::string& out) {
  const Shot SH[] = {
      {1, 8, 2, 0, 0, 0, 10, "chase"},  {1, 8, 2, 0, 0, 4, 12, "tv"},     {3, 5, 0, 0, 0, 0, 9, "chase"},
      {5, 8, 3, 0, 0, 0, 12, "chase"},  {5, 8, 3, 0, 0, 4, 16, "tv"},     {10, 6, 3, 1, 0, 0, 8, "chase"},
      {0, 9, 0, 0, 5, 0, 8, "race"},    {0, 9, 0, 0, 5, 2, 12, "top"},    {12, 9, 0, 0, 0, 4, 10, "tv"},
      {14, 10, 0, 0, 0, 0, 9, "chase"}, {15, 11, 0, 0, 0, 4, 11, "tv"},  {7, 8, 0, 0, 0, 0, 10, "chase"},
      {8, 6, 3, 0, 3, 0, 10, "chase"},  {20, 2, 0, 0, 0, 0, 8, "chase"}, {16, 8, 0, 0, 0, 4, 12, "tv"},
      {18, 11, 3, 0, 0, 0, 10, "chase"},
  };
  FILE* idx = fopen((out + "/trailer.txt").c_str(), "w");
  int fno = 0;
  for (const Shot& s : SH) {
    race(s.track, s.car, s.tod, s.wx, s.rivals);
    step((int)(s.warm * 120));
    // start the shot in a slide when one comes within 4 s
    for (int g = 0; g < 120 * 4 && !(game.car.drifting && game.car.slip > 0.3f); g++) step();
    TvCam tv;
    if (s.cam == 4) tvPlace(tv, 9, game.track.halfW + 14);
    game.setCamera(s.cam < 3 ? s.cam : 0);
    fprintf(idx, "%d|%s|%s\n", fno, TRACKS[s.track].name, s.tag);
    for (int k = 0; k < 47; k++) {  // 1.875 s at 25 fps (~47 frames)
      if (s.cam == 4) tvAim(tv, 0);
      char n[16];
      snprintf(n, sizeof n, "%04d", fno++);
      save(out + "/trailer", n, grab(false));
      game.camOv = false;
      step(k % 5 == 4 ? 4 : 5);  // 4.8 ticks per frame
    }
  }
  fclose(idx);
  printf("trailer %d frames\n", fno);
}

int main(int argc, char** argv) {
  std::string out = argc > 1 ? argv[1] : "showcase_out", job = argc > 2 ? argv[2] : "maps";
  mkdir(out.c_str(), 0755);
  net.controller = true;
  game.begin(12345);
  if (job == "maps") jobMaps(out);
  else if (job == "hero") jobHero(out);
  else if (job == "clips") jobClips(out);
  else if (job == "trailer") jobTrailer(out);
  else { fprintf(stderr, "job?\n"); return 1; }
  return 0;
}
