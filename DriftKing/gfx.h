// Thin graphics abstraction so the game core compiles both on the
// M5StickS3 (M5GFX canvas) and on a PC (host simulator used for tests).
#pragma once
#include <stdint.h>

#if defined(DK_HOST_SIM)
  #include "../sim/mock_canvas.h"
  #include <chrono>
#else
  #include <M5Unified.h>
  using Canvas = M5Canvas;
#endif

// ---- direct framebuffer access (fast rasterizer)
// On the device the 16-bit sprite stores RGB565 byte-swapped (the panel's
// wire order); on the PC mock it is plain RGB565.
static inline uint16_t* dkBuf(Canvas& c) {
#if defined(DK_HOST_SIM)
  return c.fb.data();
#else
  return (uint16_t*)c.getBuffer();
#endif
}
static inline uint16_t dkPix(uint16_t c) {
#if defined(DK_HOST_SIM)
  return c;
#else
  return (uint16_t)((c >> 8) | (c << 8));
#endif
}
static inline uint32_t dkMicros() {
#if defined(DK_HOST_SIM)
  using namespace std::chrono;
  return (uint32_t)duration_cast<microseconds>(steady_clock::now().time_since_epoch()).count();
#else
  return (uint32_t)micros();
#endif
}

// ---- frame profiler: time spent in each stage, accumulated by the app
enum ProfStage : uint8_t {
  PF_SKY, PF_GROUND, PF_ITEMS, PF_FX, PF_HUD,  // render
  PF_PHYS, PF_NET, PF_WAIT, PF_PUSH,          // app
  PF_COUNT
};
struct Prof {
  uint32_t us[PF_COUNT] = {};
  uint32_t t = 0;
  void begin() { t = dkMicros(); }
  void mark(ProfStage s) {
    uint32_t n = dkMicros();
    us[s] += n - t;
    t = n;
  }
  void clear() { for (auto& u : us) u = 0; }
};
extern Prof dkProf;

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
