// DriftKing - tracks, themes and modes (see content.h).
#include "content.h"

const Theme THEMES[] = {
  {
    "Entardecer",
    {22, 26, 70}, {120, 70, 140}, {255, 160, 100},   // sky
    {255, 150, 110}, {255, 214, 140}, 0.9f,          // sun
    {104, 72, 128}, {48, 40, 74}, {255, 210, 120},   // mountains, city, windows
    {58, 128, 56}, {50, 114, 50},                    // grass stripes
    {78, 80, 88}, {72, 74, 82}, {210, 210, 200},     // asphalt, centre line
    {225, 40, 40}, {240, 240, 240},                  // curbs
    {30, 90, 210}, {235, 235, 240},                  // tyre walls
    {60, 62, 70}, {255, 226, 150},                   // lamp pole, lamp
    {230, 160, 130}, 150, 430,                       // fog
  },
};

// Por do Sol: the original circuit.
static const int16_t SUNSET_CTRL[][2] = {
  {300, 180},  {620, 160},  {900, 170},  {1130, 220}, {1260, 340},
  {1250, 480}, {1120, 540}, {960, 500},  {820, 430},  {690, 470},
  {660, 600},  {760, 700},  {960, 740},  {1180, 760}, {1290, 880},
  {1220, 1010},{1000, 1050},{700, 1040}, {460, 1000}, {300, 900},
  {330, 760},  {440, 650},  {420, 520},  {260, 470},  {160, 360},
  {180, 240},
};

const TrackDef TRACKS[] = {
  {"sol", "Por do Sol", SUNSET_CTRL, sizeof(SUNSET_CTRL) / sizeof(SUNSET_CTRL[0]), 30, 5, 58, 8, &THEMES[0]},
};
const int NUM_TRACKS = sizeof(TRACKS) / sizeof(TRACKS[0]);

const ModeDef MODES[] = {
  {"da", "Drift Attack", 3, true, RANK_SCORE},
};
const int NUM_MODES = sizeof(MODES) / sizeof(MODES[0]);
