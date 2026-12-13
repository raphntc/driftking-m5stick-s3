// DriftKing - car models as data (CARROS.md, K1).
//
// Every car is a loft of cross-sections (nose -> tail) plus a few parts
// (lights, wing, wheels). The same generator in render3d.cpp builds all of
// them, so adding a car means adding a sheet here, not code.
#pragma once
#include <stdint.h>

// One cross-section of the body (mesh units, car ~4.2 long, x forward).
//  w  = half width at the shoulder   ys = shoulder height
//  yr = roof/top height              wr = half width of the top
//  yb = bottom height
struct CarSection { float x, w, ys, yr, wr, yb; };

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
  // rear wing: 0 = none. x0, x1, y0, y1, half span; stands: x0, x1, y0, z
  uint8_t wing;
  float wingBox[5];
  float wingStand[4];
  // default paint
  uint8_t body[3], vinyl[3];
};

extern const CarModel CAR_MODELS[];
extern const int NUM_CAR_MODELS;
