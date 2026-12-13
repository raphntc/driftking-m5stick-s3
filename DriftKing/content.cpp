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
// The original circuit, now with an S on the top straight.
static const int16_t SUNSET_CTRL[][2] = {
  {300, 180}, {480, 110}, {680, 210}, {880, 120}, {1130, 220},
  {1260, 340}, {1250, 480}, {1120, 540}, {960, 500}, {820, 430},
  {690, 470}, {660, 600}, {760, 700}, {960, 740}, {1180, 760},
  {1290, 880}, {1220, 1010}, {1000, 1050}, {700, 1040}, {460, 1000},
  {300, 900}, {330, 760}, {440, 650}, {420, 520}, {260, 470},
  {160, 360}, {180, 240},
};
static const ZoneDef SUNSET_ZONES[] = {{30, 140, {380, 660, 1040}}, {344, 450, {200, 350, 560}}, {760, 900, {320, 560, 880}}};
static const ClipDef SUNSET_CLIPS[] = {{85}, {253}, {379}, {558}, {783}, {876}, {970}};

// ---------------------------------------------------------------- Orla
// Beach avenue: a snaking coastal S along the sand, a loop around the pier
// and a zigzag through the city blocks. Palms, kiosks and buildings.
static const int16_t ORLA_CTRL[][2] = {
  {300, 420}, {560, 320}, {800, 440}, {1040, 320}, {1280, 440},
  {1520, 320}, {1780, 400}, {2000, 330}, {2200, 420}, {2230, 620},
  {2060, 700}, {1880, 640}, {1720, 720}, {1760, 900}, {1960, 980},
  {2140, 1100}, {2060, 1290}, {1800, 1300}, {1640, 1150}, {1440, 1220},
  {1260, 1080}, {1060, 1180}, {860, 1060}, {680, 1240}, {460, 1220},
  {321, 1058}, {384, 885}, {260, 740}, {170, 560},
};
static const PropRule ORLA_PROPS[] = {
  {PROP_PALM, 3, 0, 1, 6, 10},
  {PROP_KIOSK, 19, 7, 1, 24, 6},
  {PROP_BUILDING, 4, 1, -1, 30, 40},
  {PROP_PALM, 9, 4, -1, 4, 4},
};
static const ZoneDef ORLA_ZONES[] = {{320, 500, {550, 940, 1490}}, {595, 795, {1300, 2240, 3540}}, {870, 945, {230, 390, 620}}};
static const ClipDef ORLA_CLIPS[] = {{85}, {166}, {437}, {530}, {636}, {704}, {772}, {907}};

// ---------------------------------------------------------------- Porto
// Container terminal: a fast quay straight, then a maze of turns between
// the stacks and a long S under the cranes.
static const int16_t PORTO_CTRL[][2] = {
  {380, 360}, {700, 300}, {866, 420}, {1060, 330}, {1380, 300},
  {1700, 320}, {1960, 420}, {2030, 640}, {1820, 720}, {1640, 640},
  {1460, 720}, {1520, 900}, {1780, 940}, {2000, 1060}, {1980, 1300},
  {1700, 1380}, {1440, 1280}, {1220, 1380}, {981, 1290}, {980, 1080},
  {780, 960}, {560, 1080}, {360, 1020}, {300, 800}, {375, 650},
  {316, 517},
};
static const PropRule PORTO_PROPS[] = {
  {PROP_CONTAINERS, 4, 0, 0, 12, 26},
  {PROP_CRANE, 29, 5, 1, 44, 10},
  {PROP_SHIP, 140, 60, -1, 90, 0},
  {PROP_BUILDING, 13, 3, -1, 70, 30},
};
static const ZoneDef PORTO_ZONES[] = {{325, 445, {350, 610, 960}}, {700, 800, {260, 440, 700}}, {940, 995, {160, 280, 450}}};
static const ClipDef PORTO_CLIPS[] = {{80}, {294}, {398}, {560}, {653}, {735}, {808}, {945}};

// ---------------------------------------------------------------- Grade Neon
// Abstract synthwave world: compact and technical, a corner every few
// seconds; almost no objects, so it is also the cheapest map to draw.
static const int16_t NEON_CTRL[][2] = {
  {284, 249}, {560, 180}, {740, 281}, {920, 180}, {1140, 200},
  {1380, 260}, {1460, 460}, {1280, 560}, {1100, 500}, {960, 620},
  {1080, 780}, {1320, 760}, {1460, 900}, {1400, 1120}, {1180, 1220},
  {1000, 1100}, {820, 1220}, {600, 1240}, {461, 1098}, {542, 941},
  {420, 800}, {220, 760}, {160, 560}, {286, 417},
};
static const PropRule NEON_PROPS[] = {
  {PROP_NEON, 5, 0, 0, 4, 0},
  {PROP_TOWER, 23, 9, 0, 90, 60},
};
static const ZoneDef NEON_ZONES[] = {{230, 440, {510, 880, 1400}}, {590, 690, {170, 300, 470}}, {740, 860, {330, 560, 890}}};
static const ClipDef NEON_CLIPS[] = {{93}, {267}, {384}, {608}, {646}, {770}, {804}, {966}};

#define N(a) (uint8_t)(sizeof(a) / sizeof(a[0]))
const TrackDef TRACKS[] = {
  {"sol", "Por do Sol", SUNSET_CTRL, N(SUNSET_CTRL), 30, 5, 58, 8, &THEMES[0], nullptr, 0,
   SUNSET_ZONES, N(SUNSET_ZONES), SUNSET_CLIPS, N(SUNSET_CLIPS), "horizonteroxo", {6000, 12000, 18000}},
  {"orla", "Orla", ORLA_CTRL, N(ORLA_CTRL), 32, 5, 62, 0, &THEMES[1], ORLA_PROPS, N(ORLA_PROPS),
   ORLA_ZONES, N(ORLA_ZONES), ORLA_CLIPS, N(ORLA_CLIPS), "orlaproibida", {12000, 25000, 38000}},
  {"porto", "Porto", PORTO_CTRL, N(PORTO_CTRL), 34, 5, 66, 10, &THEMES[2], PORTO_PROPS, N(PORTO_PROPS),
   PORTO_ZONES, N(PORTO_ZONES), PORTO_CLIPS, N(PORTO_CLIPS), "conteiner808", {6000, 12000, 19000}},
  {"neon", "Grade Neon", NEON_CTRL, N(NEON_CTRL), 28, 4, 56, 0, &THEMES[3], NEON_PROPS, N(NEON_PROPS),
   NEON_ZONES, N(NEON_ZONES), NEON_CLIPS, N(NEON_CLIPS), "horizonteroxo", {7000, 14000, 22000}},
};
const int NUM_TRACKS = sizeof(TRACKS) / sizeof(TRACKS[0]);

const ModeDef MODES[] = {
  {"da", "Drift Attack", 3, true, RANK_SCORE, false, false},
  {"solo", "Drift Solo", 2, true, RANK_SCORE, true, true},
};
const int NUM_MODES = sizeof(MODES) / sizeof(MODES[0]);
