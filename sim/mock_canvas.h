// Minimal software canvas that mimics the subset of the M5GFX/LovyanGFX
// API used by the game, so the game core can run on a PC for testing.
// Text is not rasterised here: draw calls are recorded and rendered later
// by sim/render.py with PIL.
#pragma once
#include <stdint.h>
#include <string.h>
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>

enum class textdatum_t : uint8_t {
  top_left = 0, top_center = 1, top_right = 2,
  middle_left = 4, middle_center = 5, middle_right = 6,
  bottom_left = 8, bottom_center = 9, bottom_right = 10,
};

struct TextCall { int x, y, datum, font; uint16_t color; std::string s; };
struct QrCall { int x, y, w; std::string s; };

class Canvas {
 public:
  int w = 240, h = 135;
  std::vector<uint16_t> fb;
  std::vector<TextCall> texts;
  std::vector<QrCall> qrs;
  uint16_t textColor = 0xFFFF;
  int datum = 0, font = 0;

  Canvas(int W = 240, int H = 135) : w(W), h(H), fb(W * H, 0) {}
  int width() const { return w; }
  int height() const { return h; }
  void clearCalls() { texts.clear(); qrs.clear(); }

  void drawPixel(int x, int y, uint16_t c) {
    if (x >= 0 && y >= 0 && x < w && y < h) fb[y * w + x] = c;
  }
  void drawFastHLine(int x, int y, int len, uint16_t c) {
    if (y < 0 || y >= h) return;
    int x0 = std::max(0, x), x1 = std::min(w - 1, x + len - 1);
    for (int i = x0; i <= x1; i++) fb[y * w + i] = c;
  }
  void drawFastVLine(int x, int y, int len, uint16_t c) { for (int i = 0; i < len; i++) drawPixel(x, y + i, c); }
  void fillScreen(uint16_t c) { std::fill(fb.begin(), fb.end(), c); }
  void fillRect(int x, int y, int rw, int rh, uint16_t c) {
    for (int j = 0; j < rh; j++) drawFastHLine(x, y + j, rw, c);
  }
  void drawRect(int x, int y, int rw, int rh, uint16_t c) {
    drawFastHLine(x, y, rw, c);
    drawFastHLine(x, y + rh - 1, rw, c);
    for (int j = 0; j < rh; j++) { drawPixel(x, y + j, c); drawPixel(x + rw - 1, y + j, c); }
  }
  void drawLine(int x0, int y0, int x1, int y1, uint16_t c) {
    int dx = std::abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -std::abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (int guard = 0; guard < 4000; guard++) {
      drawPixel(x0, y0, c);
      if (x0 == x1 && y0 == y1) break;
      int e2 = 2 * err;
      if (e2 >= dy) { err += dy; x0 += sx; }
      if (e2 <= dx) { err += dx; y0 += sy; }
    }
  }
  void fillCircle(int cx, int cy, int r, uint16_t c) {
    for (int y = -r; y <= r; y++) {
      int dx = (int)std::sqrt((float)(r * r - y * y));
      drawFastHLine(cx - dx, cy + y, 2 * dx + 1, c);
    }
  }
  void fillTriangle(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t c) {
    if (y0 > y1) { std::swap(y0, y1); std::swap(x0, x1); }
    if (y1 > y2) { std::swap(y1, y2); std::swap(x1, x2); }
    if (y0 > y1) { std::swap(y0, y1); std::swap(x0, x1); }
    if (y2 < 0 || y0 >= h) return;
    for (int y = std::max(y0, 0); y <= std::min(y2, h - 1); y++) {
      float xa, xb;
      xa = (y2 == y0) ? x0 : x0 + (x2 - x0) * (float)(y - y0) / (y2 - y0);
      if (y < y1) xb = (y1 == y0) ? x0 : x0 + (x1 - x0) * (float)(y - y0) / (y1 - y0);
      else xb = (y2 == y1) ? x1 : x1 + (x2 - x1) * (float)(y - y1) / (y2 - y1);
      if (xa > xb) std::swap(xa, xb);
      int ia = (int)std::lround(xa), ib = (int)std::lround(xb);
      drawFastHLine(ia, y, ib - ia + 1, c);
    }
  }
  void setTextColor(uint16_t c) { textColor = c; }
  void setTextDatum(textdatum_t d) { datum = (int)d; }
  void setDkFont(int f) { font = f; }
  void drawString(const char* s, int x, int y) { texts.push_back({x, y, datum, font, textColor, s}); }
  void qrcode(const char* s, int x, int y, int qw, uint8_t) {
    fillRect(x, y, qw, qw, 0xFFFF);
    qrs.push_back({x, y, qw, s});
  }
};
