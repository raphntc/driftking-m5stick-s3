#include "chip.h"
#include <math.h>

// note names (MIDI): C4 = 60, A4 = 69
enum : uint8_t {
  R = 0,
  A2 = 45, B2 = 47, C3 = 48, D3 = 50, E3 = 52, F2 = 41, G2 = 43, F3 = 53, G3 = 55, A3 = 57,
  B3 = 59, C4 = 60, D4 = 62, E4 = 64, F4 = 65, G4 = 67, A4 = 69, B4 = 71,
  C5 = 72, D5 = 74, E5 = 76, F5 = 77, G5 = 79, A5 = 81, B5 = 83, C6 = 84, D6 = 86, E6 = 88, G6 = 91,
  EB3 = 51, BB3 = 58, EB4 = 63, AB4 = 68, BB4 = 70, DB5 = 73, EB5 = 75,
  BB2 = 46, FS3 = 54, FS4 = 66, FS5 = 78, BB5 = 82, F6 = 89, C2 = 36, E2 = 40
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

// S6: the end of a duel, and a short theme for each rival (all original)
static const ChipNote WIN_MEL[] = {{G4, 2}, {B4, 2}, {D5, 2}, {G5, 4}, {F5, 1}, {E5, 1}, {F5, 2}, {G5, 8}};
static const ChipNote WIN_BASS[] = {{G2, 4}, {D3, 4}, {G3, 4}, {G2, 10}};
static const ChipNote LOSE_MEL[] = {{E5, 3}, {EB5, 3}, {D5, 3}, {DB5, 9}};
static const ChipNote LOSE_BASS[] = {{A2, 6}, {F2, 6}, {E3, 2}, {A2, 4}};
// #10 Duda: a bouncy show-off
static const ChipNote DUDA_MEL[] = {{C5, 2}, {C5, 1}, {R, 1}, {E5, 2}, {G5, 2}, {A5, 2}, {G5, 2}, {E5, 4},
                                     {F5, 2}, {E5, 2}, {D5, 2}, {B4, 2}, {C5, 8}};
static const ChipNote DUDA_BASS[] = {{C3, 4}, {F3, 4}, {G3, 4}, {C3, 4}, {G2, 8}, {C3, 8}};
// #9 Mika: pentatonic, light, sideways
static const ChipNote MIKA_MEL[] = {{E5, 2}, {G5, 2}, {A5, 2}, {B5, 2}, {D6, 4}, {B5, 2}, {A5, 2},
                                     {G5, 2}, {E5, 2}, {D5, 2}, {E5, 2}, {B4, 8}};
static const ChipNote MIKA_BASS[] = {{E3, 8}, {A2, 8}, {G2, 8}, {E3, 8}};
// #8 Barbosa: heavy and slow, never in a hurry
static const ChipNote BARBOSA_MEL[] = {{C4, 4}, {C4, 2}, {EB4, 2}, {F4, 4}, {EB4, 2}, {C4, 6}, {BB3, 4}, {C4, 8}};
static const ChipNote BARBOSA_BASS[] = {{C3, 8}, {G2, 8}, {EB3, 8}, {C3, 8}};
// #7 Iara: a fast minor arpeggio, the wind down the hill
static const ChipNote IARA_MEL[] = {{A4, 1}, {C5, 1}, {E5, 1}, {A5, 1}, {G5, 1}, {E5, 1}, {C5, 1}, {E5, 1},
                                     {A4, 1}, {C5, 1}, {E5, 1}, {A5, 1}, {B5, 1}, {G5, 1}, {E5, 1}, {G5, 1},
                                     {F5, 4}, {E5, 4}, {A4, 8}};
static const ChipNote IARA_BASS[] = {{A2, 8}, {G2, 8}, {F2, 8}, {E3, 8}};
// C7. #6 Theo: a clean scale up and down, every note on the beat
static const ChipNote THEO_MEL[] = {{D5, 2}, {E5, 2}, {FS5, 2}, {G5, 2}, {A5, 4}, {R, 2}, {A5, 2},
                                     {G5, 2}, {FS5, 2}, {E5, 2}, {FS5, 2}, {D5, 8}};
static const ChipNote THEO_BASS[] = {{D3, 4}, {A2, 4}, {D3, 4}, {A2, 4}, {G2, 4}, {A2, 4}, {D3, 8}};
// #5 Nina: rising fast, straight to the top (the nitro)
static const ChipNote NINA_MEL[] = {{E4, 1}, {G4, 1}, {B4, 1}, {E5, 1}, {G5, 1}, {B5, 1}, {E6, 4}, {R, 2},
                                     {D6, 1}, {B5, 1}, {G5, 2}, {A5, 2}, {B5, 8}};
static const ChipNote NINA_BASS[] = {{E2, 2}, {E3, 2}, {E2, 2}, {E3, 2}, {G2, 4}, {A2, 4}, {B2, 10}};
// #4 Kenji: slow and calm, a pentatonic line down the mountain at night
static const ChipNote KENJI_MEL[] = {{A5, 4}, {G5, 2}, {E5, 2}, {D5, 4}, {E5, 4}, {G5, 6}, {E5, 2},
                                      {D5, 2}, {C5, 2}, {A4, 12}};
static const ChipNote KENJI_BASS[] = {{A2, 16}, {C3, 8}, {G2, 8}, {A2, 8}};
// #3 Orca: low octaves, heavy, pushing ahead
static const ChipNote ORCA_MEL[] = {{E4, 2}, {E4, 2}, {R, 2}, {E4, 2}, {G4, 2}, {E4, 2}, {D4, 4},
                                     {E4, 2}, {E4, 2}, {R, 2}, {B4, 2}, {A4, 2}, {G4, 2}, {E4, 4}};
static const ChipNote ORCA_BASS[] = {{E2, 2}, {E3, 2}, {E2, 2}, {E3, 2}, {E2, 2}, {E3, 2}, {D3, 4},
                                      {E2, 2}, {E3, 2}, {E2, 2}, {E3, 2}, {G2, 2}, {A2, 2}, {E2, 4}};
// #2 Rex: brute force, a tritone grinding like the tyres
static const ChipNote REX_MEL[] = {{C5, 2}, {FS4, 2}, {C5, 2}, {FS4, 2}, {EB5, 4}, {D5, 2}, {C5, 2},
                                    {BB4, 2}, {C5, 2}, {FS4, 4}, {C5, 8}};
static const ChipNote REX_BASS[] = {{C2, 4}, {FS3, 4}, {C3, 4}, {FS3, 4}, {BB2, 4}, {C3, 4}, {C2, 8}};
// #1 O Rei: the "Coroa" theme, a slow fanfare in B flat
static const ChipNote CROWN_MEL[] = {{F4, 2}, {BB4, 2}, {D5, 2}, {F5, 6}, {EB5, 2}, {D5, 2}, {C5, 2}, {D5, 6},
                                      {BB4, 2}, {D5, 2}, {F5, 2}, {BB5, 4}, {A5, 2}, {G5, 2}, {F5, 2},
                                      {G5, 2}, {A5, 2}, {BB5, 12}};
static const ChipNote CROWN_BASS[] = {{BB2, 8}, {EB3, 8}, {BB2, 8}, {F2, 8}, {G2, 4}, {F2, 4}, {BB2, 16}};

#define N(a) (uint8_t)(sizeof(a) / sizeof(a[0]))
const ChipSong CHIP_SONGS[SONG_COUNT] = {
    {"Horizonte Roxo", 134, {ATTRACT_MEL, ATTRACT_BASS}, {N(ATTRACT_MEL), N(ATTRACT_BASS)}, true},
    {"Largada", 70, {GO_MEL, GO_BASS}, {N(GO_MEL), N(GO_BASS)}, false},
    {"Volta rapida", 70, {BEST_MEL, BEST_BASS}, {N(BEST_MEL), N(BEST_BASS)}, false},
    {"Recorde", 90, {RECORD_MEL, RECORD_BASS}, {N(RECORD_MEL), N(RECORD_BASS)}, false},
    {"Fim", 110, {FINISH_MEL, FINISH_BASS}, {N(FINISH_MEL), N(FINISH_BASS)}, false},
    {"Vitoria", 85, {WIN_MEL, WIN_BASS}, {N(WIN_MEL), N(WIN_BASS)}, false},
    {"Derrota", 120, {LOSE_MEL, LOSE_BASS}, {N(LOSE_MEL), N(LOSE_BASS)}, false},
    {"Tema do Duda", 95, {DUDA_MEL, DUDA_BASS}, {N(DUDA_MEL), N(DUDA_BASS)}, false},
    {"Tema da Mika", 105, {MIKA_MEL, MIKA_BASS}, {N(MIKA_MEL), N(MIKA_BASS)}, false},
    {"Tema do Barbosa", 150, {BARBOSA_MEL, BARBOSA_BASS}, {N(BARBOSA_MEL), N(BARBOSA_BASS)}, false},
    {"Tema da Iara", 75, {IARA_MEL, IARA_BASS}, {N(IARA_MEL), N(IARA_BASS)}, false},
    {"Tema do Theo", 100, {THEO_MEL, THEO_BASS}, {N(THEO_MEL), N(THEO_BASS)}, false},
    {"Tema da Nina", 70, {NINA_MEL, NINA_BASS}, {N(NINA_MEL), N(NINA_BASS)}, false},
    {"Tema do Kenji", 120, {KENJI_MEL, KENJI_BASS}, {N(KENJI_MEL), N(KENJI_BASS)}, false},
    {"Tema do Orca", 90, {ORCA_MEL, ORCA_BASS}, {N(ORCA_MEL), N(ORCA_BASS)}, false},
    {"Tema do Rex", 95, {REX_MEL, REX_BASS}, {N(REX_MEL), N(REX_BASS)}, false},
    {"Coroa", 110, {CROWN_MEL, CROWN_BASS}, {N(CROWN_MEL), N(CROWN_BASS)}, false},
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
