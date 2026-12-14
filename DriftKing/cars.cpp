// DriftKing - car model sheets (see cars.h and docs/CARROS.md).
//
// All cars are original: each one follows an archetype of drift car (body
// type, proportions, era), with no brand, badge or copied model.
// Section: {x, w, ys, yr, wr, yb}. glassA..glassB: windshield base .. roof rear.
#include "cars.h"

const char* const CLASS_NAMES[5] = {"D", "C", "B", "A", "S"};

#define NOWING {0, 0, 0, 0, 0}, {0, 0, 0, 0}

const CarModel CAR_MODELS[] = {
  // 0 - the original car (kept first: saves point at it)
  {"proto", "Prototipo DK",
   {{2.15f, .70f, .42f, .45f, .46f, .28f}, {1.90f, .86f, .55f, .58f, .62f, .25f}, {1.20f, .90f, .62f, .65f, .66f, .24f},
    {0.55f, .90f, .66f, .69f, .66f, .24f}, {0.00f, .88f, .68f, 1.08f, .56f, .24f}, {-0.85f, .88f, .70f, 1.06f, .58f, .24f},
    {-1.45f, .90f, .72f, .77f, .66f, .25f}, {-2.00f, .84f, .70f, .73f, .62f, .30f}},
   8, 3, 5, 1, 6, .36f, .50f,
   1.30f, -1.30f, .84f, .34f, .23f, .12f,
   {.36f, .43f, .62f, .36f, .38f, .60f}, {.55f, .65f, .74f, .30f, .30f, .72f},
   {-1.98f, -1.66f, .97f, 1.02f, .88f}, {-1.86f, -1.76f, .72f, .45f},
   L_FIXED, T_STRIP, W_GT, RIM_SPOKE5, 0, 0, .05f,
   {255, 104, 10}, {10, 210, 255}, {205, 210, 222}, PT_SIDE,
   {1.00f, 1.00f, 1.00f, 1.00f, 1.00f, 1.00f, CLS_C}},

  // 1 - Pardal R: light 80s hatch, boxy, long roof, pop-ups
  {"pardal", "Pardal R",
   {{1.95f, .74f, .50f, .53f, .58f, .30f}, {1.75f, .84f, .58f, .62f, .70f, .27f}, {1.10f, .86f, .64f, .68f, .72f, .26f},
    {0.80f, .86f, .66f, .70f, .72f, .26f}, {0.25f, .85f, .70f, 1.16f, .68f, .26f}, {-1.55f, .85f, .72f, 1.14f, .68f, .26f},
    {-1.95f, .82f, .70f, .74f, .66f, .32f}},
   7, 3, 5, 1, 5, .40f, .51f,
   1.15f, -1.15f, .78f, .31f, .21f, .11f,
   {.38f, .46f, .64f, .36f, .38f, .62f}, {.50f, .62f, .76f, .30f, .30f, .74f},
   NOWING,
   L_POPUP, T_STRIP, W_NONE, RIM_MESH, 0, 0, .06f,
   {236, 236, 228}, {26, 26, 32}, {214, 170, 60}, PT_TWOTONE,
   {0.80f, 0.86f, 1.05f, 1.10f, 0.95f, 0.85f, CLS_D}},

  // 2 - Lince S: 90s compact notchback, long hood, ducktail
  {"lince", "Lince S",
   {{2.15f, .74f, .44f, .47f, .50f, .27f}, {1.90f, .86f, .55f, .58f, .64f, .24f}, {1.10f, .88f, .62f, .65f, .68f, .23f},
    {0.65f, .88f, .65f, .68f, .68f, .23f}, {0.10f, .87f, .68f, 1.06f, .60f, .23f}, {-0.80f, .87f, .70f, 1.04f, .60f, .23f},
    {-1.40f, .88f, .72f, .76f, .68f, .24f}, {-2.15f, .84f, .72f, .84f, .64f, .30f}},
   8, 3, 5, 1, 6, .36f, .51f,
   1.30f, -1.20f, .80f, .32f, .22f, .12f,
   {.40f, .45f, .66f, .34f, .36f, .64f}, {.55f, .66f, .76f, .28f, .28f, .74f},
   NOWING,
   L_FIXED, T_STRIP, W_NONE, RIM_SPOKE5, KIT_SKIRTS, 0, .06f,
   {214, 28, 40}, {245, 245, 245}, {200, 204, 214}, PT_SIDE,
   {0.85f, 0.90f, 1.00f, 1.00f, 1.05f, 0.95f, CLS_D}},

  // 3 - Kitsune G: modern compact coupe, low, short falling roof
  {"kitsune", "Kitsune G",
   {{2.10f, .76f, .40f, .44f, .48f, .24f}, {1.85f, .88f, .54f, .58f, .62f, .22f}, {1.10f, .90f, .62f, .66f, .66f, .22f},
    {0.55f, .90f, .66f, .69f, .66f, .22f}, {0.00f, .88f, .68f, 1.02f, .56f, .22f}, {-0.90f, .89f, .70f, .98f, .58f, .22f},
    {-1.55f, .91f, .73f, .80f, .66f, .23f}, {-2.10f, .86f, .70f, .76f, .62f, .28f}},
   8, 3, 5, 1, 6, .32f, .49f,
   1.30f, -1.20f, .82f, .33f, .23f, .12f,
   {.42f, .50f, .70f, .40f, .46f, .68f}, {.56f, .64f, .78f, .40f, .46f, .76f},
   NOWING,
   L_FIXED, T_STRIP, W_NONE, RIM_SPOKE5, KIT_SPLITTER | KIT_DIFFUSER, 0, .08f,
   {44, 48, 58}, {255, 214, 0}, {255, 214, 0}, PT_HOODROOF,
   {0.90f, 0.92f, 1.05f, 1.05f, 0.90f, 0.90f, CLS_D}},

  // 4 - Daimyo X: long four-door luxury sedan, discreet wing
  {"daimyo", "Daimyo X",
   {{2.40f, .76f, .46f, .50f, .52f, .28f}, {2.15f, .86f, .58f, .62f, .66f, .25f}, {1.30f, .88f, .64f, .68f, .68f, .24f},
    {0.85f, .88f, .67f, .70f, .68f, .24f}, {0.30f, .87f, .70f, 1.12f, .64f, .24f}, {-1.10f, .87f, .72f, 1.10f, .64f, .24f},
    {-1.75f, .88f, .74f, .80f, .68f, .25f}, {-2.40f, .84f, .72f, .78f, .64f, .30f}},
   8, 3, 5, 1, 6, .37f, .51f,
   1.50f, -1.30f, .80f, .33f, .23f, .12f,
   {.42f, .50f, .74f, .30f, .32f, .72f}, {.56f, .68f, .78f, .20f, .20f, .76f},
   {-2.38f, -2.10f, .84f, .88f, .78f}, {-2.28f, -2.20f, .78f, .50f},
   L_FIXED, T_STRIP, W_GT, RIM_SPOKE5, KIT_4DOORS, 0, .05f,
   {22, 22, 28}, {200, 160, 60}, {200, 160, 60}, PT_SIDE,
   {1.00f, 1.00f, 0.95f, 0.90f, 1.00f, 1.25f, CLS_C}},

  // 5 - Lince SX: same chassis, fastback roof, pop-ups, small flares
  {"lincesx", "Lince SX",
   {{2.15f, .74f, .42f, .45f, .50f, .27f}, {1.90f, .86f, .54f, .57f, .64f, .24f}, {1.10f, .88f, .62f, .65f, .68f, .23f},
    {0.65f, .88f, .65f, .68f, .68f, .23f}, {0.10f, .87f, .68f, 1.04f, .60f, .23f}, {-0.70f, .87f, .70f, 1.00f, .60f, .23f},
    {-1.80f, .88f, .72f, .82f, .66f, .24f}, {-2.25f, .84f, .72f, .78f, .64f, .30f}},
   8, 3, 5, 1, 6, .35f, .51f,
   1.30f, -1.25f, .82f, .32f, .22f, .12f,
   {.38f, .44f, .64f, .36f, .38f, .62f}, {.56f, .66f, .76f, 0, 0, .74f},
   NOWING,
   L_POPUP, T_FULL, W_NONE, RIM_SPOKE5, 0, .05f, .08f,
   {0, 150, 140}, {245, 245, 245}, {245, 245, 245}, PT_TWOTONE,
   {1.00f, 1.00f, 1.00f, 1.05f, 1.05f, 1.00f, CLS_C}},

  // 6 - Toro E3: European three-box coupe, round twin lights, high tail
  {"toro", "Toro E3",
   {{2.20f, .74f, .48f, .52f, .56f, .28f}, {2.00f, .84f, .58f, .62f, .68f, .25f}, {1.20f, .86f, .64f, .68f, .70f, .24f},
    {0.75f, .86f, .67f, .70f, .70f, .24f}, {0.20f, .85f, .70f, 1.10f, .66f, .24f}, {-0.90f, .85f, .72f, 1.08f, .66f, .24f},
    {-1.55f, .86f, .76f, .82f, .70f, .25f}, {-2.20f, .84f, .76f, .82f, .68f, .32f}},
   8, 3, 5, 1, 6, .38f, .54f,
   1.40f, -1.30f, .78f, .33f, .23f, .12f,
   {.40f, .50f, .70f, .34f, .34f, .70f}, {.60f, .72f, .78f, .32f, .32f, .76f},
   NOWING,
   L_ROUND2, T_STRIP, W_NONE, RIM_MESH, KIT_SPLITTER, 0, .07f,
   {236, 236, 236}, {20, 90, 210}, {190, 194, 204}, PT_DOOR,
   {1.10f, 1.06f, 1.08f, 1.00f, 0.95f, 1.05f, CLS_B}},

  // 7 - Kumo R: square 90s GT, wide and heavy, round tails, GT wing
  {"kumo", "Kumo R",
   {{2.25f, .78f, .46f, .50f, .54f, .27f}, {2.00f, .88f, .58f, .62f, .70f, .24f}, {1.20f, .90f, .64f, .68f, .72f, .23f},
    {0.55f, .90f, .67f, .70f, .72f, .23f}, {0.00f, .89f, .70f, 1.08f, .64f, .23f}, {-1.00f, .89f, .72f, 1.06f, .64f, .23f},
    {-1.60f, .90f, .74f, .79f, .72f, .24f}, {-2.25f, .88f, .74f, .78f, .70f, .30f}},
   8, 3, 5, 1, 6, .37f, .52f,
   1.35f, -1.25f, .84f, .34f, .23f, .13f,
   {.40f, .48f, .72f, .38f, .40f, .70f}, {.52f, .66f, .76f, .36f, .36f, .76f},
   {-2.22f, -1.90f, 1.00f, 1.05f, .86f}, {-2.10f, -2.00f, .78f, .48f},
   L_FIXED, T_ROUND2, W_GT, RIM_SPOKE5, KIT_SPLITTER | KIT_SKIRTS, .07f, .09f,
   {30, 64, 150}, {240, 240, 240}, {190, 140, 60}, PT_SIDE,
   {1.15f, 1.08f, 1.10f, 0.95f, 0.95f, 1.15f, CLS_B}},

  // 8 - Raijin 7: very low curvy rotary coupe, double-bubble roof, low hoop wing
  {"raijin", "Raijin 7",
   {{2.15f, .70f, .38f, .41f, .46f, .24f}, {1.90f, .86f, .50f, .54f, .64f, .22f},
    {0.90f, .90f, .62f, .66f, .70f, .21f}, {0.45f, .88f, .64f, .67f, .68f, .21f}, {-0.10f, .84f, .66f, .98f, .56f, .21f},
    {-1.20f, .86f, .68f, .95f, .58f, .21f}, {-1.60f, .90f, .70f, .74f, .70f, .22f}, {-1.95f, .88f, .68f, .72f, .66f, .24f},
    {-2.15f, .80f, .64f, .68f, .58f, .28f}},
   9, 3, 5, 1, 7, .31f, .46f,
   1.25f, -1.15f, .82f, .32f, .22f, .12f,
   {.32f, .38f, .62f, .36f, .38f, .60f}, {.48f, .58f, .74f, .38f, .38f, .72f},
   {-2.12f, -1.86f, .86f, .92f, .80f}, {-2.00f, -1.95f, .70f, 0},
   L_POPUP, T_ROUND2, W_HOOP, RIM_SPOKE5, KIT_SPLITTER | KIT_DIFFUSER, 0, .10f,
   {250, 190, 10}, {24, 24, 28}, {60, 62, 70}, PT_FRONT,
   {1.20f, 1.12f, 1.12f, 1.10f, 1.05f, 0.95f, CLS_A}},

  // 9 - Orca 4: rounded 90s GT, high wide tail, tall hoop wing
  {"orca", "Orca 4",
   {{2.25f, .74f, .42f, .46f, .50f, .25f}, {2.00f, .88f, .54f, .58f, .66f, .22f}, {1.40f, .93f, .62f, .66f, .72f, .21f},
    {0.70f, .93f, .66f, .69f, .72f, .21f}, {0.00f, .90f, .69f, 1.04f, .60f, .21f}, {-1.20f, .92f, .72f, 1.00f, .62f, .21f},
    {-1.70f, .95f, .76f, .80f, .74f, .22f}, {-2.25f, .90f, .76f, .80f, .70f, .30f}},
   8, 3, 5, 1, 6, .34f, .53f,
   1.35f, -1.30f, .86f, .34f, .24f, .13f,
   {.40f, .48f, .74f, .40f, .44f, .72f}, {.56f, .70f, .80f, .36f, .36f, .80f},
   {-2.20f, -1.92f, 1.12f, 1.18f, .86f}, {-2.10f, -2.00f, .78f, 0},
   L_FIXED, T_ROUND2, W_HOOP, RIM_DISC, KIT_SKIRTS | KIT_DIFFUSER, 0, .08f,
   {236, 236, 236}, {226, 34, 60}, {44, 44, 50}, PT_SIDE,
   {1.25f, 1.15f, 1.08f, 0.95f, 1.00f, 1.15f, CLS_A}},

  // 10 - Bisao GT: muscle fastback, very long hood, vertical-bar tails
  {"bisao", "Bisao GT",
   {{2.40f, .86f, .50f, .54f, .60f, .28f}, {2.15f, .96f, .60f, .64f, .76f, .25f}, {1.30f, .98f, .66f, .70f, .80f, .24f},
    {0.10f, .98f, .70f, .73f, .78f, .24f}, {-0.40f, .96f, .72f, 1.06f, .66f, .24f}, {-1.10f, .96f, .74f, 1.03f, .68f, .24f},
    {-2.00f, .98f, .76f, .84f, .76f, .25f}, {-2.40f, .94f, .76f, .82f, .74f, .32f}},
   8, 3, 5, 1, 6, .39f, .54f,
   1.55f, -1.25f, .90f, .36f, .25f, .14f,
   {.42f, .52f, .86f, .50f, .52f, .84f}, {.56f, .70f, .82f, .30f, 0, 0},
   NOWING,
   L_FIXED, T_VBARS, W_NONE, RIM_SPOKE5, KIT_SPLITTER | KIT_DIFFUSER, 0, .07f,
   {200, 20, 30}, {245, 245, 245}, {36, 36, 42}, PT_RACING,
   {1.40f, 1.20f, 1.05f, 0.90f, 1.15f, 1.30f, CLS_S}},

  // 11 - Fera V8: the widest and lowest, long hood, cab set back, wide flares
  {"fera", "Fera V8",
   {{2.30f, .86f, .40f, .44f, .60f, .24f}, {2.05f, 1.00f, .52f, .56f, .78f, .21f}, {1.20f, 1.04f, .60f, .64f, .84f, .20f},
    {0.00f, 1.04f, .64f, .67f, .80f, .20f}, {-0.50f, 1.00f, .66f, .96f, .62f, .20f}, {-1.60f, 1.02f, .70f, .94f, .64f, .20f},
    {-1.90f, 1.05f, .72f, .76f, .84f, .21f}, {-2.30f, 1.00f, .70f, .74f, .80f, .26f}},
   8, 3, 5, 1, 6, .32f, .48f,
   1.40f, -1.30f, .94f, .36f, .26f, .15f,
   {.40f, .46f, .84f, 0, 0, .82f}, {.54f, .62f, .86f, 0, 0, .84f},
   {-2.26f, -1.92f, 1.10f, 1.15f, .94f}, {-2.14f, -2.04f, .74f, .56f},
   L_BAR, T_FULL, W_GT, RIM_SPOKE5, KIT_SPLITTER | KIT_SKIRTS | KIT_DIFFUSER, .08f, .11f,
   {92, 28, 150}, {235, 185, 40}, {235, 185, 40}, PT_SIDE,
   {1.45f, 1.24f, 1.15f, 1.00f, 1.05f, 1.25f, CLS_S}},
};
const int NUM_CAR_MODELS = sizeof(CAR_MODELS) / sizeof(CAR_MODELS[0]);
