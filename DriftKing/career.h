// DriftKing - career mode (docs/CARREIRA.md, C1..C5).
//
// The Lista dos Reis: 10 rivals; beat one and his car is yours. Each rival
// has a league of events (REP, credits, stars) and a battle of 2 or 3 rounds.
// Everything here is data plus small rules, so the simulator can play a
// whole career with the autopilot.
#pragma once
#include <stdint.h>
#include "cars.h"
#include "render3d.h"

class Game;

// who crosses first / who scores more / the judge in a tandem (two heats,
// roles swapped) / cat and mouse downhill / alone against the clock
enum CareerFormat : uint8_t { CF_RACE = 0, CF_DRIFT, CF_TANDEM, CF_TOUGE, CF_TIME, CF_PRESSURE };

// Feats (CARREIRA.md 2): goals with the face of a rival, asked before he
// accepts the challenge. Kept as bits in the save.
enum Feat : uint8_t {
  FT_COMBO5K = 0,  // one combo of 5.000 points
  FT_ZONE3,        // 3 stars in a drift zone
  FT_PORTO_WIN,    // win a race in the Porto
  FT_CLEAN_LAP,    // a race lap without touching the grass
  FT_PROX10,       // 10 s glued to the leader in a tandem
  FT_TRANS3,       // 3 transitions in one combo
  FT_JUDGE70,      // C7: a judge's note of 70 in a tandem
  FT_CLIP5,        // 5 clipping points in a row
  FT_NITRO3,       // win a race lighting the nitro 3 times
  FT_DRIFT300,     // one drift of 300 m
  FT_KIRI16K,      // 16.000 points in a descent of the Monte Kiri
  FT_CLASSA3,      // win 3 races with a class A car
  FT_ICE_X45,      // a x4.5 combo on the Lago Congelado
  FT_PRESS50,      // win a pressure battle without losing half the bar
  FT_COUNT
};
extern const char* const FEAT_NAMES[FT_COUNT];

struct CareerEvent {
  const char* name;
  uint8_t fmt;           // CareerFormat
  const char* track;     // map id
  uint8_t rivals;        // 0 = alone (drift attack: stars by points)
  uint8_t level;         // AI level 0..2
  uint8_t maxCls;        // class limit (CarClass), 255 = none
  uint32_t goal[3];      // drift alone: points for 1, 2 and 3 stars; time attack: ms for 1, 2, 3 stars
};

struct RivalRound { uint8_t fmt; const char* track; uint32_t target = 0; };  // target: time attack, ms to beat

struct RivalDef {
  uint8_t no;            // place in the list (10 .. 1)
  const char* name;
  const char* style;     // personality (one line)
  const char* car;       // car model id: his car, yours when you beat him
  const char* home;      // home map id
  RivalRound round[3];   // the battle; round[2] decides a 1-1 draw
  uint8_t nround;        // 2: best of 2 + decider, 3: best of 3
  uint32_t rep;          // REP to challenge
  uint8_t needWins;      // league events won to challenge
  const char* need;      // the feats, in words ("" = none)
  uint32_t needFeats;    // the feats, bits of Feat
  const char* taunt;     // before the battle
  const char* respect;   // after you win
  const char* hint;      // after 3 defeats in a row
  const char* story;     // story card before the first challenge
  uint8_t body[3], vinyl[3], pattern;  // his paint (comes with the car)
  float pace, mistake, aggr;           // race AI
  float driftSkill, driftThr;          // drift AI: how clean he links drifts, how hard he pushes
  uint8_t firstEvent, nEvents;         // his league (index into CAREER_EVENTS)
  bool playable;                       // battle formats ready
  uint8_t needStars;                   // stars of the whole career to challenge (O Rei)
};

extern const RivalDef RIVALS[];          // index 0 = #10 (the first one)
extern const int NUM_RIVALS;
extern const CareerEvent CAREER_EVENTS[];
extern const int NUM_CAREER_EVENTS;
extern const char* const PART_NAMES[6];
extern const char* const CAREER_OPENING;  // story card of a new career
extern const char* const CAREER_ENDING;   // story card after O Rei

// what is saved (Preferences, key "cr2"; a "cr1" save of version 1 is
// converted when it is loaded, see career::upgrade)
static const int MAX_EVENTS = 64;
struct CareerSave {
  uint8_t version;
  uint8_t car;              // current car (model index)
  uint16_t beaten;          // bit i = RIVALS[i] beaten
  uint16_t owned;           // bit m = CAR_MODELS[m] in the garage
  uint8_t prize;            // 1 = a prize chip to choose
  uint8_t prizeRival;
  uint8_t repBoost;         // events left with +20% REP (prize chip)
  uint8_t story;            // story cards seen: bit 0 opening, bit 1+i rival i (rivals 0..6)
  uint16_t storyHi;         // story cards seen, rivals 7..9 (bits 0..2), the ending (bit 3)
  uint32_t feats;           // bit f = Feat done
  uint32_t rep, credits;
  uint32_t evWon[2];        // bit e = event e won at least once
  uint8_t evStars[MAX_EVENTS];  // best stars per event
  uint8_t loss[10];         // defeats in a row against each rival
  uint8_t parts[16][6];     // part level 0..3 per car
  CarPaint paint[16];       // paint per car
  uint16_t xp[16];          // M10: mastery of each car (style points / 100)
  uint8_t aWins;            // C7: races won with a class A car
  uint8_t remA, remB;       // C8: rematches won, bit i = RIVALS[i] (remB: rivals 8, 9)
  uint8_t plus;             // C8: Nova Coroa+ level (0 = the first crown)
};

namespace career {
static const uint8_t VERSION = 2;
static const int MAX_PART = 3;

void reset(CareerSave& s);                 // a new career: Pardal R, 1000 credits
// a version 1 save (the bytes of key "cr1") into today's; false if it is not one
bool upgrade(const void* v1, int size, CareerSave& s);
int v1Size();
inline bool evWonAt(const CareerSave& s, int e) { return e >= 0 && e < MAX_EVENTS && (s.evWon[e >> 5] >> (e & 31) & 1); }
// M10 mastery (MECANICAS 7.3): level 1..5 of a car from its XP, and what the
// next level needs. 2: steering +4%, 3: power +3%, 4: the combo starts at
// x1.5, 5: a longer nitro and the gold paint
int masteryLevel(uint16_t xp);
int masteryNext(int level);                // XP for that level (0 past the top)
int addXp(CareerSave& s, int model, uint32_t points);  // returns the new level if it went up, else 0
bool valid(const CareerSave& s);
int current(const CareerSave& s);          // next rival to beat (NUM_RIVALS = all beaten)
bool owns(const CareerSave& s, int model);
int findModel(const char* id);
int findTrack(const char* id);

// performance index (ID 100..999) and class of a car with its parts
int perfIndex(const CarSpec& sp);
int classOfIndex(int id);
void tunedSpec(const CareerSave& s, int model, CarSpec& out);
int carIndex(const CareerSave& s, int model);
int partCost(int toLevel);                 // price of the next level
// buy the next level of a part: 0 ok, 1 no credits, 2 maxed, 3 over the
// next class, 4 not in the garage
int buyPart(CareerSave& s, int model, int part);
int paintCost();
int buyPaint(CareerSave& s, int model, const CarPaint& p);  // 0 ok, 1 no credits, 4 not owned

int leagueWins(const CareerSave& s, int rival);
int totalStars(const CareerSave& s);
bool canChallenge(const CareerSave& s, int rival);
bool featsDone(const CareerSave& s, int rival);   // all the feats the rival asks
bool eventAllows(int ev, const CareerSave& s, int model);  // class limit

// ---- C8 the post game (after O Rei): rematches against any rival with
// the rival at his best; winning one gives the Lenda version of his car
// (gold paint, every part at the top). Nova Coroa+ starts the list again
// with the garage kept, stronger rivals and bigger prizes
static const int MAX_PLUS = 9;
bool crowned(const CareerSave& s);           // O Rei beaten
bool remWon(const CareerSave& s, int rival);
bool canRematch(const CareerSave& s, int rival);
int remWins(const CareerSave& s);
bool newCrown(CareerSave& s);                // false if not crowned
float plusScale(const CareerSave& s);        // reward multiplier 1 + 0.25 per level

// ---- running an event
struct Outcome {
  bool won = false, first = false;   // won it / for the first time
  int place = 0, stars = 0;
  uint32_t points = 0, rep = 0, credits = 0;
  uint32_t newFeats = 0;             // feats done for the first time in this run
  uint8_t mastery = 0;               // M10: the car reached this mastery level (0 = no new level)
};
// the feats a finished run did (from the game's run stats); adds them to the
// save and returns the new ones
uint32_t checkFeats(const Game& g, CareerSave& s, uint8_t fmt, const char* track);
bool setupEvent(Game& g, const CareerSave& s, int ev, int model);
Outcome finishEvent(Game& g, CareerSave& s, int ev);

// ---- the rival battle
struct Battle {
  int8_t rival = -1;
  uint8_t round = 0, you = 0, them = 0;
  int8_t res[3] = {-1, -1, -1};     // 1 you, 0 him
  bool done = false, won = false;
  uint32_t youVal[3] = {}, himVal[3] = {};  // points, time in ms (race, time attack), judge x10 (tandem), heats (touge)
  uint32_t newFeats = 0;
  uint8_t mastery = 0;
  bool rematch = false;             // C8
  bool lenda = false;               // C8: this rematch gave the Lenda car
};
bool setupRound(Game& g, const CareerSave& s, Battle& b, int model);
void finishRound(Game& g, CareerSave& s, Battle& b);
void takePrize(CareerSave& s, int chip);   // 0 credits, 1 REP boost, 2 engine part

// tells Game to use the career's paint and parts for the player car, or
// clears it (free play)
void applyCar(Game& g, const CareerSave& s, int model);
void leave(Game& g);
}  // namespace career
