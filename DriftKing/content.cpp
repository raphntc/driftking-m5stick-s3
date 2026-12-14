// DriftKing - tracks, themes and modes (see content.h).
#include "content.h"
#include <string.h>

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
    1,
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
    0,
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
    1,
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
    2,
  },
  {
    "Tarde na serra",
    {60, 120, 200}, {130, 180, 230}, {230, 220, 200},
    {255, 236, 190}, {255, 252, 236}, 2.1f,
    {84, 116, 150}, {58, 92, 80}, {255, 236, 170},  // far ridges, near ridges
    {70, 132, 60}, {62, 120, 54},
    {84, 86, 92}, {78, 80, 86}, {236, 236, 228},
    {220, 50, 40}, {240, 240, 240},
    {236, 236, 236}, {200, 200, 204},                // guard-rail
    {70, 72, 80}, {255, 236, 180},
    {170, 196, 220}, 120, 360,
    SKY_MOUNTAIN, GROUND_GRASS, WALL_RAIL, 6, false,
    {110, 140, 170}, {250, 250, 252},
    0,
  },
  {
    "Noite no Monte Kiri",
    {4, 8, 22}, {14, 24, 50}, {40, 52, 84},
    {200, 210, 230}, {246, 246, 236}, -2.2f,         // moon
    {22, 32, 54}, {10, 18, 26}, {255, 220, 150},
    {16, 34, 26}, {14, 30, 22},                      // forest floor
    {44, 46, 54}, {40, 42, 50}, {200, 200, 190},
    {150, 150, 146}, {120, 120, 118},
    {210, 214, 220}, {170, 174, 182},
    {50, 52, 60}, {255, 210, 140},
    {16, 22, 40}, 70, 330,
    SKY_MOUNTAIN, GROUND_FOREST, WALL_RAIL, 0, true,
    {40, 60, 90}, {0, 0, 0},
    2,
  },
  {
    "Garagem a noite",
    {10, 8, 24}, {40, 26, 64}, {120, 70, 110},
    {255, 120, 150}, {255, 220, 200}, 1.2f,
    {36, 30, 60}, {22, 20, 40}, {255, 214, 120},
    {70, 72, 78}, {64, 66, 72},                      // concrete floor
    {82, 84, 90}, {76, 78, 84}, {236, 210, 80},
    {236, 196, 40}, {30, 30, 30},
    {156, 156, 160}, {136, 136, 142},
    {80, 80, 90}, {220, 240, 255},                   // fluorescent tubes
    {30, 26, 46}, 80, 280,
    SKY_GARAGE, GROUND_CONCRETE, WALL_CONCRETE, 0, true,
    {0, 0, 0}, {0, 0, 0},
    2,
  },
  {
    "Festival",
    {50, 110, 200}, {130, 180, 230}, {236, 220, 190},
    {255, 220, 150}, {255, 250, 220}, 2.3f,
    {110, 140, 120}, {90, 96, 110}, {255, 230, 160},
    {96, 98, 104}, {90, 92, 98},                     // parking lot
    {74, 76, 84}, {68, 70, 78}, {245, 245, 245},
    {245, 200, 30}, {30, 30, 34},                    // yellow and black curbs
    {230, 40, 140}, {245, 245, 245},                 // tyre walls, painted
    {70, 72, 80}, {255, 236, 190},
    {214, 222, 232}, 170, 450,
    SKY_HILLS, GROUND_CONCRETE, WALL_TYRES, 5, false,
    {0, 0, 0}, {252, 252, 255},
    0,
  },
  {
    "Centro a tarde",
    {54, 96, 170}, {150, 170, 200}, {240, 200, 160},
    {255, 196, 120}, {255, 240, 200}, 2.0f,
    {90, 96, 118}, {66, 70, 90}, {255, 220, 150},
    {150, 148, 142}, {140, 138, 132},                // calcada
    {70, 72, 78}, {64, 66, 72}, {236, 236, 226},
    {200, 200, 196}, {120, 120, 118},                // meio-fio
    {190, 186, 178}, {170, 166, 160},                // muretas
    {54, 56, 62}, {255, 232, 170},
    {200, 196, 196}, 150, 420,
    SKY_PORT, GROUND_CONCRETE, WALL_CONCRETE, 5, false,
    {200, 172, 64}, {240, 236, 236},
    0,
  },
  {
    "Elevado ao anoitecer",
    {20, 24, 60}, {96, 66, 120}, {236, 138, 96},
    {240, 130, 90}, {255, 200, 140}, 2.6f,
    {60, 50, 86}, {34, 32, 56}, {255, 196, 110},
    {70, 70, 76}, {64, 64, 70},                      // the city below
    {66, 66, 72}, {60, 60, 66}, {236, 220, 150},
    {210, 210, 206}, {150, 150, 146},
    {176, 176, 170}, {160, 160, 154},                // concrete walls
    {60, 60, 66}, {255, 214, 150},
    {150, 110, 120}, 140, 430,
    SKY_PORT, GROUND_CONCRETE, WALL_CONCRETE, 3, false,
    {200, 172, 64}, {160, 120, 140},
    1,
  },
  {
    "Cidade Neon",
    {6, 6, 20}, {24, 12, 48}, {70, 24, 80},
    {255, 60, 160}, {255, 160, 220}, 1.2f,
    {30, 20, 50}, {16, 12, 30}, {255, 80, 200},
    {30, 30, 40}, {26, 26, 36},
    {34, 36, 48}, {30, 32, 44}, {120, 220, 255},    // wet asphalt
    {255, 40, 160}, {30, 30, 40},
    {60, 60, 80}, {44, 44, 60},
    {40, 40, 50}, {120, 220, 255},
    {30, 16, 50}, 110, 380,
    SKY_NEON, GROUND_CONCRETE, WALL_CONCRETE, 0, true,
    {255, 40, 200}, {60, 40, 90},
    2,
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
// Mp7: the drawbridge on the north quay (with the detour behind the
// warehouses) and a crane that lowers a container over a lane
static const int16_t PORTO_BRANCH[][2] = {{960, 335}, {985, 250}, {1020, 200}, {1080, 180}, {1400, 176},
                                          {1450, 196}, {1474, 240}, {1480, 300}};
static const LiveDef PORTO_LIVE[] = {{LIVE_BRIDGE, 139, 40, 16}, {LIVE_CRANE, 600, 22, 8}};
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


// ---------------------------------------------------------------- Centro
// Mp6: city blocks, 90 degree corners in a row, three traffic lights, a
// shortcut across the block of the U (the lap goes around it) and the
// Sprint A->B finish on the long avenue at the bottom.
static const int16_t CENTRO_CTRL[][2] = {
  {156, 507}, {156, 356}, {156, 206}, {171, 171}, {206, 156}, {356, 156}, {507, 156}, 
  {658, 156}, {808, 156}, {843, 171}, {858, 206}, {858, 296}, {858, 387}, {873, 422}, 
  {908, 437}, {1014, 437}, {1120, 437}, {1155, 422}, {1170, 387}, {1170, 296}, {1170, 206}, 
  {1185, 171}, {1220, 156}, {1365, 156}, {1510, 156}, {1545, 171}, {1560, 206}, {1560, 374}, 
  {1560, 543}, {1545, 578}, {1510, 593}, {1376, 593}, {1341, 608}, {1326, 643}, {1326, 808}, 
  {1311, 843}, {1276, 858}, {1145, 858}, {1014, 858}, {883, 858}, {752, 858}, {717, 843}, 
  {702, 808}, {702, 690}, {687, 655}, {652, 640}, {546, 640}, {440, 640}, {405, 655}, 
  {390, 690}, {390, 808}, {375, 843}, {340, 858}, {206, 858}, {171, 843}, {156, 808}, 
  {156, 658},
};
static const PropRule CENTRO_PROPS[] = {
  {PROP_BUILDING, 3, 0, 0, 6, 10},
  {PROP_SIGN, 17, 5, 1, 2, 0},
  {PROP_VENDING, 23, 11, -1, 1, 0},
};
static const int16_t CENTRO_BRANCH[][2] = {{800, 156}, {1014, 156}, {1228, 156}};
static const uint16_t CENTRO_LIGHTS[] = {130, 480, 650};
static const LiveDef CENTRO_LIVE[] = {{LIVE_TRAIN, 690, 34, 28}};  // Mp7: the level crossing on the avenue
static const ClipDef CENTRO_CLIPS[] = {{66}, {201}, {256}, {317}, {372}, {527}, {747}, {848}};

// ---------------------------------------------------------------- Elevado
// Via expressa suspensa: the avenue climbs a ramp and runs on a viaduct over
// the street that comes back under it. Narrow, a wall on each side.
// ---------------------------------------------------------------- Cidade Neon
// The Rei's quarter at night: tight blocks, 90 degree corners one after the
// other, the wall close, neon signs on every corner, wet asphalt.
static const int16_t ELEV_CTRL[][2] = {
  {180, 720}, {180, 590}, {195, 555}, {230, 540}, {386, 540}, {542, 540}, {699, 540}, 
  {855, 540}, {1011, 540}, {1168, 540}, {1324, 540}, {1480, 540}, {1515, 525}, {1530, 490}, 
  {1530, 382}, {1530, 275}, {1515, 240}, {1480, 225}, {1325, 225}, {1170, 225}, {1015, 225}, 
  {860, 225}, {825, 240}, {810, 275}, {810, 419}, {810, 562}, {810, 706}, {810, 850}, 
  {795, 885}, {760, 900}, {628, 900}, {495, 900}, {362, 900}, {230, 900}, {195, 885}, 
  {180, 850},
};
static const int16_t ELEV_H[] = {
  0, 0, 0, 0, 8, 33, 34, 34, 34, 30, 4, 0, 0, 0, 
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 
  0, 0, 0, 0, 0, 0, 0, 0,
};

static const int16_t CNEON_CTRL[][2] = {
  {150, 265}, {150, 184}, {160, 160}, {184, 150}, {298, 150}, {412, 150}, {526, 150}, 
  {550, 160}, {560, 184}, {560, 265}, {560, 346}, {570, 370}, {594, 380}, {690, 380}, 
  {786, 380}, {810, 370}, {820, 346}, {820, 265}, {820, 184}, {830, 160}, {854, 150}, 
  {958, 150}, {1062, 150}, {1166, 150}, {1190, 160}, {1200, 184}, {1200, 285}, {1200, 385}, 
  {1200, 486}, {1190, 510}, {1166, 520}, {1080, 520}, {994, 520}, {970, 530}, {960, 554}, 
  {960, 640}, {960, 726}, {970, 750}, {994, 760}, {1080, 760}, {1166, 760}, {1190, 770}, 
  {1200, 794}, {1200, 880}, {1200, 966}, {1190, 990}, {1166, 1000}, {1043, 1000}, {920, 1000}, 
  {797, 1000}, {674, 1000}, {650, 990}, {640, 966}, {640, 850}, {640, 734}, {630, 710}, 
  {606, 700}, {510, 700}, {414, 700}, {390, 710}, {380, 734}, {380, 850}, {380, 966}, 
  {370, 990}, {346, 1000}, {265, 1000}, {184, 1000}, {160, 990}, {150, 966}, {150, 842}, 
  {150, 718}, {150, 594}, {160, 570}, {184, 560}, {296, 560}, {320, 550}, {330, 526}, 
  {330, 414}, {320, 390}, {296, 380}, {184, 380}, {160, 370}, {150, 346},
};
static const PropRule ELEV_PROPS[] = {
  {PROP_BUILDING, 4, 1, 0, 60, 70},
  {PROP_SIGN, 19, 7, -1, 2, 0},
};
static const uint8_t ELEV_W[] = {100, 100, 100, 100, 100, 90, 85, 85, 85, 85, 90, 100, 100, 100, 100, 100, 100, 100,
                                 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100};
static const ClipDef ELEV_CLIPS[] = {{60}, {420}, {500}, {610}, {760}, {930}};
static const PropRule CNEON_PROPS[] = {
  {PROP_NEON, 4, 0, 0, 3, 0},
  {PROP_BUILDING, 3, 1, 0, 10, 12},
  {PROP_VENDING, 13, 5, 1, 1, 0},
};
static const LiveDef CNEON_LIVE[] = {{LIVE_BLACKOUT, 0, 90, 30}};  // Mp7: the lights go out mid-race
static const ClipDef CNEON_CLIPS[] = {{40}, {150}, {260}, {370}, {470}, {600}, {730}, {880}};

// ---------------------------------------------------------------- Zigue
// Zigue-Zague: estrada de serra com 4 grampos seguidos na descida e uma subida rapida de volta.
static const int16_t ZIGUE_CTRL[][2] = {
  {930, 200}, {660, 200}, {390, 200}, {295, 222}, {270, 280},
  {295, 338}, {390, 360}, {660, 360}, {930, 360}, {1025, 382},
  {1050, 440}, {1025, 498}, {930, 520}, {660, 520}, {390, 520},
  {295, 542}, {270, 600}, {295, 658}, {390, 680}, {660, 680},
  {930, 680}, {1025, 702}, {1050, 760}, {1025, 818}, {930, 840},
  {660, 840}, {390, 840}, {170, 880}, {180, 1010}, {420, 1060},
  {800, 1010}, {1150, 1060}, {1380, 950}, {1440, 720}, {1340, 520},
  {1440, 330}, {1300, 170},
};
static const int16_t ZIGUE_H[] = {
  380, 360, 340, 335, 330, 325, 320, 300, 280, 275,
  270, 265, 260, 240, 220, 215, 210, 205, 200, 180,
  160, 155, 150, 145, 140, 120, 100, 80, 60, 50,
  70, 110, 160, 220, 280, 340, 380,
};
static const uint8_t ZIGUE_W[] = {
  100, 100, 105, 120, 125, 120, 100, 100, 105, 120,
  125, 120, 100, 100, 105, 120, 125, 120, 100, 100,
  105, 120, 125, 120, 100, 100, 105, 105, 105, 105,
  105, 105, 105, 105, 105, 105, 105,
};
static const PropRule ZIGUE_PROPS[] = {
  {PROP_CEDAR, 5, 0, 0, 10, 40},
  {PROP_SIGN, 9, 3, 0, 2, 0},
};
static const ZoneDef ZIGUE_ZONES[] = {{212, 256, {70, 120, 185}}, {470, 512, {70, 125, 195}}, {845, 935, {235, 400, 640}}};
static const ClipDef ZIGUE_CLIPS[] = {{110}, {240}, {354}, {500}, {634}, {886}, {913}};

// ---------------------------------------------------------------- Kiri
// Monte Kiri (touge, inspirado no Monte Haruna): retas rapidas no topo, 5 grampos em escada com valeta e a subida de volta pela floresta.
static const int16_t KIRI_CTRL[][2] = {
  {260, 260}, {560, 170}, {860, 250}, {1120, 180}, {1360, 260},
  {1420, 450}, {1300, 560}, {1090, 600}, {1000, 600}, {910, 600},
  {818, 622}, {794, 680}, {823, 735}, {910, 760}, {1000, 760},
  {1090, 760}, {1177, 785}, {1206, 840}, {1177, 895}, {1090, 920},
  {1000, 920}, {910, 920}, {823, 945}, {794, 1000}, {823, 1055},
  {910, 1080}, {1000, 1080}, {1090, 1080}, {1177, 1105}, {1206, 1160},
  {1177, 1215}, {1090, 1240}, {1000, 1240}, {910, 1240}, {823, 1265},
  {794, 1320}, {823, 1375}, {910, 1400}, {1000, 1400}, {1090, 1400},
  {1167, 1483}, {1080, 1580}, {640, 1560}, {330, 1430}, {220, 1180},
  {330, 960}, {210, 760}, {295, 568}, {200, 420},
};
static const int16_t KIRI_H[] = {
  430, 435, 430, 420, 410, 395, 380, 360, 350, 340,
  335, 330, 325, 320, 310, 300, 295, 290, 285, 280,
  270, 260, 255, 250, 245, 240, 230, 220, 215, 210,
  205, 200, 190, 180, 175, 170, 165, 160, 150, 140,
  125, 115, 110, 125, 180, 250, 320, 380, 420,
};
static const uint8_t KIRI_W[] = {
  100, 100, 100, 100, 100, 100, 100, 100, 100, 105,
  120, 125, 120, 100, 100, 105, 120, 125, 120, 100,
  100, 105, 120, 125, 120, 100, 100, 105, 120, 125,
  120, 100, 100, 105, 120, 125, 120, 100, 100, 105,
  100, 100, 100, 100, 100, 100, 100, 100, 100,
};
static const PropRule KIRI_PROPS[] = {
  {PROP_CEDAR, 3, 0, 0, 8, 50},
  {PROP_SIGN, 11, 5, 0, 2, 0},
  {PROP_VENDING, 97, 20, 1, 6, 0},
};
static const ZoneDef KIRI_ZONES[] = {{185, 218, {100, 170, 270}}, {664, 702, {85, 150, 235}}, {870, 926, {155, 265, 420}}};
static const HairpinDef KIRI_HAIR[] = {{293, 50, 95}, {378, 50, 95}, {455, 50, 95}, {533, 50, 95}, {610, 50, 95}};

// ---------------------------------------------------------------- Garagem
// Garagem Espiral: sobe 2,5 voltas na rampa da esquerda, cruza a ponte no ultimo andar e desce pela da direita.
static const int16_t GARAGEM_CTRL[][2] = {
  {520, 745}, {432, 708}, {395, 620}, {432, 532}, {520, 495},
  {608, 532}, {645, 620}, {608, 708}, {520, 745}, {432, 708},
  {395, 620}, {432, 532}, {520, 495}, {608, 532}, {645, 620},
  {608, 708}, {520, 745}, {432, 708}, {395, 620}, {432, 532},
  {520, 495}, {850, 485}, {1180, 495}, {1268, 532}, {1305, 620},
  {1268, 708}, {1180, 745}, {1092, 708}, {1055, 620}, {1092, 532},
  {1180, 495}, {1268, 532}, {1305, 620}, {1268, 708}, {1180, 745},
  {1092, 708}, {1055, 620}, {1092, 532}, {1180, 495}, {1268, 532},
  {1305, 620}, {1268, 708}, {1180, 745}, {850, 755},
};
static const int16_t GARAGEM_H[] = {
  4, 8, 12, 16, 21, 25, 29, 33, 38, 42,
  46, 50, 55, 59, 63, 67, 72, 76, 80, 84,
  89, 89, 89, 84, 80, 76, 72, 67, 63, 59,
  55, 50, 46, 42, 38, 33, 29, 25, 21, 16,
  12, 8, 4, 4,
};
static const uint8_t GARAGEM_W[] = {
  100, 100, 100, 100, 100, 100, 100, 100, 100, 100,
  100, 100, 100, 100, 100, 100, 100, 100, 100, 100,
  100, 100, 100, 100, 100, 100, 100, 100, 100, 100,
  100, 100, 100, 100, 100, 100, 100, 100, 100, 100,
  100, 100, 100, 100,
};
static const PropRule GARAGEM_PROPS[] = {
  {PROP_PILLAR, 11, 0, 0, 10, 0},
};
static const ZoneDef GARAGEM_ZONES[] = {{60, 330, {715, 1235, 1950}}, {560, 830, {620, 1075, 1700}}};
static const ClipDef GARAGEM_CLIPS[] = {{150}, {330}, {650}, {830}};

// ---------------------------------------------------------------- Festival
// Mp8: a drift festival in a parking lot. A technical course marked with
// tyres: a sweeper by the grandstand, a U-turn, a chicane and a long
// hairpin by the tents. Coloured smoke, and a crowd that cheers a x5 combo.
static const int16_t FEST_CTRL[][2] = {
  {250, 250}, {500, 250}, {750, 250}, {1000, 250}, {1160, 310},
  {1180, 460}, {1060, 520}, {860, 500}, {720, 580}, {580, 500},
  {460, 560}, {420, 700}, {520, 800}, {760, 820}, {920, 900},
  {1120, 880}, {1230, 980}, {1160, 1120}, {1000, 1180}, {850, 1100},
  {700, 1180}, {550, 1100}, {400, 1180}, {250, 1100}, {170, 940},
  {150, 780}, {150, 540}, {170, 360},
};
static const PropRule FEST_PROPS[] = {
  {PROP_STAND, 7, 2, 1, 26, 4},
  {PROP_TENT, 11, 6, -1, 28, 14},
  {PROP_FLARE, 9, 4, -1, 8, 4},
  {PROP_CONE, 3, 1, 0, 2, 2},
  {PROP_KIOSK, 23, 15, 1, 60, 20},
};
static const ZoneDef FEST_ZONES[] = {{298, 437, {500, 800, 1200}}, {552, 605, {180, 280, 420}}, {672, 810, {500, 820, 1200}}};
static const ClipDef FEST_CLIPS[] = {{185}, {315}, {360}, {415}, {575}, {650}, {690}, {760}};

#define N(a) (uint8_t)(sizeof(a) / sizeof(a[0]))
const TrackDef TRACKS[] = {
  {"sol", "Por do Sol", SUNSET_CTRL, N(SUNSET_CTRL), 30, 5, 58, 8, &THEMES[0], nullptr, 0,
   SUNSET_ZONES, N(SUNSET_ZONES), SUNSET_CLIPS, N(SUNSET_CLIPS), "horizonteroxo", {6000, 12000, 18000},
   nullptr, nullptr, nullptr, 0, false, 0, 0, false, 2},
  {"orla", "Orla", ORLA_CTRL, N(ORLA_CTRL), 32, 5, 62, 0, &THEMES[1], ORLA_PROPS, N(ORLA_PROPS),
   ORLA_ZONES, N(ORLA_ZONES), ORLA_CLIPS, N(ORLA_CLIPS), "orlaproibida", {12000, 25000, 38000},
   nullptr, nullptr, nullptr, 0, false, 0, 0, false, 2},
  {"porto", "Porto", PORTO_CTRL, N(PORTO_CTRL), 34, 5, 66, 10, &THEMES[2], PORTO_PROPS, N(PORTO_PROPS),
   PORTO_ZONES, N(PORTO_ZONES), PORTO_CLIPS, N(PORTO_CLIPS), "conteiner808", {6000, 12000, 19000},
   nullptr, nullptr, nullptr, 0, false, 0, 0, false, 2, PORTO_BRANCH, N(PORTO_BRANCH), nullptr, 0, 0, false,
   PORTO_LIVE, N(PORTO_LIVE)},
  {"neon", "Grade Neon", NEON_CTRL, N(NEON_CTRL), 28, 4, 56, 0, &THEMES[3], NEON_PROPS, N(NEON_PROPS),
   NEON_ZONES, N(NEON_ZONES), NEON_CLIPS, N(NEON_CLIPS), "horizonteroxo", {7000, 14000, 22000}},
  {"zigue", "Zigue-Zague", ZIGUE_CTRL, N(ZIGUE_CTRL), 30, 4, 50, 0, &THEMES[4], ZIGUE_PROPS, N(ZIGUE_PROPS),
   ZIGUE_ZONES, N(ZIGUE_ZONES), ZIGUE_CLIPS, N(ZIGUE_CLIPS), "valetaturbo", {5000, 10000, 15000},
   ZIGUE_H, ZIGUE_W, nullptr, 0, false, 40, 62},
  {"kiri", "Monte Kiri", KIRI_CTRL, N(KIRI_CTRL), 28, 5, 48, 0, &THEMES[5], KIRI_PROPS, N(KIRI_PROPS),
   KIRI_ZONES, N(KIRI_ZONES), nullptr, 0, "descidadekiri", {4500, 9000, 14000},
   KIRI_H, KIRI_W, KIRI_HAIR, N(KIRI_HAIR), true},
  {"garagem", "Garagem Espiral", GARAGEM_CTRL, N(GARAGEM_CTRL), 24, 3, 40, 6, &THEMES[6], GARAGEM_PROPS, N(GARAGEM_PROPS),
   GARAGEM_ZONES, N(GARAGEM_ZONES), GARAGEM_CLIPS, N(GARAGEM_CLIPS), "neonnachuva", {6000, 12500, 19000},
   GARAGEM_H, GARAGEM_W, nullptr, 0, false},
  {"festival", "Festival", FEST_CTRL, N(FEST_CTRL), 30, 5, 58, 0, &THEMES[7], FEST_PROPS, N(FEST_PROPS),
   FEST_ZONES, N(FEST_ZONES), FEST_CLIPS, N(FEST_CLIPS), "orlaproibida", {8000, 16000, 24000},
   nullptr, nullptr, nullptr, 0, false, 0, 0, true},
  {"centro", "Centro", CENTRO_CTRL, N(CENTRO_CTRL), 30, 4, 52, 0, &THEMES[8], CENTRO_PROPS, N(CENTRO_PROPS),
   nullptr, 0, CENTRO_CLIPS, N(CENTRO_CLIPS), "conteiner808", {6000, 12000, 18000},
   nullptr, nullptr, nullptr, 0, false, 0, 0, false, 2, CENTRO_BRANCH, N(CENTRO_BRANCH), CENTRO_LIGHTS, N(CENTRO_LIGHTS), 715, false,
   CENTRO_LIVE, N(CENTRO_LIVE)},
  {"elevado", "Elevado", ELEV_CTRL, N(ELEV_CTRL), 24, 3, 34, 6, &THEMES[9], ELEV_PROPS, N(ELEV_PROPS),
   nullptr, 0, ELEV_CLIPS, N(ELEV_CLIPS), "horizonteroxo", {6000, 12000, 18000},
   ELEV_H, ELEV_W, nullptr, 0, false, 0, 0, false, 0, nullptr, 0, nullptr, 0, 0, true},
  {"cneon", "Cidade Neon", CNEON_CTRL, N(CNEON_CTRL), 26, 3, 36, 0, &THEMES[10], CNEON_PROPS, N(CNEON_PROPS),
   nullptr, 0, CNEON_CLIPS, N(CNEON_CLIPS), "neonnachuva", {6000, 12000, 18000},
   nullptr, nullptr, nullptr, 0, false, 0, 0, false, 0, nullptr, 0, nullptr, 0, 0, false, CNEON_LIVE, N(CNEON_LIVE)},
};
const int NUM_TRACKS = sizeof(TRACKS) / sizeof(TRACKS[0]);

// Two ways to play:
// - Drift: the maps made only of curves; whoever scores more wins. Alone, the
//   ghost of the best run drives along and the map gives stars; with rivals
//   (1 to 5), they drift too and are judged by the same points.
// - Corrida: the maps with straights (room for the nitro); whoever crosses the
//   line first wins.
// Monte Kiri is in both: the touge is a drift road and a race road.
const ModeDef MODES[] = {
  {"da", "Drift", 3, true, RANK_SCORE, true, true, 0, false, "orla neon garagem kiri festival cneon"},
  {"corrida", "Corrida", 3, true, RANK_SCORE, false, false, 5, true, "sol porto zigue kiri elevado"},
  // duels (Parte 11): one rival, two heats with the roles swapped
  {"tandem", "Tandem", 1, true, RANK_SCORE, false, false, 1, false, "orla neon garagem kiri festival", 1},
  {"touge", "Touge", 1, true, RANK_SCORE, false, false, 1, false, "kiri zigue", 2},
  // M10: pressure, a road duel: whoever stays behind loses the bar
  {"pressao", "Pressao", 1, true, RANK_SCORE, false, false, 1, false, "sol porto zigue kiri elevado", 3},
  // Mp4: the city with its traffic, alone: grazes score, touches cost
  {"rush", "Hora do Rush", 2, true, RANK_SCORE, false, false, 0, false, "orla porto sol centro", 0, 2},
  // Mp6: from A to B across the Centro, against 3 rivals, in light traffic
  {"sprint", "Sprint A-B", 1, true, RANK_SCORE, false, false, 3, true, "centro", 0, 1, true},
};
const int NUM_MODES = sizeof(MODES) / sizeof(MODES[0]);

bool modeHasTrack(int mode, int track) {
  if (mode < 0 || mode >= NUM_MODES || track < 0 || track >= NUM_TRACKS) return false;
  const char* m = MODES[mode].maps;
  if (!m) return true;
  const char* id = TRACKS[track].id;
  size_t l = strlen(id);
  for (const char* p = m; *p;) {
    while (*p == ' ') p++;
    const char* e = p;
    while (*e && *e != ' ') e++;
    if ((size_t)(e - p) == l && strncmp(p, id, l) == 0) return true;
    p = e;
  }
  return false;
}

int firstTrackOf(int mode) {
  for (int t = 0; t < NUM_TRACKS; t++)
    if (modeHasTrack(mode, t)) return t;
  return 0;
}
