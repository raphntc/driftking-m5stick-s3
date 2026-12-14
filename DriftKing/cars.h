// DriftKing - car models as data (CARROS.md, K1..K5).
//
// Every car is a loft of cross-sections (nose -> tail) plus a few parts
// (lights, wing, flares, kit, wheels). The same generator (carmesh.cpp)
// builds all of them, so adding a car means adding a sheet in cars.cpp, not
// code.
#pragma once
#include <stdint.h>

// One cross-section of the body (mesh units, car ~4.2 long, x forward).
//  w  = half width at the shoulder   ys = shoulder height
//  yr = roof/top height              wr = half width of the top
//  yb = bottom height
struct CarSection { float x, w, ys, yr, wr, yb; };

enum LightStyle : uint8_t { L_FIXED = 0, L_POPUP, L_ROUND2, L_BAR };   // headlights
enum TailStyle : uint8_t { T_STRIP = 0, T_ROUND2, T_VBARS, T_FULL };   // taillights
enum WingStyle : uint8_t { W_NONE = 0, W_GT, W_HOOP };                 // ducktail = section data
enum RimStyle : uint8_t { RIM_SPOKE5 = 0, RIM_MESH, RIM_DISC };
enum KitBits : uint8_t { KIT_SPLITTER = 1, KIT_SKIRTS = 2, KIT_DIFFUSER = 4, KIT_4DOORS = 8 };
// where the second colour of the paint goes (CARROS.md 5)
enum PaintPattern : uint8_t { PT_SIDE = 0, PT_TWOTONE, PT_HOODROOF, PT_RACING, PT_FRONT, PT_DOOR, PT_COUNT };
enum CarClass : uint8_t { CLS_D = 0, CLS_C, CLS_B, CLS_A, CLS_S };

// How the car drives (K5). 1.0 = the reference car of the physics tuning.
struct CarSpec {
  float power;   // acceleration
  float vmax;    // top speed
  float grip;    // rear grip
  float steer;   // steering (yaw rate asked by full lock)
  float drift;   // ease of breaking the rear loose (over-steer, wheelspin)
  float mass;    // for car-to-car hits
  uint8_t cls;   // CarClass
};

struct CarModel {
  const char* id;
  const char* name;
  CarSection sec[10];
  uint8_t nsec;
  uint8_t glassA, glassB;   // sections between windshield and rear glass
  uint8_t vinylA, vinylB;   // sections that carry the side vinyl stripe
  float noseY, tailY;       // height of the nose / tail cap centre
  // wheels
  float axleF, axleR;       // front / rear axle x
  float wheelZ;             // half track
  float wheelR, rimR, wheelHW;
  // lights: y bottom, y top, z outer/inner at the bottom, z inner/outer at the top
  float head[6];
  float tail[6];
  // rear wing: x0, x1, y0, y1, half span; stands: x0, x1, y0 (deck), z
  float wingBox[5];
  float wingStand[4];
  uint8_t lights, tails, wing, rim;  // LightStyle, TailStyle, WingStyle, RimStyle
  uint8_t kit;                       // KitBits
  float flare;                       // fender flares (0 = none), how far they stick out
  float camber;                      // front camber (rad, top of the wheel inwards)
  // signature paint
  uint8_t body[3], vinyl[3], rimCol[3];
  uint8_t pattern;                   // PaintPattern
  CarSpec spec;
};

extern const CarModel CAR_MODELS[];
extern const int NUM_CAR_MODELS;
extern const char* const CLASS_NAMES[5];  // "D".."S"
