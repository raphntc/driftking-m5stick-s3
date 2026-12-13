// DriftKing - boot / loading screen: a real-time 3D low-poly drift car
// (software rasterised, flat shaded, painter's algorithm) on a neon-lit,
// wet night street, with smoke, speed lines and a slanted loading bar.
#pragma once
#include "gfx.h"

class LoadingScreen {
 public:
  void begin();  // builds the car mesh (call once)
  // t: seconds since the screen appeared, progress: 0..1, status: short text
  void render(Canvas& g, float t, float progress, const char* status);
  // where the car sits, as fractions of the screen (defaults fit 240x135);
  // used by tools/banner to frame the README banner
  void setFraming(float cxF, float cyF, float focalF) { fcx = cxF; fcy = cyF; ffocal = focalF; }

 private:
  void drawBackground(Canvas& g, float t, int horizon);
  void drawCar(Canvas& g, float t, bool reflection);
  void drawGlow(Canvas& g);
  void updateSmoke(float t);
  void drawSmoke(Canvas& g);
  void drawUi(Canvas& g, float t, float progress, const char* status);

  int w = 240, h = 135;
  float fcx = 0.58f, fcy = 0.55f, ffocal = 0.72f;
  float lastT = 0;
  // camera / projection state for the current frame
  float yaw = 0, roll = 0, camH = 1.55f, camD = 5.6f, focal = 150;
  float cx = 132, cy = 76;
  int groundY = 50;
  // projected helpers filled by drawCar()
  float rearL[2] = {0, 0}, rearR[2] = {0, 0}, backDir[2] = {-1, 0};
  float glowX = 120, glowY = 100, glowRx = 60, glowRy = 12;

  struct Puff { float x, y, vx, vy, r, life; };
  static const int MAX_PUFF = 26;
  Puff puff[MAX_PUFF];
  int puffHead = 0;
  float puffAcc = 0;
};
