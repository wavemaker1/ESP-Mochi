#pragma once
#include "face.h"
#include "sound.h"

namespace Voice {
const Note WAKE_A[]     = {{1200, 60}, {0, 30}, {1800, 60}, {0, 30}, {2400, 90}};
const Note WAKE_B[]     = {{1600, 50}, {2400, 50}, {0, 40}, {2000, 40}, {3000, 100}};

const Note HAPPY_A[]    = {{2000, 50}, {2600, 50}, {3200, 80}};
const Note HAPPY_B[]    = {{2600, 60}, {0, 30}, {2600, 40}, {3400, 90}};
const Note HAPPY_C[]    = {{1800, 40}, {2400, 40}, {2000, 40}, {3000, 100}};

const Note JOY_A[]      = {{2400, 40}, {0, 30}, {2800, 40}, {0, 30}, {2400, 40}, {0, 30}, {3200, 70}};
const Note JOY_B[]      = {{3000, 35}, {0, 25}, {2600, 35}, {0, 25}, {3000, 35}, {0, 25}, {2600, 35}, {0, 25}, {3400, 60}};
const Note JOY_C[]      = {{2200, 40}, {2800, 40}, {0, 30}, {2200, 40}, {2800, 40}, {0, 30}, {3600, 80}};

const Note LOVE_A[]     = {{1500, 90}, {1800, 90}, {2200, 90}, {0, 60}, {1500, 70}, {2200, 140}};
const Note LOVE_B[]     = {{1300, 120}, {1700, 120}, {2100, 200}};
const Note LOVE_C[]     = {{2000, 80}, {0, 40}, {2000, 80}, {0, 60}, {2600, 180}};

const Note EXCITED_A[]  = {{1600, 40}, {2000, 40}, {2400, 40}, {3200, 40}, {4000, 90}};
const Note EXCITED_B[]  = {{2000, 30}, {2600, 30}, {3200, 30}, {2600, 30}, {3200, 30}, {4000, 80}};
const Note EXCITED_C[]  = {{1500, 50}, {0, 20}, {2000, 50}, {0, 20}, {3000, 50}, {0, 20}, {4000, 100}};

const Note WINK_A[]     = {{2500, 40}, {0, 30}, {3500, 60}};
const Note WINK_B[]     = {{3200, 30}, {2400, 60}};

const Note SMUG_A[]     = {{1800, 60}, {2400, 100}};
const Note SMUG_B[]     = {{2200, 80}, {0, 40}, {1800, 60}, {2600, 120}};

const Note SHY_A[]      = {{1800, 50}, {0, 60}, {2000, 60}};
const Note SHY_B[]      = {{2200, 40}, {0, 80}, {2000, 40}, {0, 80}, {1800, 60}};

const Note PURR_A[]     = {{700, 120}, {0, 60}, {800, 120}, {0, 60}, {700, 160}};
const Note PURR_B[]     = {{600, 150}, {0, 80}, {700, 200}};

const Note SURPRISE_A[] = {{1000, 25}, {1400, 25}, {1800, 25}, {2400, 25}, {3000, 60}};
const Note SURPRISE_B[] = {{3000, 30}, {0, 30}, {3600, 80}};
const Note SURPRISE_C[] = {{800, 20}, {1200, 20}, {1600, 20}, {2000, 20}, {2600, 20}, {3200, 20}, {3800, 60}};

const Note SCARED_A[]   = {{900, 60}, {0, 30}, {850, 60}, {0, 30}, {800, 60}};
const Note SCARED_B[]   = {{1100, 40}, {1000, 40}, {1100, 40}, {1000, 40}, {900, 100}};

const Note CONFUSED_A[] = {{1800, 60}, {1400, 60}, {1900, 120}};
const Note CONFUSED_B[] = {{1400, 60}, {1900, 60}, {1400, 60}, {2100, 120}};

const Note SAD_A[]      = {{1200, 150}, {1000, 150}, {800, 250}};
const Note SAD_B[]      = {{1000, 200}, {900, 200}, {700, 300}};

const Note CRY_A[]      = {{1000, 100}, {0, 40}, {950, 100}, {0, 40}, {900, 100}, {0, 40}, {700, 250}};
const Note CRY_B[]      = {{900, 80}, {1100, 80}, {900, 80}, {1100, 80}, {700, 300}};

const Note ANGRY_A[]    = {{400, 120}, {0, 40}, {350, 200}};
const Note ANGRY_B[]    = {{300, 80}, {0, 30}, {300, 80}, {0, 30}, {250, 220}};

const Note ANNOYED_A[]  = {{600, 80}, {500, 140}};
const Note ANNOYED_B[]  = {{500, 150}, {0, 40}, {450, 120}};

const Note SIGH[]       = {{900, 120}, {700, 250}};

const Note DIZZY_A[]    = {{1200, 40}, {1000, 40}, {1200, 40}, {1000, 40}, {1200, 40}, {900, 40}, {700, 80}};
const Note DIZZY_B[]    = {{1600, 40}, {1400, 40}, {1500, 40}, {1200, 40}, {1300, 40}, {1000, 40}, {800, 100}};

const Note WHISTLE_A[]  = {{2093, 120}, {2349, 120}, {2637, 120}, {0, 60}, {2349, 120}, {2093, 200}, {0, 80}, {2637, 120}, {3136, 240}};
const Note WHISTLE_B[]  = {{2637, 150}, {2349, 150}, {2093, 150}, {0, 60}, {2349, 120}, {2637, 300}};

const Note YAWN_A[]     = {{1400, 120}, {1100, 140}, {800, 200}};

struct Variants { const Melody* list; uint8_t n; };
#define VARIANTS(...)                                                  \
  [] {                                                                 \
    static const Melody v[] = {__VA_ARGS__};                           \
    return Variants{v, static_cast<uint8_t>(sizeof(v) / sizeof(v[0]))}; \
  }()

inline Variants forExpr(ExprId e) {
  switch (e) {
    case HAPPY: return VARIANTS(MELODY(HAPPY_A), MELODY(HAPPY_B), MELODY(HAPPY_C));
    case JOY: return VARIANTS(MELODY(JOY_A), MELODY(JOY_B), MELODY(JOY_C));
    case LOVE: return VARIANTS(MELODY(LOVE_A), MELODY(LOVE_B), MELODY(LOVE_C));
    case EXCITED: return VARIANTS(MELODY(EXCITED_A), MELODY(EXCITED_B), MELODY(EXCITED_C));
    case WINK: return VARIANTS(MELODY(WINK_A), MELODY(WINK_B));
    case SMUG: return VARIANTS(MELODY(SMUG_A), MELODY(SMUG_B));
    case SHY: return VARIANTS(MELODY(SHY_A), MELODY(SHY_B));
    case CONTENT: return VARIANTS(MELODY(PURR_A), MELODY(PURR_B));
    case SURPRISED: return VARIANTS(MELODY(SURPRISE_A), MELODY(SURPRISE_B), MELODY(SURPRISE_C));
    case SCARED: return VARIANTS(MELODY(SCARED_A), MELODY(SCARED_B));
    case CONFUSED: return VARIANTS(MELODY(CONFUSED_A), MELODY(CONFUSED_B));
    case SAD: return VARIANTS(MELODY(SAD_A), MELODY(SAD_B));
    case CRY: return VARIANTS(MELODY(CRY_A), MELODY(CRY_B));
    case ANGRY: return VARIANTS(MELODY(ANGRY_A), MELODY(ANGRY_B));
    case ANNOYED: return VARIANTS(MELODY(ANNOYED_A), MELODY(ANNOYED_B));
    case BORED: return VARIANTS(MELODY(SIGH));
    case DIZZY: return VARIANTS(MELODY(DIZZY_A), MELODY(DIZZY_B));
    case WHISTLE: return VARIANTS(MELODY(WHISTLE_A), MELODY(WHISTLE_B));
    case YAWN: return VARIANTS(MELODY(YAWN_A));
    default: return Variants{nullptr, 0};
  }
}

// 같은 표정이라도 매번 다른 소리가 나도록 변형곡, 음높이, 빠르기를 무작위로 고른다.
inline void play(const Variants& v) {
  if (!v.n) return;
  Sound::play(v.list[random(v.n)], random(88, 116) / 100.0f, random(85, 116) / 100.0f);
}

inline void play(ExprId e) { play(forExpr(e)); }
inline void wake() { play(VARIANTS(MELODY(WAKE_A), MELODY(WAKE_B))); }

inline bool talks(ExprId e) {
  return e != WHISTLE && e != YAWN && e != SLEEP && e != SLEEPY && e != CONTENT;
}
}
