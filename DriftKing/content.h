// DriftKing - game content as data: tracks, visual themes and game modes
// (PLANO.md parte 3: Mp1 / 1.1 / 1.3). Adding a map or a mode means adding
// a table entry here.
#pragma once
#include <stdint.h>

struct TCol { float r, g, b; };

// Colours and light of a map (sky, ground, track, fog).
struct Theme {
  const char* name;
  TCol skyTop, skyMid, skyLow;
  TCol sunOuter, sunInner;
  float sunAngle;               // world direction of the sun (radians)
  TCol mountains, city, cityLight;
  TCol grassA, grassB;
  TCol asphA, asphB, line;
  TCol curbA, curbB;
  TCol wallA, wallB;
  TCol pole, lamp;
  TCol fog;
  float fogStart, fogEnd;
  // G7: sky, ground and barrier style (0 = the original look)
  uint8_t sky;                  // SKY_*
  uint8_t ground;               // GROUND_*
  uint8_t wallStyle;            // WALL_*
  uint8_t clouds;               // number of clouds (2 parallax layers)
  bool stars;
  TCol extra;                   // sea / grid lines / neon edge colour
  TCol cloud;
  uint8_t light;                // 0 day, 1 dusk, 2 night (headlights, glow)
};
enum SkyStyle : uint8_t { SKY_HILLS = 0, SKY_COAST, SKY_PORT, SKY_NEON, SKY_MOUNTAIN, SKY_GARAGE, SKY_ROOM };
enum GroundStyle : uint8_t { GROUND_GRASS = 0, GROUND_SAND, GROUND_CONCRETE, GROUND_GRID, GROUND_FOREST, GROUND_CARPET };
enum WallStyle : uint8_t { WALL_TYRES = 0, WALL_CONCRETE, WALL_NEON, WALL_RAIL, WALL_PENCIL };

// Scenery placed along the track by rules (MAPAS.md 5: props).
enum PropKind : uint8_t {
  PROP_PALM = 0, PROP_KIOSK, PROP_BUILDING, PROP_CONTAINERS, PROP_CRANE, PROP_SHIP,
  PROP_NEON, PROP_CONE, PROP_TOWER, PROP_CEDAR, PROP_PILLAR, PROP_VENDING, PROP_SIGN,
  PROP_STAND, PROP_TENT, PROP_FLARE,  // Festival (Mp8): grandstand with crowd, tent, coloured smoke
  // Parte 13: the Interior and the touges
  PROP_CANE, PROP_HANGAR, PROP_ROCK, PROP_CACTUS, PROP_PINE, PROP_MAPLE, PROP_BAMBOO, PROP_LANTERN, PROP_WAGON,
  // Parte 15: the Quarto Gigante (the car is a toy on a bedroom floor)
  PROP_BOOKS, PROP_TOYBLOCK, PROP_MUG,
  PROP_COUNT
};
struct PropRule {
  uint8_t kind;
  uint8_t every;                // one every N track points
  uint8_t phase;
  int8_t side;                  // +1 left, -1 right, 0 both sides
  uint8_t off;                  // extra distance beyond the barrier
  uint8_t jitter;               // random extra distance
};
// Drift zone (M5 / MECANICAS.md 7.1): a stretch of the lap, in 1/1000 of
// the lap length, with the points needed for 1, 2 and 3 stars.
struct ZoneDef { uint16_t from, to; uint16_t star[3]; };
// Clipping point at a place of the lap (1/1000); the inside of the curve
// is found automatically.
struct ClipDef { uint16_t at; };
// Hairpin with a medal (MAPAS.md touge): where it is (1/1000 of the lap) and
// the drift angle (degrees) and speed (km/h) for gold.
struct HairpinDef { uint16_t at; uint8_t deg; uint8_t kmh; };

// A circuit: Catmull-Rom control points (world units, closed loop,
// clockwise) plus widths, scenery spacing and theme.
// Mp7: something that happens on the map during the race, again and again:
// a train at a level crossing, a drawbridge going up, a crane lowering a
// container over a lane, the city's lights going out
enum LiveKind : uint8_t { LIVE_TRAIN = 1, LIVE_BRIDGE, LIVE_CRANE, LIVE_BLACKOUT };
struct LiveDef {
  uint8_t kind;
  uint16_t at;      // where, in 1/1000 of the lap (not used by the blackout)
  uint8_t period;   // seconds between two
  uint8_t start;    // seconds from the start to the first one
};

struct TrackDef {
  const char* id;               // short id used in save keys
  const char* name;
  const int16_t (*ctrl)[2];
  uint8_t nctrl;
  float halfW, curbW, wallOff;  // half asphalt width, curb width, barrier distance
  uint8_t lampEvery;            // lamp post every N track points (0 = none)
  const Theme* theme;
  const PropRule* props;
  uint8_t nprops;
  const ZoneDef* zones;
  uint8_t nzones;
  const ClipDef* clips;
  uint8_t nclips;
  const char* music;            // phone soundtrack for the race (web/music/<id>.json)
  uint16_t soloStars[3];        // Drift Solo points for 1, 2 and 3 stars (M7)
  // Mp3: height (world units) and width (% of the base widths) at each
  // control point; nullptr = flat / constant width
  const int16_t* height;
  const uint8_t* width;
  const HairpinDef* hairpins;   // touge hairpins with medals (Mp3b)
  uint8_t nhairpins;
  bool gutter;                  // concrete gutter on the inside of the curves
  uint8_t dirtFrom = 0, dirtTo = 0;  // F7: a dirt stretch, in % of the lap (none when equal)
  bool crowd = false;           // Mp8: a crowd that cheers a x5 combo
  uint8_t lanes = 0;            // Mp4: traffic lanes (0 = no traffic on this map)
  // Mp6: a shortcut (atalho): world points from where it leaves the lap to
  // where it joins it again; narrower, with its own barriers
  const int16_t (*branch)[2] = nullptr;
  uint8_t nbranch = 0;
  const uint16_t* lights = nullptr;   // Mp6: traffic lights, in 1/1000 of the lap
  uint8_t nlights = 0;
  uint16_t sprintEnd = 0;       // Mp6: Sprint A->B finish, in 1/1000 of the lap (0 = no sprint)
  bool deck = false;            // G10: the road passes over itself (viaduct): depth buffer, pillars
  const LiveDef* live = nullptr;  // Mp7: live events
  uint8_t nlive = 0;
  // Parte 13: surfaces. grip: % of the road's grip everywhere (the frozen lake);
  // sandOff: off the road is sand: it slides, but the combo goes on
  uint8_t grip = 100;
  bool sandOff = false;
};

// How a race is played and won.
enum ModeRank : uint8_t { RANK_SCORE = 0, RANK_TIME };
struct ModeDef {
  const char* id;               // short id used in save keys
  const char* name;
  uint8_t laps;
  bool driftScoring;            // drift points are counted
  ModeRank rank;                // what the record is
  bool ghost;                   // races against the ghost of the best run (M7)
  bool stars;                   // gives stars by the track's soloStars
  uint8_t bots;                 // other cars on the track (1.2), driven by the autopilot
  bool race;                    // race against AI opponents: positions, nitro (M8)
  const char* maps;             // ids of the maps of this mode, space separated (nullptr = all)
  uint8_t duel = 0;             // DuelKind: 1 tandem, 2 touge (one rival, two heats)
  uint8_t traffic = 0;          // Mp4: civil traffic on maps with lanes (0 none, 1 light, 2 rush hour)
  bool sprint = false;          // Mp6: from A to B (the map's sprintEnd), no laps
};
// is the map in the mode's list?
bool modeHasTrack(int mode, int track);
int firstTrackOf(int mode);

extern const Theme THEMES[];
extern TrackDef TRACKS[];   // not const: the last two are made at run time (Mp9/Mp10)
extern const int NUM_TRACKS;
// Mp9/Mp10: the maps made on the device. TRACK_DAILY is the Pista do Dia
// (drawn from the date), TRACK_STREET is Sua Rua (a GPX route or a track
// drawn on the phone). Their points, zones and clips live in RAM.
extern const int TRACK_DAILY, TRACK_STREET;
static const int GEN_MAXC = 64;
extern int16_t GEN_CTRL[2][GEN_MAXC][2];
extern ZoneDef GEN_ZONES[2][2];
extern ClipDef GEN_CLIPS[2][8];
extern const ModeDef MODES[];
extern const int NUM_MODES;
