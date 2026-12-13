// =====================================================================
//  DRIFT KING - jogo de drift 2D para M5StickS3
//  O M5Stick cria uma rede Wi-Fi propria e serve um controle virtual.
//  Abra http://192.168.4.1 no celular conectado a essa rede e jogue.
//
//  Bibliotecas: M5Unified (>= 0.2.8, com suporte ao StickS3)
//               WebSockets (Markus Sattler / links2004)
// =====================================================================
#include <Arduino.h>
#include <M5Unified.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <WebSocketsServer.h>
#include <Preferences.h>

#include "game.h"
#include "loading.h"
#include "controller_html.h"

// ------------------------------------------------------------ config
static const char* AP_PASS = "drift1234";   // senha do Wi-Fi (min. 8 caracteres)
static const uint8_t AP_CHANNEL = 6;
static const uint32_t INPUT_TIMEOUT_MS = 400;  // sem pacotes -> solta os pedais
static const uint32_t TELEMETRY_MS = 100;

// ------------------------------------------------------------ globals
static IPAddress apIP(192, 168, 4, 1);
static DNSServer dns;
static WebServer http(80);
static WebSocketsServer ws(81);
static Preferences prefs;

static M5Canvas canvas(&M5.Display);
static Game game;
static NetStatus net;
static char ssid[24];
static char ipStr[16] = "192.168.4.1";

static Input input;
static uint32_t lastInputMs = 0;
static volatile bool startRequested = false;
static int controllers = 0;
static bool soundOn = true;
static bool showFps = false;  // segure o botao B para mostrar

// ------------------------------------------------------------ sound
static void beep(float freq, uint32_t ms) {
  if (soundOn) M5.Speaker.tone(freq, ms);
}

// ------------------------------------------------------------ websocket
static void parseInput(const char* s) {
  // "i,<steer -100..100>,<throttle 0..100>,<brake 0..100>,<handbrake 0|1>"
  int st = 0, th = 0, br = 0, hb = 0;
  if (sscanf(s, "i,%d,%d,%d,%d", &st, &th, &br, &hb) == 4) {
    input.steer = constrain(st, -100, 100) / 100.0f;
    input.throttle = constrain(th, 0, 100) / 100.0f;
    input.brake = constrain(br, 0, 100) / 100.0f;
    input.handbrake = hb != 0;
    lastInputMs = millis();
  }
}

static void onWsEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
  switch (type) {
    case WStype_CONNECTED:
      controllers = ws.connectedClients();
      beep(1200, 60);
      break;
    case WStype_DISCONNECTED:
      controllers = ws.connectedClients();
      break;
    case WStype_TEXT: {
      char buf[48];
      size_t n = length < sizeof(buf) - 1 ? length : sizeof(buf) - 1;
      memcpy(buf, payload, n);
      buf[n] = 0;
      if (buf[0] == 'i') parseInput(buf);
      else if (strcmp(buf, "start") == 0) startRequested = true;
      break;
    }
    default:
      break;
  }
}

static void sendTelemetry() {
  char buf[160];
  int n = snprintf(buf, sizeof(buf),
                   "{\"t\":\"s\",\"st\":%d,\"sc\":%lu,\"pd\":%lu,\"m\":%d,\"sp\":%d,\"lap\":%d,\"laps\":%d,"
                   "\"tm\":%lu,\"bl\":%lu,\"hi\":%lu,\"dr\":%d}",
                   (int)game.state(), (unsigned long)game.score(), (unsigned long)game.pending(), game.mult(),
                   game.speedKmh(), game.lap(), Game::LAPS, (unsigned long)game.raceMs(),
                   (unsigned long)game.bestLapMs(), (unsigned long)game.highScore(), game.drifting() ? 1 : 0);
  ws.broadcastTXT(buf, n);
}

static void sendEvent(const char* name, uint32_t value) {
  char buf[64];
  int n = snprintf(buf, sizeof(buf), "{\"t\":\"e\",\"e\":\"%s\",\"v\":%lu}", name, (unsigned long)value);
  ws.broadcastTXT(buf, n);
}

// ------------------------------------------------------------ http
static void handleRoot() {
  http.sendHeader("Cache-Control", "no-cache");
  http.send_P(200, "text/html", CONTROLLER_HTML);
}

static void handleRedirect() {
  // captive portal: qualquer URL leva ao controle
  http.sendHeader("Location", String("http://") + ipStr + "/", true);
  http.send(302, "text/plain", "");
}

static void setupNetwork() {
  uint8_t mac[6];
  WiFi.mode(WIFI_AP);
  WiFi.softAPmacAddress(mac);
  snprintf(ssid, sizeof(ssid), "DriftKing-%02X%02X", mac[4], mac[5]);
  WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0));
  WiFi.softAP(ssid, AP_PASS, AP_CHANNEL, 0, 4);
  WiFi.setSleep(false);  // menor latencia
  snprintf(ipStr, sizeof(ipStr), "%s", WiFi.softAPIP().toString().c_str());

  dns.setErrorReplyCode(DNSReplyCode::NoError);
  dns.start(53, "*", apIP);

  http.on("/", handleRoot);
  http.on("/index.html", handleRoot);
  http.onNotFound(handleRedirect);
  http.begin();

  ws.begin();
  ws.onEvent(onWsEvent);
  ws.enableHeartbeat(2000, 1500, 2);  // detecta celular que sumiu

  net.ssid = ssid;
  net.pass = AP_PASS;
  net.ip = ipStr;
}

// ------------------------------------------------------------ game glue
static void handleEvents() {
  uint16_t ev = game.takeEvents();
  if (!ev) return;
  if (ev & (1 << EV_COUNT)) { beep(880, 120); sendEvent("count", 0); }
  if (ev & (1 << EV_GO)) { beep(1760, 300); sendEvent("go", 0); }
  if (ev & (1 << EV_MULT)) { beep(1400 + game.mult() * 150, 40); sendEvent("mult", game.mult()); }
  if (ev & (1 << EV_BANK)) { beep(2093, 90); sendEvent("bank", game.lastBank()); }
  if (ev & (1 << EV_WIPE)) { beep(160, 250); sendEvent("wipe", 0); }
  if (ev & (1 << EV_CRASH)) { beep(110, 120); sendEvent("crash", 0); }
  if (ev & (1 << EV_LAP)) { beep(1568, 150); sendEvent("lap", game.lap()); }
  if (ev & (1 << EV_FINISH)) {
    beep(2637, 400);
    sendEvent("finish", game.score());
    if (game.newHigh()) prefs.putUInt("hiscore", game.highScore());
  }
}

// ------------------------------------------------------------ boot / loading
// Tela de carregamento 3D que acompanha as etapas reais da inicializacao.
// Botao A pula a animacao.
static LoadingScreen loading;
static bool netUp = false;

static void bootSequence() {
  loading.begin();
  const uint32_t t0 = millis();
  float shown = 0;
  bool skip = false;
  int revStep = 0;
  uint32_t lastRev = 0;

  // anima a barra ate `target` mostrando `msg` por pelo menos `minMs`
  auto animate = [&](float target, const char* msg, uint32_t minMs, bool rev) {
    uint32_t start = millis(), last = start;
    for (;;) {
      M5.update();
      if (M5.BtnA.wasClicked()) skip = true;
      if (netUp) { dns.processNextRequest(); http.handleClient(); ws.loop(); }
      uint32_t now = millis();
      float dt = (now - last) * 0.001f;
      last = now;
      shown += (target - shown) * (skip ? 1.0f : (dt * 4.0f > 1 ? 1 : dt * 4.0f));
      if (rev && now - lastRev > 90) {  // motor acelerando
        lastRev = now;
        beep(90 + (revStep % 12) * 28 + (revStep / 12) * 60, 80);
        revStep++;
      }
      loading.render(canvas, (now - t0) * 0.001f, shown, msg);
      canvas.pushSprite(0, 0);
      if ((skip || now - start >= minMs) && target - shown < 0.01f) break;
    }
  };

  animate(0.10f, "Ligando o motor", 700, false);
  prefs.begin("driftking", false);
  soundOn = prefs.getBool("sound", true);
  game.begin(prefs.getUInt("hiscore", 0));
  animate(0.35f, "Montando a pista", 800, false);
  setupNetwork();
  netUp = true;
  animate(0.65f, "Criando rede Wi-Fi", 900, false);
  animate(0.92f, "Aquecendo os pneus", 1300, true);
  beep(1760, 120);
  animate(1.00f, "Pronto!", 600, false);
}

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  M5.Display.setRotation(1);  // paisagem 240x135
  M5.Display.setBrightness(160);
  M5.Speaker.setVolume(110);

  canvas.setColorDepth(16);
  canvas.setPsram(false);
  if (!canvas.createSprite(M5.Display.width(), M5.Display.height())) {
    M5.Display.println("sem memoria para o sprite");
  }

  bootSequence();
}

void loop() {
  M5.update();
  dns.processNextRequest();
  http.handleClient();
  ws.loop();

  uint32_t now = millis();
  net.stations = WiFi.softAPgetStationNum();
  net.controller = controllers > 0;

  // ---- botoes do M5Stick
  if (M5.BtnA.wasClicked()) startRequested = true;
  if (M5.BtnA.wasHold()) game.toTitle();
  if (M5.BtnB.wasHold()) showFps = !showFps;
  if (M5.BtnB.wasClicked()) {
    soundOn = !soundOn;
    prefs.putBool("sound", soundOn);
    if (soundOn) M5.Speaker.tone(1500, 80);
  }

  if (startRequested) {
    startRequested = false;
    game.start();
  }

  // ---- seguranca: sem pacotes recentes -> solta tudo
  Input in = input;
  if (now - lastInputMs > INPUT_TIMEOUT_MS) in = Input();

  // ---- pausa se o controle cair no meio da corrida
  if (!net.controller && (game.state() == ST_RACE || game.state() == ST_COUNTDOWN)) game.pause(true);
  else if (net.controller && game.state() == ST_PAUSED) game.pause(false);

  // ---- fisica com passo fixo de 1/120 s
  static uint32_t lastUs = micros();
  static float acc = 0;
  uint32_t us = micros();
  float frame = (us - lastUs) * 1e-6f;
  lastUs = us;
  if (frame > 0.1f) frame = 0.1f;
  acc += frame;
  const float STEP = 1.0f / 120.0f;
  while (acc >= STEP) {
    game.update(STEP, in);
    acc -= STEP;
  }
  handleEvents();

  // ---- telemetria para o celular
  static uint32_t lastTel = 0;
  if (now - lastTel >= TELEMETRY_MS) {
    lastTel = now;
    sendTelemetry();
  }

  // ---- desenho
  game.render(canvas, net);
  if (showFps) {
    static uint32_t fpsT = 0, frames = 0, fps = 0;
    frames++;
    if (now - fpsT >= 1000) { fps = frames; frames = 0; fpsT = now; }
    char b[12];
    snprintf(b, sizeof b, "%lu fps", (unsigned long)fps);
    canvas.setFont(&fonts::Font0);
    canvas.setTextDatum(textdatum_t::bottom_center);
    canvas.setTextColor(TFT_YELLOW, TFT_BLACK);
    canvas.drawString(b, canvas.width() / 2, canvas.height() - 1);
  }
  canvas.pushSprite(0, 0);
}
