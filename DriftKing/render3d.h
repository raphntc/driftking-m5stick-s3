// DriftKing - tiny software 3D toolkit shared by the game and the loading
// screen: camera, near-plane clipping, polygon fill, fog and the low-poly
// drift car mesh.
//
// World convention: the 2D game plane (x, y) maps to 3D (X = x, Z = y) and
// Y is up. A 2D heading h points along (cos h, 0, sin h).
#pragma once
#include <math.h>
#include "gfx.h"
#include "cars.h"

struct Vec3 {
  float x, y, z;
};

struct Cam3D {
  Vec3 pos{0, 10, 0};
  float yaw = 0;      // view direction in the ground plane (same convention as a 2D heading)
  float pitch = 0.2f; // radians, positive = looking down
  float focal = 150, cx = 120, cy = 67, nearZ = 1.0f;
  Vec3 f{1, 0, 0}, r{0, 0, 1}, u{0, 1, 0};  // forward / right / up

  void setup() {
    float cy_ = cosf(yaw), sy = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch);
    f = {cy_ * cp, -sp, sy * cp};
    r = {-sy, 0, cy_};
    u = {cy_ * sp, cp, sy * sp};
  }
  // world -> camera space (x right, y up, z depth)
  inline Vec3 toCam(const Vec3& w) const {
    float dx = w.x - pos.x, dy = w.y - pos.y, dz = w.z - pos.z;
    return {dx * r.x + dy * r.y + dz * r.z, dx * u.x + dy * u.y + dz * u.z, dx * f.x + dy * f.y + dz * f.z};
  }
  inline void project(const Vec3& c, float& sx, float& sy) const {
    float iz = 1.0f / c.z;
    sx = cx + focal * c.x * iz;
    sy = cy - focal * c.y * iz;
  }
  float horizonY() const { return cy - focal * tanf(pitch); }
};

struct Fog {
  float start = 1e9f, end = 2e9f;
  uint8_t r = 0, g = 0, b = 0;
};

// Converts r,g,b (0..255 floats) to RGB565 after applying fog for `depth`.
uint16_t shadeFog(float r, float g, float b, float depth, const Fog& fog);

// Clips a camera-space polygon against the near plane and fills it.
// Returns false if it was completely clipped.
// Fills a convex screen-space polygon (n <= 8) straight into the sprite buffer.
void fillConvex(Canvas& g, const float* sx, const float* sy, int n, uint16_t col);
// see-through disc: 4x4 ordered dither, alpha 0..1 (cheap transparency, G4)
void fillCircleDither(Canvas& g, int cx, int cy, int r, uint16_t col, float alpha);
// horizontal line with an ordered-dithered colour (r,g,b 0..255 as floats):
// smooth gradients in 16-bit colour, no banding (G3)
void hlineDither(Canvas& g, int y, int x0, int x1, float r, float gg, float b);
// darkens every other line (old CRT look, M5Stick option)
void scanlines(Canvas& g);
// screen-space line drawn with the dither (speed lines)
void lineDither(Canvas& g, int x0, int y0, int x1, int y1, uint16_t col, float alpha);
bool fillPoly3D(Canvas& gfx, const Cam3D& cam, const Vec3* camPts, int n, uint16_t col);
// G6: the same, see-through (ordered dither, alpha 0..1)
bool fillPoly3DDither(Canvas& g, const Cam3D& cam, const Vec3* pts, int n, uint16_t col, float alpha);
// G6: light added to what is already drawn (headlights, light pools)
bool fillPoly3DAdd(Canvas& g, const Cam3D& cam, const Vec3* pts, int n, uint16_t light);
void fillCircleAdd(Canvas& g, int cx, int cy, int r, uint16_t light);
// Draws a camera-space line (clipped against the near plane).
void line3D(Canvas& gfx, const Cam3D& cam, Vec3 a, Vec3 b, uint16_t col);

// ------------------------------------------------------------ car
struct CarPose {
  float x = 0, z = 0;     // ground position (2D world x, y)
  float heading = 0;      // 2D heading
  float roll = 0;         // body lean (radians)
  float steer = 0;        // front wheel angle (radians, + = right)
  float scale = 1;        // mesh units -> world units (mesh is ~4.2 long)
  float lift = 0;         // extra height (suspension bob)
};

struct CarPaint {
  uint8_t body[3] = {255, 104, 10};   // street orange
  uint8_t vinyl[3] = {10, 210, 255};  // neon cyan
};

namespace car3d {
void build();                         // default car (CAR_MODELS[0])
void build(const CarModel& model);    // rebuilds the mesh if the model changed
int triangles();                      // size of the current mesh
int vertices();
// Draws the car (painter's algorithm, flat shading with camera-relative
// lights). reflection = mirrored under the ground plane, darkened.
void draw(Canvas& g, const Cam3D& cam, const CarPose& pose, const CarPaint& paint, bool reflection, const Fog& fog);
// Projects a point given in car mesh coordinates (x fwd, y up, z right).
bool projectLocal(const Cam3D& cam, const CarPose& pose, float mx, float my, float mz, float& sx, float& sy, float& depth);
}  // namespace car3d
