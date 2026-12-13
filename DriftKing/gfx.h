// Thin graphics abstraction so the game core compiles both on the
// M5StickS3 (M5GFX canvas) and on a PC (host simulator used for tests).
#pragma once
#include <stdint.h>

#if defined(DK_HOST_SIM)
  #include "../sim/mock_canvas.h"
#else
  #include <M5Unified.h>
  using Canvas = M5Canvas;
#endif

enum DkFont : uint8_t { DK_FONT_SMALL = 0, DK_FONT_MED, DK_FONT_BIG };

static inline void dkFont(Canvas& c, DkFont f) {
#if defined(DK_HOST_SIM)
  c.setDkFont((int)f);
#else
  switch (f) {
    case DK_FONT_SMALL: c.setFont(&fonts::Font0); break;          // 6x8
    case DK_FONT_MED:   c.setFont(&fonts::Font2); break;          // 16px
    case DK_FONT_BIG:   c.setFont(&fonts::Font4); break;          // 26px
  }
  c.setTextSize(1);
#endif
}

// RGB888 -> RGB565. Always keep colors as uint16_t: LovyanGFX treats
// uint16_t as RGB565 and uint32_t as RGB888.
static constexpr uint16_t RGB(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}
