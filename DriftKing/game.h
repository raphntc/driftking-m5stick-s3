// DriftKing - 2D top-down drift game core (platform independent).
#pragma once
#include <stdint.h>
#include "gfx.h"
#include "render3d.h"
#include "content.h"

// ---------------------------------------------------------------- input
struct Input {
  float steer = 0;      // -1 (left) .. +1 (right)
  float throttle = 0;   // 0..1
  float brake = 0;      // 0..1 (also reverse when stopped)
  bool handbrake = false;
};

// ---------------------------------------------------------------- vec
struct V2 {
  float x = 0, y = 0;
  V2() {}
  V2(float x_, float y_) : x(x_), y(y_) {}
  V2 operator+(const V2& o) const { return {x + o.x, y + o.y}; }
  V2 operator-(const V2& o) const { return {x - o.x, y - o.y}; }
  V2 operator*(float s) const { return {x * s, y * s}; }
  V2& operator+=(const V2& o) { x += o.x; y += o.y; return *this; }
  V2& operator-=(const V2& o) { x -= o.x; y -= o.y; return *this; }
};

// ---------------------------------------------------------------- track
struct Track {
  static const int MAXP = 420;
  int n = 0;                  // number of centerline points (closed loop)
  V2 c[MAXP];                 // centerline
  V2 nrm[MAXP];               // left normal at each point
  float len = 0;              // total length (px)
  float halfW = 30;           // half asphalt width
  float curbW = 5;            // curb width
  float wallOff = 58;         // barrier distance from center
  float minX, minY, maxX, maxY;
  void build(const TrackDef& def);
  // nearest point search near hint index. Returns index of segment start,
  // signed lateral offset (+ = left) and t along segment.
  int nearest(const V2& p, int hint, float& lat, float& t, int window = 14) const;
};

// ---------------------------------------------------------------- car
struct Car {
  V2 pos, vel;
  float heading = 0;     // radians, 0 = +x
  float steerVis = 0;    // smoothed steering for front wheel drawing
  bool drifting = false;
  bool onGrass = false;
  float slip = 0;        // slip angle (rad, abs)
  float speed = 0;       // |vel|
  int seg = 0;           // track segment hint
  float lat = 0;         // lateral offset to centerline
  uint16_t color;
  // previous rear-wheel positions for skid marks
  V2 lastRL, lastRR;
  bool skidActive = false;
};

// ---------------------------------------------------------------- fx
struct Skid { int16_t x1, y1, x2, y2; uint8_t grass; };
struct Smoke { float x, y, vx, vy, life, r; };

enum GameState : uint8_t { ST_TITLE = 0, ST_COUNTDOWN, ST_RACE, ST_PAUSED, ST_FINISH };

// Events reported to the network layer (phone haptics / sounds).
enum GameEvent : uint8_t {
  EV_NONE = 0, EV_BANK, EV_WIPE, EV_CRASH, EV_LAP, EV_FINISH, EV_COUNT, EV_GO, EV_MULT
};

struct NetStatus {            // filled by the main sketch, shown on screen
  const char* ssid = "";
  const char* pass = "";
  const char* ip = "192.168.4.1";
  int stations = 0;           // phones connected to the AP
  bool controller = false;    // websocket controller connected
};

class Game {
 public:
  void begin(uint32_t highScore);
  bool setTrack(int idx);     // index into TRACKS (only on the title screen)
  bool setMode(int idx);      // index into MODES
  int trackIndex() const { return trackIdx; }
  int modeIndex() const { return modeIdx; }
  const TrackDef& trackInfo() const { return *trackDef; }
  const ModeDef& modeInfo() const { return *modeDef; }
  int laps() const { return modeDef->laps; }
  void setHighScore(uint32_t h) { hiScore = h; }
  void update(float dt, const Input& in);
  void render(Canvas& g, const NetStatus& net);

  void start();               // title/finish -> countdown
  void pause(bool p);
  void toTitle();             // back to the attract mode

  // read-only state for the HUD / network
  GameState state() const { return st; }
  uint32_t score() const { return totalScore; }
  uint32_t pending() const { return (uint32_t)pendingScore; }
  int mult() const { return multiplier; }
  int speedKmh() const;
  int lap() const { return lapNo; }
  uint32_t raceMs() const { return (uint32_t)(raceTime * 1000); }
  uint32_t bestLapMs() const { return (uint32_t)(bestLap * 1000); }
  uint32_t highScore() const { return hiScore; }
  bool newHigh() const { return gotNewHigh; }
  bool drifting() const { return car.drifting; }
  float countdown() const { return cdTime; }

  // events since last call (bitmask of 1<<GameEvent) plus last banked value
  uint16_t takeEvents() { uint16_t e = events; events = 0; return e; }
  uint32_t lastBank() const { return lastBanked; }
  // autopilot input for the current car (attract mode / tests)
  Input demoInput() { Input i; autopilot(car, i); return i; }
  float carSlip() const { return car.slip; }
  bool carOnGrass() const { return car.onGrass; }

  Track track;

 private:
  void resetCar();
  void physics(Car& c, const Input& in, float dt, bool player);
  void scoring(float dt);
  void autopilot(const Car& c, Input& out);
  void addSkid(Car& c);
  void spawnSmoke(const V2& p, const V2& v);
  void emit(GameEvent e) { events |= (1u << e); }
  void banner(const char* txt, uint16_t col, float t);

  void drawWorld3D(Canvas& g);       // game3d.cpp
  void drawSky(Canvas& g, const Cam3D& c, int horizon);
  void renderOverlay(Canvas& g, const NetStatus& net);
  void drawHud(Canvas& g);
  void drawMinimap(Canvas& g, int x, int y, int w, int h);
  void drawTitle(Canvas& g, const NetStatus& net);
  void drawFinish(Canvas& g);

  GameState st = ST_TITLE;
  const TrackDef* trackDef = nullptr;
  const ModeDef* modeDef = nullptr;
  int trackIdx = 0, modeIdx = 0;
  Car car;
  V2 cam;                // (unused by 3D view, kept for look-ahead smoothing)
  float camYaw = 0;      // chase camera yaw (follows the direction of travel)
  CarPaint paint;
  int scrW = 240, scrH = 135;

  // scoring
  float pendingScore = 0;
  uint32_t totalScore = 0, hiScore = 0, lastBanked = 0;
  bool gotNewHigh = false;
  int multiplier = 1;
  float chainTime = 0;      // time spent drifting in current chain
  float calmTime = 0;       // time since drift ended
  float driftTime = 0;

  // race
  int lapNo = 1;
  float raceTime = 0, lapStart = 0, bestLap = 0, lastLap = 0;
  float cdTime = 0;
  int lastCdShown = 0;
  bool halfway = false;
  float finishTimer = 0;
  float crashCooldown = 0;

  // fx
  static const int MAX_SKID = 700;
  Skid skids[MAX_SKID];
  int skidHead = 0, skidCount = 0;
  static const int MAX_SMOKE = 40;
  Smoke smoke[MAX_SMOKE];
  int smokeHead = 0;
  float smokeAcc = 0;

  char bannerTxt[24] = {0};
  uint16_t bannerCol = 0xFFFF;
  float bannerT = 0;
  float time = 0;

  uint16_t events = 0;
};
