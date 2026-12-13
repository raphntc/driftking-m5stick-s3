// DriftKing - car model sheets (see cars.h and docs/CARROS.md).
#include "cars.h"

const CarModel CAR_MODELS[] = {
  {
    "proto", "Prototipo DK",
    {
      {2.15f, 0.70f, 0.42f, 0.45f, 0.46f, 0.28f},   // nose
      {1.90f, 0.86f, 0.55f, 0.58f, 0.62f, 0.25f},
      {1.20f, 0.90f, 0.62f, 0.65f, 0.66f, 0.24f},   // front axle
      {0.55f, 0.90f, 0.66f, 0.69f, 0.66f, 0.24f},   // windshield base
      {0.00f, 0.88f, 0.68f, 1.08f, 0.56f, 0.24f},   // roof front
      {-0.85f, 0.88f, 0.70f, 1.06f, 0.58f, 0.24f},  // roof rear
      {-1.45f, 0.90f, 0.72f, 0.77f, 0.66f, 0.25f},  // rear deck
      {-2.00f, 0.84f, 0.70f, 0.73f, 0.62f, 0.30f},  // tail
    },
    8,
    3, 5,
    1, 6,
    0.36f, 0.50f,
    1.30f, -1.30f, 0.84f, 0.34f, 0.23f, 0.12f,
    {0.36f, 0.43f, 0.62f, 0.36f, 0.38f, 0.60f},
    {0.55f, 0.65f, 0.74f, 0.30f, 0.30f, 0.72f},
    1,
    {-1.98f, -1.66f, 0.97f, 1.02f, 0.88f},
    {-1.86f, -1.76f, 0.72f, 0.45f},
    {255, 104, 10}, {10, 210, 255},
  },
};
const int NUM_CAR_MODELS = sizeof(CAR_MODELS) / sizeof(CAR_MODELS[0]);
