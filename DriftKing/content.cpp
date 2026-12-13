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
    SKY_HILLS, GROUND_GRASS, WALL_TYRES, 4, false,
    {0, 0, 0}, {255, 196, 186},                      // -, clouds
  },
  {
    "Amanhecer na praia",
    {40, 90, 170}, {140, 175, 225}, {255, 205, 160},
    {255, 200, 130}, {255, 246, 210}, -1.3f,
    {96, 118, 150}, {70, 82, 112}, {255, 236, 170},
    {226, 202, 146}, {216, 192, 136},                // sand
    {92, 94, 102}, {86, 88, 96}, {236, 236, 226},
    {30, 30, 34}, {240, 240, 240},                   // calcadao de ondas (preto e branco)
    {205, 205, 200}, {190, 190, 186},                // muretas
    {70, 72, 80}, {255, 244, 210},
    {205, 220, 238}, 160, 430,
    SKY_COAST, GROUND_SAND, WALL_CONCRETE, 7, false,
    {40, 116, 176}, {252, 248, 244},                 // mar, nuvens
  },
  {
    "Porto ao anoitecer",
    {30, 34, 54}, {84, 82, 104}, {196, 132, 100},
    {232, 120, 80}, {255, 196, 136}, 2.4f,
    {62, 62, 80}, {40, 42, 58}, {255, 184, 84},
    {122, 122, 120}, {114, 114, 112},                // concreto
    {66, 68, 74}, {62, 64, 70}, {232, 200, 60},
    {232, 190, 40}, {32, 32, 32},                    // zebra amarela e preta
    {172, 172, 166}, {152, 152, 148},                // barreiras de concreto
    {60, 60, 66}, {255, 204, 124},
    {150, 122, 112}, 130, 420,
    SKY_PORT, GROUND_CONCRETE, WALL_CONCRETE, 8, false,
    {200, 172, 64}, {118, 108, 124},
  },
  {
    "Grade Neon",
    {4, 2, 16}, {42, 8, 74}, {255, 42, 142},
    {255, 60, 150}, {255, 232, 92}, 0.0f,
    {255, 80, 220}, {20, 10, 40}, {0, 240, 255},
    {10, 4, 26}, {10, 4, 26},
    {16, 12, 30}, {20, 14, 36}, {0, 240, 255},
    {255, 40, 200}, {24, 12, 44},
    {0, 240, 255}, {255, 40, 200},
    {80, 40, 120}, {0, 240, 255},
    {44, 10, 66}, 180, 430,
    SKY_NEON, GROUND_GRID, WALL_NEON, 0, true,
    {150, 40, 255}, {0, 0, 0},
  },
};

// ---------------------------------------------------------------- Por do Sol
// The original circuit.
static const int16_t SUNSET_CTRL[][2] = {
  {300, 180},  {620, 160},  {900, 170},  {1130, 220}, {1260, 340},
  {1250, 480}, {1120, 540}, {960, 500},  {820, 430},  {690, 470},
  {660, 600},  {760, 700},  {960, 740},  {1180, 760}, {1290, 880},
  {1220, 1010},{1000, 1050},{700, 1040}, {460, 1000}, {300, 900},
  {330, 760},  {440, 650},  {420, 520},  {260, 470},  {160, 360},
  {180, 240},
};
static const ZoneDef SUNSET_ZONES[] = {{330, 440, {260, 530, 900}}, {760, 890, {310, 620, 1060}}};
static const ClipDef SUNSET_CLIPS[] = {{236}, {365}, {548}, {778}, {874}};

// ---------------------------------------------------------------- Orla
// Beach avenue: long straights, open curves, palm trees and kiosks on the
// sand, buildings on the other side, the sea all around.
static const int16_t ORLA_CTRL[][2] = {
  {250, 380},  {880, 320},  {1500, 300}, {2000, 380}, {2250, 560},
  {2220, 780}, {2000, 880}, {1620, 900}, {1380, 1000},{1250, 1190},
  {1000, 1280},{620, 1250}, {380, 1120}, {220, 880},  {200, 600},
};
static const PropRule ORLA_PROPS[] = {
  {PROP_PALM, 3, 0, 1, 6, 10},
  {PROP_KIOSK, 19, 7, 1, 24, 6},
  {PROP_BUILDING, 4, 1, -1, 30, 40},
  {PROP_PALM, 9, 4, -1, 4, 4},
};
static const ZoneDef ORLA_ZONES[] = {{320, 440, {310, 620, 1060}}, {945, 995, {130, 260, 440}}};
static const ClipDef ORLA_CLIPS[] = {{347}, {582}, {621}, {982}};

// ---------------------------------------------------------------- Porto
// Container terminal: very open curves for long drifts, cranes and a ship.
static const int16_t PORTO_CTRL[][2] = {
  {400, 400},  {1220, 340}, {1890, 470}, {2160, 880}, {1960, 1280},
  {1480, 1420},{1150, 1220},{810, 1350}, {400, 1220}, {240, 810},
};
static const PropRule PORTO_PROPS[] = {
  {PROP_CONTAINERS, 4, 0, 0, 12, 26},
  {PROP_CRANE, 29, 5, 1, 44, 10},
  {PROP_SHIP, 140, 60, -1, 90, 0},
  {PROP_BUILDING, 13, 3, -1, 70, 30},
};
static const ZoneDef PORTO_ZONES[] = {{600, 700, {260, 510, 870}}, {945, 995, {130, 260, 430}}};
static const ClipDef PORTO_CLIPS[] = {{557}, {638}, {707}, {988}};

// ---------------------------------------------------------------- Grade Neon
// Abstract synthwave world: almost no objects, the fastest map.
static const int16_t NEON_CTRL[][2] = {
  {240, 240},  {720, 180},  {1200, 300}, {1380, 600}, {1200, 840},
  {1320, 1140},{1080, 1380},{660, 1320}, {480, 1020}, {300, 900},
  {180, 600},
};
static const PropRule NEON_PROPS[] = {
  {PROP_NEON, 5, 0, 0, 4, 0},
  {PROP_TOWER, 23, 9, 0, 90, 60},
};
static const ZoneDef NEON_ZONES[] = {{300, 420, {240, 490, 830}}, {430, 550, {240, 490, 830}}};
static const ClipDef NEON_CLIPS[] = {{337}, {407}, {485}, {685}, {811}};

#define N(a) (uint8_t)(sizeof(a) / sizeof(a[0]))
const TrackDef TRACKS[] = {
  {"sol", "Por do Sol", SUNSET_CTRL, N(SUNSET_CTRL), 30, 5, 58, 8, &THEMES[0], nullptr, 0,
   SUNSET_ZONES, N(SUNSET_ZONES), SUNSET_CLIPS, N(SUNSET_CLIPS), "horizonteroxo", {4000, 8000, 13000}},
  {"orla", "Orla", ORLA_CTRL, N(ORLA_CTRL), 32, 5, 62, 0, &THEMES[1], ORLA_PROPS, N(ORLA_PROPS),
   ORLA_ZONES, N(ORLA_ZONES), ORLA_CLIPS, N(ORLA_CLIPS), "orlaproibida", {2500, 6000, 10000}},
  {"porto", "Porto", PORTO_CTRL, N(PORTO_CTRL), 34, 5, 66, 10, &THEMES[2], PORTO_PROPS, N(PORTO_PROPS),
   PORTO_ZONES, N(PORTO_ZONES), PORTO_CLIPS, N(PORTO_CLIPS), "conteiner808", {2000, 5000, 9000}},
  {"neon", "Grade Neon", NEON_CTRL, N(NEON_CTRL), 28, 4, 56, 0, &THEMES[3], NEON_PROPS, N(NEON_PROPS),
   NEON_ZONES, N(NEON_ZONES), NEON_CLIPS, N(NEON_CLIPS), "horizonteroxo", {3500, 7000, 11000}},
};
const int NUM_TRACKS = sizeof(TRACKS) / sizeof(TRACKS[0]);

const ModeDef MODES[] = {
  {"da", "Drift Attack", 3, true, RANK_SCORE, false, false},
  {"solo", "Drift Solo", 2, true, RANK_SCORE, true, true},
};
const int NUM_MODES = sizeof(MODES) / sizeof(MODES[0]);
