// DriftKing - 2D top-down drift game core (platform independent).
#pragma once
#include <stdint.h>
#include "gfx.h"
#include "render3d.h"
#include "content.h"
#include "engine.h"

// ---------------------------------------------------------------- input
struct Input {
  float steer = 0;      // -1 (left) .. +1 (right)
  float throttle = 0;   // 0..1
  float brake = 0;      // 0..1 (also reverse when stopped)
  bool handbrake = false;
  bool nitro = false;   // NITRO button (race modes)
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
// scenery object placed from the track's PropRules
struct PropInst {
  float x, z;        // world position
  float tx, tz;      // track direction there (objects line up with the road)
  uint8_t kind, var; // PropKind, variation (colour, height...)
  int16_t seg;
};
// a clipping point: on the inside of a curve
struct ClipInst { int16_t seg; int8_t side; float x, z; };
struct ZoneInst { int16_t from, to; const ZoneDef* def; };
struct HairpinInst { int16_t seg; const HairpinDef* def; };

struct Track {
  static const int MAXP = 560;
  static const int MAXPROPS = 300;
  PropInst props[MAXPROPS];
  int nprops = 0;
  ClipInst clips[8];
  int nclips = 0;
  ZoneInst zones[4];
  int nzones = 0;
  int n = 0;                  // number of centerline points (closed loop)
  V2 c[MAXP];                 // centerline
  V2 nrm[MAXP];               // left normal at each point
  float h[MAXP];              // road height (Mp3), 0 on flat maps
  float ws[MAXP];             // width scale (1 = the base widths)
  int8_t bend[MAXP];          // side the road turns to: +1 left, -1 right, 0 straight
  uint8_t surf[MAXP];         // F7: 0 asphalt, 1 dirt
  // racing line (M8 layer 1): lateral offset from the centre (+ = left, px)
  // and target speed (px/s / 2) at each point, computed when the track is built
  int8_t lineOff[MAXP];
  uint8_t lineV[MAXP];
  float lineSpeed(int i) const { return lineV[i] * 2.0f; }
  void buildLine();
  bool hilly = false, gutter = false;
  HairpinInst hairpins[12];
  int nhair = 0;
  float halfWAt(int i) const { return halfW * ws[i]; }
  float wallAt(int i) const { return wallOff * ws[i]; }
  // height under a point of segment i at fraction t
  float heightAt(int i, float t) const { return h[i] + (h[(i + 1) % n] - h[i]) * t; }
  float len = 0;              // total length (px)
  float sd[MAXP];             // distance along the lap at each point (px)
  float halfW = 30;           // half asphalt width
  float curbW = 5;            // curb width
  float wallOff = 58;         // barrier distance from center
  float minX, minY, maxX, maxY;
  void build(const TrackDef& def);
  // nearest point search near hint index. Returns index of segment start,
  // signed lateral offset (+ = left) and t along segment.
  int nearest(const V2& p, int hint, float& lat, float& t, int window = 14) const;
  // Mp6: the shortcut, an open line from point bFrom to point bTo of the lap
  static const int MAXB = 72;
  V2 bc[MAXB], bnrm[MAXB];
  int bn = 0, bFrom = 0, bTo = 0;
  float bHalf = 0, bWall = 0;
  uint8_t gap[MAXP];          // main barrier open where the shortcut leaves: bit0 left, bit1 right
  uint8_t bgap[MAXB];         // shortcut barrier open (inside the main road)
  void buildBranch(const TrackDef& def);
  // nearest shortcut segment: signed lateral offset, t along it; inside =
  // between its ends (not past them)
  int brNearest(const V2& p, float& lat, float& t, bool& inside) const;
  // Mp6: traffic lights (point of the stop line) and the sprint finish point
  int nlights = 0;
  int16_t lightSeg[4];
  int sprintEnd = 0;
  bool deck = false;          // G10: passes over itself
  int16_t crossSeg[24];       // G10: points of the lap over / under another part of it
  int ncross = 0;
  struct LiveInst { uint8_t kind, period, start; int16_t seg; };
  LiveInst live[4];           // Mp7
  int nlive = 0;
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
  float yawRate = 0;     // rad/s (physics 2.0)
  float ax = 0;          // smoothed longitudinal acceleration (weight transfer)
  bool inGutter = false; // inside wheels in the touge gutter (Mp3b)
  bool onBr = false;     // Mp6: on the shortcut, off the main road
  int bseg = 0;          // Mp6: shortcut segment and lateral offset
  float blat = 0;
  float rearSlip = 0;    // rear axle slip angle (rad, abs)
  uint16_t color;
  uint8_t model = 0;     // index into CAR_MODELS (its CarSpec drives the physics)
  bool braking = false;  // brake lights
  float spinF = 0, spinR = 0;  // wheel rotation (drawing)
  float pitch = 0;       // body dive / squat (drawing)
  bool boost = false;    // nitro burning: more power (6.1)
  // M6: how the drift started (F4) and the clutch kick (F3)
  float riseAgo = 9, kickT = 0, hbAgo = 9, flickAgo = 9, brakeAgo = 9, lastThr = 0;
  int8_t steerSign = 0;
  uint8_t initKind = 0;  // 0 plain, 1 handbrake, 2 clutch kick, 3 feint, 4 brake, 5 power over
  bool initNew = false;  // a drift just started (the scoring reads it)
  bool onDirt = false;   // F7: dirt under the car
  // previous rear-wheel positions for skid marks
  V2 lastRL, lastRR;
  bool skidActive = false;
};

// ---------------------------------------------------------------- fx
struct Skid { int16_t x1, y1, x2, y2; int16_t h; uint8_t grass; };
struct Smoke { float x, y, vx, vy, life, r, g, fade; uint8_t dirt, ph; };  // dirt: 0 smoke, 1 dust, 2 rain spray, 3 coloured (combo x5); fade: life lost per second; ph: dither phase

// Mp4: a civil car of the traffic. It rides a lane (distance along the lap +
// lateral offset), lives only near the player and comes back ahead of him.
enum TrafficKind : uint8_t { TK_HATCH = 0, TK_SEDAN, TK_VAN, TK_BUS, TK_TRUCK, TK_COUNT };
struct TrafficCar {
  bool on = false;
  uint8_t kind = 0, col = 0;
  float s = 0;            // distance along the lap (px, unwrapped: can pass len)
  float off = 0, offT = 0;  // lateral offset now / wanted (lane)
  float v = 0, vWant = 0; // speed (px/s)
  float blinkT = 0;       // blinker on before a lane change
  int seg = 0;
  V2 pos;
  float heading = 0;
  float prevAlong = 0;    // player's position along it, last frame (grazes)
  bool grazed = false, touched = false;
  bool braking = false;
};
struct Spark { float x, y, h, vx, vy, vh, life, g; };

enum GameState : uint8_t { ST_TITLE = 0, ST_COUNTDOWN, ST_RACE, ST_PAUSED, ST_FINISH };

// Events reported to the network layer (phone haptics / sounds).
enum GameEvent : uint8_t {
  EV_NONE = 0, EV_BANK, EV_WIPE, EV_CRASH, EV_LAP, EV_FINISH, EV_COUNT, EV_GO, EV_MULT, EV_BEST, EV_TOP, EV_ZONE, EV_CLIP, EV_STAR, EV_GUTTER, EV_MEDAL,
  EV_HEAT,  // duel: a heat is over (the next one starts by itself)
  EV_CROWD,  // Mp8: the crowd cheers a big combo (x4 and up)
  EV_GRAZE, EV_WEAVE, EV_TOUCH,  // Mp4: a close pass of a traffic car, 3 in a combo, a touch (-50%)
  EV_REDLIGHT, EV_SHORTCUT,      // Mp6: ran a red light drifting, took the shortcut
  EV_LIVE, EV_TRAIN,             // Mp7: a live event starts (liveKind()), crossed the rails just before the train
};

struct NetStatus {            // filled by the main sketch, shown on screen
  const char* ssid = "";
  const char* pass = "";
  const char* ip = "192.168.4.1";
  int stations = 0;           // phones connected to the AP
  bool controller = false;    // websocket controller connected
};

// Tunables of the two-axle model (physics 2.0). One set for now; per-car
// values come with the car specs (CARROS.md K5).
// arcade TOP 10 with 3 initials, per map and mode (CONTROLE.md 3.2)
struct TopEntry { uint32_t score; char ini[4]; };
struct TopTable {
  TopEntry e[10];
  uint8_t n = 0;
  // position (0..9) this score would take, or -1
  int rankOf(uint32_t score) const {
    if (score == 0) return -1;
    for (int i = 0; i < n; i++) if (score > e[i].score) return i;
    return n < 10 ? n : -1;
  }
  int insert(uint32_t score, const char* ini) {
    int r = rankOf(score);
    if (r < 0) return -1;
    for (int i = (n < 10 ? n : 9); i > r; i--) e[i] = e[i - 1];
    e[r].score = score;
    for (int k = 0; k < 3; k++) {
      char c = ini && ini[k] ? ini[k] : ' ';
      if (c >= 'a' && c <= 'z') c -= 32;
      if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' || c == '.' || c == '-')) c = '?';
      e[r].ini[k] = c;
    }
    e[r].ini[3] = 0;
    if (n < 10) n++;
    return r;
  }
};

// breakdown of a banked drift chain (MECANICAS.md P2)
struct DriftBreak {
  int grazes = 0;          // Mp4: close passes of traffic in this combo
  float base = 0;          // distance x angle x speed points
  float dist = 0;          // C7: distance driven in the combo (px)
  float sidePx = 0;        // distance travelled sideways (px)
  float maxDeg = 0, maxKmh = 0;
  int trans = 0, walls = 0, saves = 0;
  float mult = 1, assist = 1;
  uint32_t lenPts = 0, angPts = 0, spdPts = 0, transPts = 0, total = 0;
};

struct Phys2Params {
  float maxv = 215, acc = 195;
  float yawMax = 3.8f;          // yaw rate asked by full steering (rad/s)
  float frontResp = 8.5f;       // how fast the front tyres reach it (1/s)
  float over = 5.7f;            // over-steer from a sliding rear
  float overBase = 0.2f;        // ... even without throttle
  float grip = 14.0f;            // rear lateral grip below the peak (1/s)
  float peak = 0.135f, fallEnd = 0.57f, tail = 0.25f;  // tyre curve
  float spin = 0.8f;           // throttle -> rear grip loss when sliding
  float wt = 0.28f;             // lift / brake -> rear grip loss
  float hbGrip = 0.35f;          // rear grip with the handbrake pulled
  float scrub = 0.19f;          // speed lost to sideways scrubbing
};
extern Phys2Params phys2;

// Opponent AI (MECANICAS 6.4): one per bot in the race modes
struct AiDriver {
  float pace = 1;        // share of the racing line speed it aims at
  float mistake = 0.1f;  // chance of an error at each braking point
  float aggr = 0.5f;     // how readily it pulls out to overtake
  float driftSkill = 0.95f, driftThr = 0.9f;  // drift: how clean it links drifts, throttle
  float lane = 0, laneWant = 0;  // offset from the racing line (overtaking)
  float errT = 0;        // error in progress (s left)
  int8_t errKind = 0;    // 1 brakes late, 2 runs wide
  int16_t brakeSeg = -1; // last braking point judged
  float stuckT = 0, revT = 0;
  float paceNow = 1, mistakeNow = 0.1f;  // after the rubber band
};
// race standing of a car (index 0 = player, 1.. = bots)
struct Racer {
  int lap = 1;
  bool half = false;
  float finish = 0;      // race time at the line (0 = running)
  float nitro = 0;       // 0..1
  float boostT = 0;      // nitro burning (s)
  bool burning = false;  // the nitro was lit last step
  // drift with rivals: the AI's points, judged like the player's
  float pts = 0, pend = 0, mult = 1, step = 0, calm = 0;
  float sidePx = 0, maxDeg = 0, maxKmh = 0; int8_t side = 0; uint8_t trans = 0;
};

// duels (MECANICAS 6.2, MAPAS Mp3b): one rival, two heats with the roles
// swapped, "MAIS UMA!" on a tie. Tandem is judged (line, angle and style,
// plus proximity and imitation for the chaser); touge by the gap at the line.
enum DuelKind : uint8_t { DUEL_OFF = 0, DUEL_TANDEM, DUEL_TOUGE, DUEL_PRESSURE };  // M10: pressure (6.3)
struct JudgeAcc {  // one car, one heat
  float curveT = 0, curveDriftT = 0, driftT = 0, angSum = 0, kmhSum = 0;
  float proxT = 0, proxSum = 0, matchSum = 0, calm = 0;
  int trans = 0, faults = 0, inits = 0;
  bool wasDrift = false;
  int8_t side = 0;
  bool wasOff = false, wasSpin = false;
};
struct DuelHeat {
  float you = 0, him = 0;  // tandem: notes 0..100; touge: seconds (+ = good for you); pressure: bars 0..100
  uint8_t youLead = 0;
  uint8_t line = 0, ang = 0, style = 0, prox = 0;  // the player's breakdown (tandem)
  uint8_t pass = 0;        // touge: 1 you passed him, 2 he passed you; pressure: 1 his bar ran out, 2 yours
};

// ghost run (M7): one pose every 150 ms, played back with interpolation
struct GhostSample { int16_t x, z; int16_t head; };  // head in 1/4000 rad
static const int GHOST_MAX = 1600;                    // 240 s (3 laps of drift)
static const float GHOST_DT = 0.15f;

class Game {
 public:
  void begin(uint32_t highScore);
  bool setTrack(int idx);     // index into TRACKS (only on the title screen)
  bool setMode(int idx);      // index into MODES
  bool setCar(int idx);       // index into CAR_MODELS
  int carIndex() const { return carIdx; }
  int trackIndex() const { return trackIdx; }
  int modeIndex() const { return modeIdx; }
  const TrackDef& trackInfo() const { return *trackDef; }
  // Mp5: time of day (0 = the map's own, 1 day, 2 dusk, 3 night) and
  // weather (0 dry, 1 rain, 2 fog, 3 snow). Rain: grip -25%, wet road;
  // snow (M6): grip -45%, white ground and flakes.
  void setAmbient(int tod, int weather);
  int ambientTod() const { return todSel; }
  int ambientWeather() const { return weatherSel; }
  bool wet() const { return weatherSel == 1; }
  const Theme& theme() const { return live; }
  // G8: camera 0 chase, 1 bumper, 2 top-down; look back while held
  enum { CAM_CHASE = 0, CAM_BUMPER, CAM_TOP, CAM_COUNT };
  void setCamera(int m) { camMode = (uint8_t)(m < 0 || m >= CAM_COUNT ? 0 : m); }
  int camera() const { return camMode; }
  void setLookBack(bool on) { lookBack = on; }
  bool lookingBack() const { return lookBack; }
  const ModeDef& modeInfo() const { return *modeDef; }
  int laps() const { return duelKind ? 1 : modeDef->laps; }
  void setHighScore(uint32_t h) { hiScore = h; }
  // physics model: 1 = fisica 2.0 (dois eixos), 0 = classica
  void setPhysics(int m) { physModel = m ? 1 : 0; }
  int physics() const { return physModel; }
  // graphics: 0 low, 1 medium, 2 high (view distance); old-TV scanlines
  void setQuality(int q) { quality = q < 0 ? 0 : (q > 2 ? 2 : q); }
  int getQuality() const { return quality; }
  bool scanlineFx = false;
  // TOP 10 of the current map+mode (loaded/saved by the app)
  TopTable top;
  int topRank() const { return topPending; }  // place waiting for initials, or -1
  bool enterInitials(const char* ini);        // returns true if it was stored
  bool topChanged = false;                    // the app saves and clears it
  int attractPhase() const { return attract; } // 0 title, 1 demo, 2 TOP 10, 3 how to play
  // assists: 0 = pro, 1 = normal, 2 = iniciante
  void setAssist(int a) { assistLvl = a < 0 ? 0 : (a > 2 ? 2 : a); }
  int assist() const { return assistLvl; }
  void update(float dt, const Input& in);
  void render(Canvas& g, const NetStatus& net);

  void start();               // title/finish -> countdown
  void pause(bool p);
  void toTitle();             // back to the attract mode

  // read-only state for the HUD / network
  GameState state() const { return st; }
  uint32_t score() const { return totalScore; }
  uint32_t pending() const { return (uint32_t)pendingScore; }
  float mult() const { return multiplier; }
  const DriftBreak& lastBreak() const { return brk; }
  float assistPointMul() const;
  static float pointsPerPx(float deg, float kmh);  // scoring 2.0 (P1)
  int speedKmh() const;
  // phone HUD (Ct3): a fake 5-speed box from the speed (gear 0 = reverse/stopped),
  // engine rpm and the signed drift angle (degrees, + = tail out to the right)
  void hudGauges(int& gear, int& rpm, int& angDeg) const;
  // Parte 14: what the engine sound needs from the player car this frame
  void engineInput(EngineIn& e) const;
  float throttleNow() const { return thrNow; }
  // Mp9/Mp10 (gen.cpp): the maps made on the device. Only on the title
  // screen (they build in the game's track and put the current one back).
  bool makeDaily(uint32_t ymd);                      // the Pista do Dia of that date (YYYYMMDD)
  bool makeStreet(const int16_t (*pts)[2], int n);   // Sua Rua from a route in metres; false = it does not fit
  uint32_t dailyDate() const { return dailyYmd; }
  int genTries() const { return genTry; }
  static bool trackValid(const Track& t, float* minR = nullptr, float* minD = nullptr);
  bool replaying() const { return rpOn; }
  // G11: replay with TV cameras (the best drift of the run, or its last 10 s)
  // and the photo mode (the camera orbits the car, the phone saves the frame)
  bool replayStart();         // from the finish: false when there is nothing to show
  void replayStop();
  bool photoMode() const { return phOn; }
  void photo(bool on);
  int replayCam() const { return rpCamType; }
  int replayCuts() const { return rpCuts; }
  float replaySeconds() const { return rpBestN / (float)RP_HZ; }
  static const int RP_HZ = 25, RP_N = 250;  // 10 s
  float wipe() const { return wipeT; }      // G9 test hooks
  float comboPop() const { return popT; }
  float punch() const { return multPunch; }  // G11: the replay is on screen
  const Car& player() const { return car; }
  int lap() const { return lapNo; }
  uint32_t raceMs() const { return (uint32_t)(raceTime * 1000); }
  uint32_t bestLapMs() const { return (uint32_t)(bestLap * 1000); }
  uint32_t highScore() const { return hiScore; }
  bool newHigh() const { return gotNewHigh; }
  bool drifting() const { return car.drifting; }
  float countdown() const { return cdTime; }

  // events since last call (bitmask of 1<<GameEvent) plus last banked value
  uint32_t takeEvents() { uint32_t e = events; events = 0; return e; }
  uint32_t lastBank() const { return lastBanked; }
  // autopilot input for the current car (attract mode / tests)
  Input demoInput() { Input i; autopilot(car, i); autoNitro(i); if (duelKind == DUEL_TANDEM && !duelLead && st == ST_RACE) chaseCtl(i, 1.0f); return i; }
  void autoNitro(Input& in) const;
  float carSlip() const { return car.slip; }
  // drift zones / clips: stars of the last zone (0..3, -1 failed)
  int lastZoneStars() const { return zoneLastStars; }
  float lastZonePts() const { return zoneLastPts; }
  int zonesCount() const { return zonesHit; }
  int clipsCount() const { return clipsHit; }
  // touge hairpin medals: last one (0 none, 1 bronze, 2 silver, 3 gold) and its number
  int lastMedalTier() const { return lastMedal; }
  int lastMedalHairpin() const { return lastMedalNo; }
  int goldMedals() const { int g = 0; for (int k = 0; k < track.nhair; k++) g += medalsBest[k] == 3; return g; }
  bool inGutter() const { return car.inGutter; }
  // ghost (Drift Solo): the best run of this map+mode, kept by the app
  const GhostSample* ghostData(int& n, uint32_t& score) const { n = ghostN; score = ghostScore; return ghost; }
  void setGhost(const GhostSample* s, int n, uint32_t score);
  bool takeGhostSaved() { bool b = ghostSaved; ghostSaved = false; return b; }
  bool ghostVisible() const { return ghostOn; }
  // stars of the last Drift Solo run (0..3) or -1 when the mode has none
  int runStars() const { return soloStars; }
  bool carOnGrass() const { return car.onGrass; }
  // other cars on the track (1.2): the mode's bots, driven by the autopilot
  static const int MAX_BOTS = 5;
  int botCount() const { return nbots; }
  const Car& bot(int i) const { return bots[i]; }
  int carHits() const { return hits; }  // car-to-car contacts since the start
  float crowd() const { return crowdHype; }
  // Mp4: traffic
  static const int MAX_TRAFFIC = 8;
  int trafficCount() const { return ntraf; }
  const TrafficCar& traffic(int i) const { return traf[i]; }
  bool trafficOn() const { return ntraf > 0; }
  // Mp6: traffic lights (0 green, 1 yellow, 2 red) and the shortcut
  int lightCount() const { return track.nlights; }
  int lightPhase(int k) const;
  float lightStopDistAt(float s) const { return lightStopDist(s); }  // tests
  bool takeShortcut = false;  // test / demo: the autopilot takes the shortcut
  bool noDetour = false;      // test: the autopilot waits at the raised bridge
  bool sprintOn() const { return modeDef->sprint && track.sprintEnd > 0; }
  // Mp7: live events
  int liveKind() const { return lastLive; }        // the last one that started (LiveKind)
  float liveT(int k) const;                        // seconds into its cycle (-1 before the first)
  bool liveStopping(int k) const;                  // the road is closed or about to be (train, bridge)
  bool liveBlock(int k, float& from, float& to) const;  // closed now: from..to along the lap (px)
  bool craneDown(int k, int& side, float& y) const;     // container low over a lane (side +1 left)
  float trainPos(int k) const;                     // train centre across the road (px, + = left)
  float bridgeAngle(int k) const;                  // 0 down .. 0.9 rad up
  float blackout() const;                          // 0 lights on .. 1 all out
  static void trafficSize(int kind, float& halfLen, float& halfWid, float& height);
  int initsCount() const { return initsSeen; }  // special drift starts this run (M6)
  // what this run did, for the career's feats (C6)
  struct RunStats {
    uint32_t bestBank = 0;  // biggest banked combo
    int8_t bestZone = -1;   // most stars in a drift zone (-1 none)
    uint8_t maxTrans = 0;   // most transitions in one combo
    uint8_t cleanLaps = 0;  // laps without touching the grass
    float proxS = 0;        // tandem: seconds glued to the leader (proximity > 50%)
    uint16_t grazes = 0;    // Mp4: close passes of traffic
    uint8_t weaves = 0, touches = 0, trafficHits = 0;
    float minPress = 100;   // M10: the lowest your pressure bar went
    uint8_t nitroUses = 0;  // C7: times you lit the nitro
    uint8_t bestJudge = 0;  // C7: your best judge's note in a tandem heat
    uint8_t clipRun = 0, bestClipRun = 0;  // C7: clipping points in a row (a missed one breaks it)
    float bestDriftM = 0;   // C7: the longest banked drift, in metres
    float maxMult = 1;      // C7: the highest combo multiplier
  };
  const RunStats& runStats() const { return runSt; }
  // opponents' level (0 easy, 1 normal, 2 hard) and number: 3..5 in the
  // race (M8), 0..5 in the drift (0 = alone, with the ghost and the stars)
  void setRivals(int level, int count, int driftCount = -1) {
    aiLevel = (uint8_t)(level < 0 ? 0 : (level > 2 ? 2 : level));
    aiCount = (uint8_t)(count < 3 ? 3 : (count > MAX_BOTS ? MAX_BOTS : count));
    if (driftCount >= 0) driftRivals = (uint8_t)(driftCount > MAX_BOTS ? MAX_BOTS : driftCount);
  }
  int rivalLevel() const { return aiLevel; }
  int rivalCount() const { return aiCount; }
  int driftRivalCount() const { return driftRivals; }
  bool raceMode() const { return modeDef->race; }
  // drift alone: the ghost of the best run and the map's stars
  bool solo() const { return !modeDef->race && driftRivals == 0; }
  bool ghostRun() const { return modeDef->ghost && solo(); }
  bool rivals() const { return nbots > 0; }   // a place to show (race or drift with rivals)
  uint32_t racerPoints(int idx) const;        // drift: points of the player (0) or a rival
  int place() const;                          // 1 = leading (player)
  int racers() const { return nbots + 1; }
  float nitro() const { return rac[0].nitro; }
  bool boosting() const { return car.boost; }
  // finishing order of the last race: indexes (0 = player, 1.. = bots)
  int order(int* idx) const;
  const Racer& racer(int i) const { return rac[i]; }
  int stuckEvents() const { return respawns; }  // AI cars put back on the track
  // career (CARREIRA.md): fixed rivals (cars, paints, drivers) instead of
  // the free-play picks, and the player car's spec with its parts
  struct Lineup {
    uint8_t n = 0;
    uint8_t model[MAX_BOTS];
    CarPaint paint[MAX_BOTS];
    float pace[MAX_BOTS], mistake[MAX_BOTS], aggr[MAX_BOTS], skill[MAX_BOTS], thr[MAX_BOTS];
  };
  void setLineup(const Lineup& l) { lineup = l; }
  void clearLineup() { lineup.n = 0; }
  // career time attack: a race alone against the clock
  void setSoloRace(bool on) { soloRaceOn = on; }
  bool soloRace() const { return soloRaceOn; }
  void setPlayerSpec(const CarSpec* sp) { if (sp) { pspec = *sp; pspecOn = true; } else pspecOn = false; }
  // M10 mastery level of the player's car (1..5): 4 starts the combo at x1.5, 5 a longer nitro
  void setMastery(int lv) { masteryLv = (uint8_t)(lv < 1 ? 1 : lv > 5 ? 5 : lv); }
  int mastery() const { return masteryLv; }
  const CarSpec& specOf(const Car& c) const { return (&c == &car && pspecOn) ? pspec : CAR_MODELS[c.model].spec; }
  // career: the challenge screen (CARREIRA.md 2) on the title: the rival's
  // car turning in 3D, his number, name, class and a line
  void showChallenge(int model, const CarPaint& p, const char* top, const char* name, const char* sub, const char* line) {
    chOn = true; chModel = (uint8_t)model; chPaint = p; chTop = top; chName = name; chSub = sub; chLine = line; chT0 = time;
  }
  void hideChallenge() { chOn = false; }
  bool challengeShown() const { return chOn; }
  // duels: set before start() (career: with a lineup of one rival)
  // (the mode sets it: the Tandem and Touge modes)
  void setDuel(int kind) { duelKind = (uint8_t)(kind < 0 || kind > DUEL_PRESSURE ? 0 : kind); }
  int duel() const { return duelKind; }
  bool duelYouLead() const { return duelLead; }
  int duelHeatNo() const { return heatNo; }         // heat being run (0..)
  int duelHeatsDone() const { return heatsDone; }
  const DuelHeat& duelHeat(int i) const { return heats[i]; }
  int duelWinner() const { return duelWin; }        // 0 running, 1 you, 2 him
  bool duelOneMore() const { return oneMore; }
  float duelGapPx() const { return gapPx; }         // leader ahead of the chaser (px)
  float duelGapS() const { return gapS; }           // the same in seconds
  float duelProx() const { return proxNow; }        // tandem: chaser's proximity now (0..1)
  float duelPress(int i) const { return press[i & 1]; }  // pressure: the bars (0 you, 1 him), 0..100
  void duelTotals(float& you, float& him) const;
  static const int MAX_HEATS = 4;
  bool aiBand = true;  // balance by the gap to the player (off: tests measure the levels)
  // paint of the player car (signature paint of the model by default)
  void setPaint(const CarPaint& p) { paint = p; paintSet = true; }
  const CarPaint& carPaint() const { return paint; }

  Track track;

  // ---- test hooks (simulator): drive the player car in empty space
  bool noWalls = false;
  Car& testCar() { return car; }
  void testStep(const Input& in, float dt) { physics(car, in, dt, false); }
  Car& testBot(int i) { return bots[i]; }
  void testCollide() { collideCars(); }
  void testSpawnBots(int n) { spawnBots(n); }
  bool hideBots = false;
  bool hideTraffic = false;  // test: the same without the civil cars
  bool noDepth = false;      // test: the viaduct maps with the painter's order alone (G10 off)
  bool hideDeck = false;     // test: the same without the viaduct's slab and pillars  // test: draw the frame without the bots (cost of the cars)

 private:
  void resetCar();
  void spawnBots(int n);
  void collideCars();
  void animate(Car& c, const Input& in, float dt);
  Car bots[MAX_BOTS];
  CarPaint botPaint[MAX_BOTS];
  bool chOn = false;
  uint8_t chModel = 0;
  CarPaint chPaint;
  const char *chTop = "", *chName = "", *chSub = "", *chLine = "";
  float chT0 = 0;
  Lineup lineup;
  CarSpec pspec;
  bool pspecOn = false;
  int nbots = 0, hits = 0;
  AiDriver ai[MAX_BOTS];
  Racer rac[1 + MAX_BOTS];
  uint8_t aiLevel = 1, aiCount = 5, driftRivals = 3;
  int playerPlace = 0, respawns = 0;
  void aiDrive(int k, Input& out, float dt);
  void steerTo(const Car& c, float want, float slipWant, Input& out);
  void racerLaps(int idx, const Car& c, int prevSeg);
  float progressOf(int idx) const;
  void botScoring(int k, float dt);
  void burnNitro(int idx, Car& c, const Input& in, float dt);
  bool paintSet = false;
  void physics(Car& c, const Input& in, float dt, bool player);
  void physicsModel(Car& c, const Input& in, float dt, bool player);
  bool offRoad(const Car& c) const;
  float groundAt(const V2& p, int seg) const;  // road height under a point near segment seg
  void physics2(Car& c, const Input& in, float dt, bool player);
  void wallsAndFx(Car& c, const Input& in, float dt, bool player);
  void scoring(float dt);
  void autopilot(const Car& c, Input& out);
  void addSkid(Car& c);
  void spawnSmoke(const V2& p, const V2& v, bool dirt = false, float size = 1.0f);
  void spawnSparks(const V2& p, const V2& v, int n);
  void emit(GameEvent e) { events |= (1u << e); }
  void banner(const char* txt, uint16_t col, float t);

  void drawWorld3D(Canvas& g);       // game3d.cpp
  void drawSky(Canvas& g, const Cam3D& c, int horizon);
  void renderOverlay(Canvas& g, const NetStatus& net);
  void drawHud(Canvas& g);
  void drawMinimap(Canvas& g, int x, int y, int w, int h);
  void drawTitle(Canvas& g, const NetStatus& net);
  void drawFinish(Canvas& g);
  void drawChallenge(Canvas& g);
  // duels (duel.cpp)
  uint8_t duelKind = 0;
  bool duelLead = true, oneMore = false;
  int heatNo = 0, heatsDone = 0, duelWin = 0, hits0 = 0;
  DuelHeat heats[MAX_HEATS];
  JudgeAcc jdg[2];
  float heatPause = 0, passT = 0, gapPx = 0, gapS = 0, proxNow = 0;
  // M10 pressure: each one's bar (0 you, 1 him), the last frame's speed and
  // grass/spin (a hit, the grass or a spin takes a chunk)
  float press[2] = {100, 100}, pressSpd[2] = {0, 0};
  bool pressOff[2] = {false, false}, pressSpin[2] = {false, false};
  float pressHitCool[2] = {0, 0};
  bool pressureStep(float dt);
  void duelPlace();
  void duelStep(float dt);
  void duelAi(Input& bi, float dt);
  void chaseCtl(Input& in, float skill) const;  // the chaser holds its gap behind the leader
  void judgeStep(JudgeAcc& J, const Car& c, float dt);
  float judgeNote(const JudgeAcc& J, uint8_t* line, uint8_t* ang, uint8_t* style) const;
  void endHeat(int passBy);
  void finishRace();
  float progressPx(int idx) const;
  void drawDuelHud(Canvas& g);
  void drawDuelPanel(Canvas& g, bool final);

  GameState st = ST_TITLE;
  float thrNow = 0;  // the player's throttle this frame (engine sound)
  uint32_t dailyYmd = 0;
  int genTry = 0;
  bool genInstall(int k);   // build TRACKS[k] into the track and check it
  void genFinish(int k);    // clips, zones and stars from its curves
  bool rpOn = false, phOn = false;
  struct RpSnap { float x, y; int16_t hd, seg; int8_t steer, pitch; uint8_t slip, spd, fl, pad; };
  RpSnap* rpRing = nullptr;   // last 10 s of every car (allocated the first race)
  RpSnap* rpBest = nullptr;   // the window kept for the replay
  int rpHead = 0, rpCount = 0, rpBestN = 0, rpCars = 1, rpCuts = 0;
  uint32_t rpBestScore = 0;
  float rpAcc = 0, rpT = 0, rpCutT = 0;
  uint8_t rpCamType = 0;
  int8_t rpSide = 1;
  float rpCamX = 0, rpCamY = 0, rpCamH = 0;       // fixed trackside camera
  float phYaw = 0, phDist = 45;
  Car rpSave[1 + MAX_BOTS];
  void rpReset();
  void rpRecord(float dt);
  void rpKeep(uint32_t score);
  void rpStep(float dt, const Input& in);
  void rpApply(float t);
  void rpCamera();
public:
  // camera override (replay / photo), read by drawWorld3D
  bool camOv = false;
  float camOvX = 0, camOvY = 0, camOvZ = 0, camOvYaw = 0, camOvPitch = 0, camOvZoom = 1;
private:
  const TrackDef* trackDef = nullptr;
  Theme live{};                    // the map's theme with time of day and weather applied
  uint8_t todSel = 0, weatherSel = 0;
  float gripMul = 1.0f, sprayAcc = 0;
  TCol dirtA{150, 112, 70}, dirtB{136, 100, 62};  // F7: dirt colours, lit like the map
  void buildAmbient();
  const ModeDef* modeDef = nullptr;
  int trackIdx = 0, modeIdx = 0;
  uint8_t physModel = 1, assistLvl = 1, quality = 2;
  Car car;
  V2 cam;                // (unused by 3D view, kept for look-ahead smoothing)
  float camYaw = 0;      // chase camera yaw (follows the direction of travel)
  float camSway = 0;     // drift sway of the chase camera (smoothed slip angle)
  uint8_t camMode = 0;
  bool lookBack = false;
  CarPaint paint;
  int scrW = 240, scrH = 135;

  // scoring
  float pendingScore = 0;
  uint32_t totalScore = 0, hiScore = 0, lastBanked = 0;
  bool gotNewHigh = false;
  float multiplier = 1;     // 1..5 in 0.5 steps (P3)
  uint8_t masteryLv = 1;
  float baseMult() const { return masteryLv >= 4 ? 1.5f : 1.0f; }
  float crowdHype = 0;      // Mp8: seconds of cheering left (Festival)
  RunStats runSt;
  TrafficCar traf[MAX_TRAFFIC];
  int ntraf = 0;           // traffic cars on this run (0 = none)
  uint32_t trafSeed = 1;
  float trafRnd();
  float progressS(const Car& c) const;
  void trafficStart();
  void trafficPlace(TrafficCar& t, float s, int lane);
  void trafficPose(TrafficCar& t);
  void trafficStep(float dt);
  void trafficCollide(Car& c, bool player);
  float trafficAvoid(const Car& c, float lookPx, float* dist = nullptr) const;
  // ^ lateral shift to get past the traffic ahead
  float lightStopDist(float s) const;  // Mp6: distance to a red light's stop line ahead (-1 none)
  float lightClock = 0;    // Mp6: the lights' cycle (from the start: the same every run)
  bool brWas = false;      // the player was on the shortcut last frame
  uint8_t lastLive = 0;
  void liveCollide(Car& c, bool player, float tt);   // Mp7: closed road, container
  float liveStopAhead(const Car& c) const;          // distance to a closed road ahead (-1 none)
  bool detourWanted() const;                        // the bridge is (going) up: take the detour
  void cityStep(int prevSeg, float dt);  // Mp6: red lights run, shortcut taken
  bool crossLine(bool& half, int prevSeg, int seg) const;  // lap / sprint finish line
  void drawTraffic(Canvas& g, const Cam3D& cam, const Fog& fog, int i, float depth, bool night);
  void drawLive(Canvas& g, const Cam3D& c, int k, float depth, float hRef);  // Mp7: gates, train, bridge, crane
  bool soloRaceOn = false;
  bool lapGrass = false;
  float chainTime = 0;      // time spent drifting in current chain
  float stepTime = 0;       // continuous drift since the last +0.5
  int lastSide = 0;         // side of the slide (-1/+1) for transitions
  bool nearWall = false, overLimit = false;
  DriftBreak cur, brk;      // chain being built / last banked (P2)
  float breakShow = 0;
  void resetChain();
  void addMult(float v);
  float calmTime = 0;       // time since drift ended
  float driftTime = 0;

  // race
  int lapNo = 1;
  float raceTime = 0, lapStart = 0, bestLap = 0, lastLap = 0;
  float cdTime = 0;
  int lastCdShown = 0;
  bool halfway = false;
  float finishTimer = 0;
  int topPending = -1;
  // drift zones / clipping points (M5) and ghost (M7)
  int zoneActive = -1;
  float zonePts = 0, zoneCalm = 0;
  uint8_t zoneDone = 0, clipDone = 0;   // per lap, bit per zone / clip
  uint8_t clipMiss = 0;                 // per lap: clips driven past without touching
  uint16_t hairDone = 0;
  int hairActive = -1;
  float hairDeg = 0, hairKmh = 0;
  int lastMedal = 0, lastMedalNo = 0;
  uint8_t medalsBest[12] = {};
  float gutterCool = 0;
  int8_t zoneStarsBest[4] = {};         // best stars of each zone this run
  void lineMarkers(float dt, bool drifting, float pts);
  bool ghostOn = false;
  CarPose ghostPose;
  int ghostSeg = 2;
  float ghostY = 0;
  GhostSample rec[GHOST_MAX];
  int recN = 0;
  float recT = 0;
  GhostSample ghost[GHOST_MAX];
  int ghostN = 0;
  bool ghostSaved = false;              // the app stores it and clears this
  int soloStars = -1;
  uint32_t ghostScore = 0;
  float zoneLastPts = 0;
  int zoneLastStars = 0, zonesHit = 0, clipsHit = 0, initsSeen = 0;
  int carIdx = 0;
  int attract = 0;
  float attractT = 0;
  void drawTop10(Canvas& g, int x, int y, int w, int h);
  void drawHowTo(Canvas& g);
  float crashCooldown = 0;

  // fx
  static const int MAX_SKID = 700;
  Skid skids[MAX_SKID];
  int skidHead = 0, skidCount = 0;
  static const int MAX_SMOKE = 80;
  Smoke smoke[MAX_SMOKE];
  int smokeHead = 0;
  float smokeAcc = 0;
  static const int MAX_SPARK = 24;
  Spark sparks[MAX_SPARK];
  int sparkHead = 0;

  char bannerTxt[24] = {0};
  uint16_t bannerCol = 0xFFFF;
  float bannerT = 0, bannerDur = 1;
  // G9: animated HUD + transitions
  float wipeT = 0;            // screen wipe (0.45 s, counts down)
  float popT = 0;             // banked combo pop-up rising
  uint32_t popVal = 0;
  float popMult = 1;
  float multPunch = 0, multSeen = 1;
  void drawWipe(Canvas& g);
  float time = 0;

  uint32_t events = 0;
};
