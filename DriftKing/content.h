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
};

// A circuit: Catmull-Rom control points (world units, closed loop,
// clockwise) plus widths, scenery spacing and theme.
struct TrackDef {
  const char* id;               // short id used in save keys
  const char* name;
  const int16_t (*ctrl)[2];
  uint8_t nctrl;
  float halfW, curbW, wallOff;  // half asphalt width, curb width, barrier distance
  uint8_t lampEvery;            // lamp post every N track points
  const Theme* theme;
};

// How a race is played and won.
enum ModeRank : uint8_t { RANK_SCORE = 0, RANK_TIME };
struct ModeDef {
  const char* id;               // short id used in save keys
  const char* name;
  uint8_t laps;
  bool driftScoring;            // drift points are counted
  ModeRank rank;                // what the record is
};

extern const Theme THEMES[];
extern const TrackDef TRACKS[];
extern const int NUM_TRACKS;
extern const ModeDef MODES[];
extern const int NUM_MODES;
