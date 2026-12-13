// Physics 2.0 checks (MECANICAS.md F1), car in empty space, assists off:
//  (a)  entering fast with full steer (no handbrake) starts a drift
//  (b1) holding a drift with no counter-steer spins the car
//  (b2) with counter-steer + throttle the angle is held, speed is kept
//  (c)  letting go of everything straightens the car in < 1 s
//  (e)  a gentle corner does not slide
//  (f)  the beginner assist keeps the car from spinning
#include "game.h"
#include <cstdio>
#include <cmath>

static Game game;
static const float DT = 1.0f / 120.0f;
static int fails = 0;
static void check(bool ok, const char* msg) { printf("%s %s\n", ok ? "ok  " : "FAIL", msg); if (!ok) fails++; }

static Car& setup(float speed, int assist) {
  game.begin(0);
  game.noWalls = true;
  game.setPhysics(1);
  game.setAssist(assist);
  Car& c = game.testCar();
  c = Car();
  c.vel = V2(speed, 0);
  c.speed = speed;
  return c;
}
static float signedSlip(const Car& c) {
  float ch = cosf(c.heading), sh = sinf(c.heading);
  float fwd = c.vel.x * ch + c.vel.y * sh, lat = -c.vel.x * sh + c.vel.y * ch;
  return atan2f(lat, fabsf(fwd));
}
// kicks the car into a drift with the handbrake
static void kick() {
  Input in; in.throttle = 1; in.steer = 1; in.handbrake = true;
  for (int i = 0; i < 30; i++) game.testStep(in, DT);
}

int main() {
  char msg[200];
  const float D = 57.3f;
  {
    Car& c = setup(165, 0);
    Input in; in.throttle = 1; in.steer = 1;
    float m = 0;
    for (int i = 0; i < 120; i++) { game.testStep(in, DT); m = fmaxf(m, c.slip); }
    snprintf(msg, sizeof msg, "(a)  esterco total a 165 sem freio de mao: deriva max %.0f graus (precisa > 15)", m * D);
    check(m * D > 15, msg);
  }
  {
    Car& c = setup(160, 0);
    kick();
    Input in; in.throttle = 0.8f; in.steer = 1;
    float m = 0;
    for (int i = 0; i < 240; i++) { game.testStep(in, DT); m = fmaxf(m, c.slip); }
    snprintf(msg, sizeof msg, "(b1) sem contra-esterco: deriva max %.0f graus (precisa rodar > 80)", m * D);
    check(m * D > 80, msg);
  }
  {
    Car& c = setup(160, 0);
    kick();
    const float T = -0.6f;  // aim: ~34 degrees
    float lo = 9, hi = 0;
    int held = 0;
    for (int i = 0; i < 300; i++) {
      float s = signedSlip(c);
      Input k;
      k.steer = fmaxf(-1, fminf(1, 2.5f * (s - T) - 0.25f * c.yawRate));
      k.throttle = fmaxf(0, fminf(1, 0.6f + 1.5f * (s - T)));
      game.testStep(k, DT);
      if (i > 90) { lo = fminf(lo, c.slip); hi = fmaxf(hi, c.slip); held += c.drifting; }
    }
    snprintf(msg, sizeof msg, "(b2) com contra-esterco: deriva entre %.0f e %.0f graus, %.0f km/h, drift %d/209 quadros",
             lo * D, hi * D, c.speed * 0.94f, held);
    check(lo * D > 18 && hi * D < 55 && c.speed > 100 && held > 200, msg);
  }
  {
    Car& c = setup(160, 0);
    kick();
    Input z;
    float t = -1, ov = 0;
    for (int i = 0; i < 180; i++) {
      game.testStep(z, DT);
      float s = fabsf(signedSlip(c));
      if (t < 0 && s < 0.1f) t = i * DT;
      if (t >= 0) ov = fmaxf(ov, s * D);
    }
    snprintf(msg, sizeof msg, "(c)  soltando tudo: reto em %.2f s (precisa < 1), sobra %.0f graus", t, ov);
    check(t >= 0 && t < 1.0f && ov < 12, msg);
  }
  {
    Car& c = setup(150, 0);
    Input in; in.steer = 0.3f; in.throttle = 0.6f;
    float m = 0;
    for (int i = 0; i < 180; i++) { game.testStep(in, DT); m = fmaxf(m, c.slip); }
    snprintf(msg, sizeof msg, "(e)  curva suave: deriva max %.1f graus (precisa < 9)", m * D);
    check(m * D < 9, msg);
  }
  {
    Car& c = setup(160, 2);
    kick();
    Input in; in.throttle = 0.8f; in.steer = 0.5f;
    float m = 0;
    for (int i = 0; i < 240; i++) { game.testStep(in, DT); m = fmaxf(m, c.slip); }
    snprintf(msg, sizeof msg, "(f)  ajuda iniciante: deriva max %.0f graus (precisa < 70)", m * D);
    check(m * D < 70, msg);
  }
  {
    // M3: the same drift at 30 degrees is worth more per metre than at 70
    float p30 = Game::pointsPerPx(30, 120), p70 = Game::pointsPerPx(70, 120);
    float p8 = Game::pointsPerPx(8, 120), pslow = Game::pointsPerPx(35, 50), pfast = Game::pointsPerPx(35, 150);
    snprintf(msg, sizeof msg, "(m3) pontos por px: 30g %.2f > 70g %.2f, 8g = %.2f, 50 km/h %.2f < 150 km/h %.2f", p30, p70, p8, pslow, pfast);
    check(p30 > p70 && p8 == 0 && pfast > pslow * 2, msg);
  }
  printf(fails ? "FISICA: %d FALHAS\n" : "FISICA OK\n", fails);
  return fails ? 1 : 0;
}
