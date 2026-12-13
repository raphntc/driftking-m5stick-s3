#include "chip.h"
#include <math.h>

// note names (MIDI): C4 = 60, A4 = 69
enum : uint8_t {
  R = 0,
  A2 = 45, B2 = 47, C3 = 48, D3 = 50, E3 = 52, F2 = 41, G2 = 43, F3 = 53, G3 = 55, A3 = 57,
  B3 = 59, C4 = 60, D4 = 62, E4 = 64, F4 = 65, G4 = 67, A4 = 69, B4 = 71,
  C5 = 72, D5 = 74, E5 = 76, F5 = 77, G5 = 79, A5 = 81, B5 = 83, C6 = 84, D6 = 86, E6 = 88, G6 = 91
};

// "Horizonte Roxo" (chiptune reduction), original: Am - F - C - G, 112 bpm
static const ChipNote ATTRACT_MEL[] = {
    {A4, 4}, {C5, 2}, {E5, 2}, {D5, 4}, {C5, 4},   // Am
    {A4, 4}, {F4, 2}, {A4, 2}, {C5, 6}, {R, 2},    // F
    {G4, 4}, {C5, 2}, {E5, 2}, {G5, 4}, {E5, 4},   // C
    {D5, 4}, {B4, 2}, {D5, 2}, {G4, 8},            // G
    {E5, 2}, {E5, 2}, {D5, 2}, {C5, 2}, {A4, 4}, {E5, 4},  // Am
    {F5, 4}, {E5, 2}, {D5, 2}, {C5, 4}, {A4, 4},   // F
    {G4, 2}, {A4, 2}, {C5, 4}, {E5, 4}, {D5, 4},   // C
    {B4, 4}, {D5, 4}, {E5, 8},                     // G
    {R, 16}, {R, 16},                              // breath before the loop
};
#define BASS_BAR(n) {n, 2}, {(uint8_t)(n + 12), 2}, {n, 2}, {(uint8_t)(n + 12), 2}, {n, 2}, {(uint8_t)(n + 12), 2}, {n, 2}, {(uint8_t)(n + 12), 2}
static const ChipNote ATTRACT_BASS[] = {
    BASS_BAR(A2), BASS_BAR(F2), BASS_BAR(C3), BASS_BAR(G2),
    BASS_BAR(A2), BASS_BAR(F2), BASS_BAR(C3), BASS_BAR(G2),
    {R, 16}, {R, 16},
};

static const ChipNote GO_MEL[] = {{C5, 1}, {E5, 1}, {G5, 1}, {C6, 4}};
static const ChipNote GO_BASS[] = {{C3, 3}, {C4, 4}};
static const ChipNote BEST_MEL[] = {{G5, 1}, {B5, 1}, {D6, 1}, {G6, 4}};
static const ChipNote BEST_BASS[] = {{G3, 3}, {G2, 4}};
static const ChipNote RECORD_MEL[] = {{C5, 2}, {E5, 2}, {G5, 2}, {C6, 2}, {G5, 2}, {C6, 2}, {E6, 8}};
static const ChipNote RECORD_BASS[] = {{C3, 4}, {E3, 4}, {G3, 4}, {C4, 8}};
static const ChipNote FINISH_MEL[] = {{E5, 2}, {D5, 2}, {C5, 2}, {G5, 6}};
static const ChipNote FINISH_BASS[] = {{C3, 6}, {G2, 6}};

#define N(a) (uint8_t)(sizeof(a) / sizeof(a[0]))
const ChipSong CHIP_SONGS[SONG_COUNT] = {
    {"Horizonte Roxo", 134, {ATTRACT_MEL, ATTRACT_BASS}, {N(ATTRACT_MEL), N(ATTRACT_BASS)}, true},
    {"Largada", 70, {GO_MEL, GO_BASS}, {N(GO_MEL), N(GO_BASS)}, false},
    {"Volta rapida", 70, {BEST_MEL, BEST_BASS}, {N(BEST_MEL), N(BEST_BASS)}, false},
    {"Recorde", 90, {RECORD_MEL, RECORD_BASS}, {N(RECORD_MEL), N(RECORD_BASS)}, false},
    {"Fim", 110, {FINISH_MEL, FINISH_BASS}, {N(FINISH_MEL), N(FINISH_BASS)}, false},
};

float ChipPlayer::freq(uint8_t midi) { return 440.0f * powf(2.0f, (midi - 69) / 12.0f); }

void ChipPlayer::play(int id, uint32_t nowMs) {
  if (id < 0 || id >= SONG_COUNT) return;
  song = &CHIP_SONGS[id];
  songId = id;
  idx[0] = idx[1] = 0;
  next[0] = next[1] = nowMs;
}

void ChipPlayer::update(uint32_t nowMs) {
  if (!song) return;
  bool done = true;
  for (int v = 0; v < 2; v++) {
    if (idx[v] >= song->count[v]) continue;
    done = false;
    while (idx[v] < song->count[v] && (int32_t)(nowMs - next[v]) >= 0) {
      const ChipNote& n = song->voice[v][idx[v]];
      uint32_t ms = (uint32_t)n.len * song->ms16;
      if (n.midi && tone) tone(freq(n.midi), ms > 20 ? ms - 12 : ms, v + 1);  // short gap = articulation
      next[v] += ms;
      idx[v]++;
    }
  }
  bool allDone = idx[0] >= song->count[0] && idx[1] >= song->count[1];
  if (allDone) {
    uint32_t end = next[0] > next[1] ? next[0] : next[1];
    if ((int32_t)(nowMs - end) >= 0) {
      if (song->loop) play(songId, nowMs);
      else song = nullptr;
    }
  }
  (void)done;
}
