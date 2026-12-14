// Chiptune player for the M5Stick speaker (TRILHA.md S3, CONTROLE.md 3.3).
// Two voices (melody + bass) on separate speaker channels; songs are short
// note lists (MIDI note, length in 16ths). The player only asks a tone()
// callback for notes, so it also runs in the PC simulator.
#pragma once
#include <stdint.h>

struct ChipNote { uint8_t midi; uint8_t len; };  // midi 0 = rest
struct ChipSong {
  const char* name;
  uint16_t ms16;  // length of one 16th note (tempo)
  const ChipNote* voice[2];
  uint8_t count[2];
  bool loop;
};

enum ChipSongId {
  SONG_ATTRACT = 0, SONG_GO, SONG_BEST, SONG_RECORD, SONG_FINISH,
  SONG_WIN, SONG_LOSE,  // duel / rival battle: won, lost (S6)
  SONG_RIVAL0,          // the rivals' themes on the challenge screen: #10 .. #1
  SONG_CROWN = SONG_RIVAL0 + 9,  // #1 O Rei: the "Coroa" theme, also the end of the career
  SONG_COUNT = SONG_RIVAL0 + 10
};
extern const ChipSong CHIP_SONGS[SONG_COUNT];

class ChipPlayer {
 public:
  // tone(freq, ms, channel): plays one note; freq 0 is never sent
  typedef void (*ToneFn)(float freq, uint32_t ms, int channel);
  void begin(ToneFn fn) { tone = fn; }
  void play(int id, uint32_t nowMs);
  void stop() { song = nullptr; }
  bool playing() const { return song != nullptr; }
  int current() const { return songId; }
  void update(uint32_t nowMs);
  static float freq(uint8_t midi);

 private:
  ToneFn tone = nullptr;
  const ChipSong* song = nullptr;
  int songId = -1;
  uint16_t idx[2] = {0, 0};
  uint32_t next[2] = {0, 0};
};
