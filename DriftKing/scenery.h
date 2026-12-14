// DriftKing - scenery objects (MAPAS.md 5, GRAFICOS.md G7): low-poly boxes
// that line up with the road and scaled pixel-art sprites (the classic
// arcade racer trick: one small image drawn bigger as it gets closer).
#pragma once
#include "render3d.h"
#include "content.h"

struct Sprite {
  uint8_t w, h;
  const char* px;        // w*h chars, '.' = transparent
  const char* keys;      // palette keys
  const TCol* cols;      // palette colours (same order as keys)
};
extern const Sprite SPR_PALM, SPR_CONE, SPR_CEDAR, SPR_SIGN;

// draws `spr` standing on the camera-space point `base`, `worldH` tall
void drawSprite(Canvas& g, const Cam3D& c, const Sprite& spr, const Vec3& base, float worldH, const Fog& fog);

// box on the ground, centred at (x, z), along direction (tx, tz):
// len along the road, wid across, from height y0 to y0 + h.
// light: world direction of the sun (for shading); top: draw the top face
void drawBox(Canvas& g, const Cam3D& c, const Fog& fog, float x, float z, float tx, float tz, float len, float wid,
             float y0, float h, const TCol& col, float sunAngle, bool top = true);

struct PropInst;
// draws one scenery object; depth = camera-space z of its centre
void drawProp(Canvas& g, const Cam3D& c, const Fog& fog, const PropInst& p, const Theme& th, float depth, float time);
// rough radius of an object (for culling)
float propRadius(uint8_t kind);
// Mp8: how much the crowd in the stands jumps (0 calm .. 1 wild), set per frame
extern float g_crowdHype;
