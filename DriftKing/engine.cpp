// DriftKing - engine sound (see engine.h).
#include "engine.h"

const uint8_t ENGINE_WAVE[32] = {218, 222, 224, 222, 214, 203, 191, 181, 175, 174, 107, 113, 117, 118, 113, 104,
                                 93,  81,  72,  67,  68,  72,  78,  81,  80,  74,  64,  52,  41,  33,  31,  33};
const uint8_t POP_WAVE[64] = {
    128, 201, 64,  233, 17,  180, 92,  250, 6,   143, 71,  222, 35,  190, 110, 9,   245, 60,  166, 30,  211,
    88,  140, 3,   255, 52,  176, 120, 14,  230, 77,  160, 40,  198, 99,  21,  240, 66,  150, 11,  219, 85,
    170, 27,  205, 115, 48,  236, 58,  133, 1,   248, 95,  184, 24,  214, 72,  156, 37,  226, 104, 12,  193, 128};

void EngineSound::reset() {
  rpmS = 900;
  lastThr = shiftT = popGap = 0;
  lastGear = popsLeft = 0;
  shifts = pops = 0;
  rng = 12345;
}

float EngineSound::rnd() {
  rng = rng * 1664525u + 1013904223u;
  return (rng >> 8) * (1.0f / 16777216.0f);
}

// 900 rpm (idle) = 110 Hz, 8400 rpm (the limiter) = 620 Hz: a range the
// small speaker plays well (a real engine's note would be too low for it)
float EngineSound::noteOf(float rpm) {
  float x = (rpm - 900) / 7500.0f;
  if (x < 0) x = 0;
  if (x > 1.1f) x = 1.1f;
  return 110 + x * 510;
}

EngineOut EngineSound::step(const EngineIn& in, float dt) {
  EngineOut o;
  // the needle follows the rpm quickly, a little slower going down
  float k = (in.rpm > rpmS ? 14.0f : 8.0f) * dt;
  if (k > 1) k = 1;
  rpmS += (in.rpm - rpmS) * k;
  // gear change: a short dip of the note and the volume
  if (in.gear > lastGear && lastGear > 0 && in.running) {
    shiftT = 0.12f;
    shifts++;
    o.shift = true;
  }
  lastGear = in.gear;
  if (shiftT > 0) shiftT -= dt;
  float dip = shiftT > 0 ? 0.45f : 1.0f;

  o.engHz = noteOf(rpmS) * (in.boost ? 1.05f : 1.0f) * (shiftT > 0 ? 0.92f : 1.0f);
  float vol = in.running ? 60 + in.throttle * 120 + (in.boost ? 35 : 0) : 30;
  vol *= dip;
  o.engVol = (uint8_t)(vol > 255 ? 255 : vol);

  // tyre squeal: by the drift angle and the speed, never on grass or dirt
  if (in.running && in.drifting && in.onRoad && in.speed > 40) {
    float a = (in.slipDeg - 8) * 5.0f;
    if (a < 0) a = 0;
    float sp = in.speed / 120.0f;
    if (sp > 1) sp = 1;
    a *= sp;
    o.tyreVol = (uint8_t)(a > 200 ? 200 : a);
    o.tyreHz = 1450 + in.slipDeg * 9 + (rnd() - 0.5f) * 260;
  }

  // exhaust pops: lifting the throttle at high rpm gives 2 to 4 pops
  // (lastThr holds the throttle of the last ~0.3 s, so a quick lift counts)
  if (in.running && lastThr > 0.6f && in.throttle < 0.15f && rpmS > 4500 && popsLeft == 0) {
    popsLeft = 2 + (int)(rnd() * 3);
    popGap = 0.03f;
    lastThr = 0;
  }
  lastThr = in.throttle > lastThr - dt * 3 ? in.throttle : lastThr - dt * 3;
  if (popsLeft > 0) {
    popGap -= dt;
    if (popGap <= 0) {
      o.popHz = 70 + rnd() * 70;
      o.popMs = 22 + (uint16_t)(rnd() * 18);
      popsLeft--;
      pops++;
      popGap = 0.06f + rnd() * 0.07f;
    }
    if (in.throttle > 0.5f) popsLeft = 0;  // back on the throttle
  }
  return o;
}
