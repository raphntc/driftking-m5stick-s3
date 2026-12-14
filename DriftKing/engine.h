// DriftKing - engine sound (ROADMAP Fase 7, TRILHA.md, Parte 14).
//
// A small synthesizer state that turns the car (rpm, gear, throttle, drift
// angle) into what the speaker should play this frame: the engine note, the
// tyre squeal and the exhaust pops when the throttle is lifted at high rpm.
// It has no hardware code, so the PC simulator tests it; the app sends the
// result to the M5Stick speaker, and the phone has its own engine (Ct8).
#pragma once
#include <stdint.h>

struct EngineIn {
  int rpm = 900, gear = 0;   // from Game::hudGauges
  float throttle = 0;        // 0..1
  float slipDeg = 0;         // drift angle (abs, degrees)
  float speed = 0;           // px/s
  bool drifting = false, onRoad = true, boost = false;
  bool running = true;       // false: title / menus (the engine is quiet)
};

struct EngineOut {
  float engHz = 0;        // engine note
  uint8_t engVol = 0;     // 0..255
  float tyreHz = 0;       // tyre squeal
  uint8_t tyreVol = 0;
  float popHz = 0;        // an exhaust pop starts this frame (0 = none)
  uint16_t popMs = 0;
  bool shift = false;     // a gear went up this frame
};

class EngineSound {
 public:
  void reset();
  EngineOut step(const EngineIn& in, float dt);
  static float noteOf(float rpm);  // rpm -> engine note (Hz)
  int shifts = 0, pops = 0;        // counters (tests)
  float rpmSmooth() const { return rpmS; }

 private:
  float rpmS = 900, lastThr = 0, shiftT = 0, popGap = 0;
  int lastGear = 0, popsLeft = 0;
  uint32_t rng = 12345;
  float rnd();
};

// one period of the engine waveform (8-bit unsigned): a saw plus a pulse plus
// a third harmonic, a growl that the small speaker can play
extern const uint8_t ENGINE_WAVE[32];
// white noise for the exhaust pops
extern const uint8_t POP_WAVE[64];
