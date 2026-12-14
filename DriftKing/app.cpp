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
#include <LittleFS.h>

#include "game.h"
#include "career.h"
#include "loading.h"
#include "controller_html.h"
#include "chip.h"
#include "engine.h"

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

// Envio da tela por DMA, sem travar o processador:
//  - buffer duplo: desenha num sprite enquanto o DMA envia o outro;
//  - buffer unico (se faltar RAM): o DMA envia enquanto a rede e a fisica
//    rodam, e o jogo so espera antes de comecar a desenhar de novo.
static M5Canvas canvasBuf[2] = {M5Canvas(&M5.Display), M5Canvas(&M5.Display)};
static int curBuf = 0;
static bool dmaOn = false;    // DMA em uso (sempre que o barramento foi reservado)
static bool dualBuf = false;  // segundo buffer alocado
static const uint32_t MIN_FREE_HEAP = 48 * 1024;  // folga para Wi-Fi/servidor
#define canvas (canvasBuf[curBuf])
static Game game;
static NetStatus net;
static char ssid[24];
static char ipStr[16] = "192.168.4.1";

static Input input;
static uint32_t lastInputMs = 0;
static volatile bool startRequested = false;
static int shotClient = -1;  // G11: o celular pediu a foto do proximo quadro
static int controllers = 0;
static bool soundOn = true;
static bool showFps = false;  // segure o botao B para mostrar

// ------------------------------------------------------------ profiler
// Media de cada etapa do quadro numa janela de 500 ms (mostrada no M5Stick
// com o botao B segurado e enviada ao celular como {"t":"p",...}).
struct PerfWin {
  uint32_t sum[PF_COUNT] = {};
  uint32_t frames = 0, maxFrame = 0, t0 = 0;
  // resultado da ultima janela
  float avg[PF_COUNT] = {};
  float fps = 0, frameMs = 0, maxMs = 0;
} perf;
static uint32_t psramBytes = 0;

// Qualidade automatica (G3): se o quadro passa de ~36 ms (menos de 28 fps)
// por 1 s, encurta a distancia de visao; se sobra tempo por 4 s, aumenta.
static bool autoQ = true;
static void autoQuality() {
  static int slow = 0, fast = 0;
  if (!autoQ || game.state() != ST_RACE) { slow = fast = 0; return; }
  if (perf.frameMs > 36.0f) { slow++; fast = 0; }
  else if (perf.frameMs < 26.0f) { fast++; slow = 0; }
  else { slow = fast = 0; }
  if (slow >= 2 && game.getQuality() > 0) { game.setQuality(game.getQuality() - 1); slow = 0; }
  if (fast >= 8 && game.getQuality() < 2) { game.setQuality(game.getQuality() + 1); fast = 0; }
}

static void perfFrameEnd(uint32_t frameUs) {
  for (int i = 0; i < PF_COUNT; i++) perf.sum[i] += dkProf.us[i];
  dkProf.clear();
  perf.frames++;
  if (frameUs > perf.maxFrame) perf.maxFrame = frameUs;
  uint32_t now = millis();
  if (now - perf.t0 >= 500) {
    float n = perf.frames ? perf.frames : 1;
    for (int i = 0; i < PF_COUNT; i++) { perf.avg[i] = perf.sum[i] / n / 1000.0f; perf.sum[i] = 0; }
    perf.fps = perf.frames * 1000.0f / (now - perf.t0);
    perf.frameMs = perf.fps > 0 ? 1000.0f / perf.fps : 0;
    perf.maxMs = perf.maxFrame / 1000.0f;
    perf.frames = 0; perf.maxFrame = 0; perf.t0 = now;
    autoQuality();
  }
}

// Envia o quadro pronto para a tela e troca de buffer.
static void present() {
  if (dmaOn) {
    if (dualBuf) {
      M5.Display.waitDMA();  // o quadro anterior terminou de sair?
      dkProf.mark(PF_WAIT);
    }
    M5.Display.pushImageDMA(0, 0, canvas.width(), canvas.height(), (const lgfx::swap565_t*)canvas.getBuffer());
    if (dualBuf) curBuf ^= 1;
  } else {
    canvas.pushSprite(0, 0);
  }
  dkProf.mark(PF_PUSH);
}

// Antes de desenhar: com buffer unico, espera o DMA soltar o sprite.
static void beginDraw() {
  if (dmaOn && !dualBuf) {
    M5.Display.waitDMA();
    dkProf.mark(PF_WAIT);
  }
}

// Depois que o Wi-Fi subiu: tenta o segundo buffer se sobrar RAM.
static void tryDualBuffer() {
  const uint32_t need = (uint32_t)M5.Display.width() * M5.Display.height() * 2;
  if (ESP.getMaxAllocHeap() >= need && ESP.getFreeHeap() >= need + MIN_FREE_HEAP) {
    canvasBuf[1].setColorDepth(16);
    canvasBuf[1].setPsram(false);
    if (M5.Display.width() && canvasBuf[1].createSprite(M5.Display.width(), M5.Display.height())) {
      M5.Display.waitDMA();
      dualBuf = true;
    }
  }
  Serial.printf("DriftKing: DMA %s, buffer %s, PSRAM %lu bytes, heap livre %lu\n", dmaOn ? "sim" : "nao",
                dualBuf ? "duplo" : "unico", (unsigned long)psramBytes, (unsigned long)ESP.getFreeHeap());
}

static void drawPerfOverlay() {
  static const char* const NAMES[PF_COUNT] = {"ceu", "chao", "obj", "fx", "hud", "fis", "rede", "esp", "env"};
  canvas.fillRect(0, 0, 240, 42, TFT_BLACK);
  canvas.setFont(&fonts::Font0);
  canvas.setTextDatum(textdatum_t::top_left);
  canvas.setTextColor(TFT_YELLOW);
  char b[64];
  snprintf(b, sizeof b, "%.1f fps  quadro %.1fms  pior %.1fms", perf.fps, perf.frameMs, perf.maxMs);
  canvas.drawString(b, 2, 1);
  canvas.setTextColor(TFT_WHITE);
  for (int row = 0; row < 2; row++) {
    int n = 0;
    b[0] = 0;
    for (int i = row * 5; i < (row + 1) * 5 && i < PF_COUNT; i++)
      n += snprintf(b + n, sizeof b - n, "%s %.1f ", NAMES[i], perf.avg[i]);
    canvas.drawString(b, 2, 11 + row * 10);
  }
  canvas.setTextColor(TFT_CYAN);
  snprintf(b, sizeof b, "DMA %s %s PSRAM %luKB RAM %luKB", dmaOn ? "sim" : "nao", dualBuf ? "x2" : "x1",
           (unsigned long)(psramBytes / 1024), (unsigned long)(ESP.getFreeHeap() / 1024));
  canvas.drawString(b, 2, 31);
}

// ------------------------------------------------------------ recordes
// Um recorde de pontos e de volta por mapa e modo: chaves "hs_<mapa>_<modo>"
// e "bl_<mapa>_<modo>" no Preferences. O recorde antigo ("hiscore") vira o do
// primeiro mapa/modo na primeira vez.
static uint32_t recordLapMs = 0;
static void recKey(char* k, size_t n, const char* pre) {
  snprintf(k, n, "%s_%s_%s", pre, game.trackInfo().id, game.modeInfo().id);
}
static void loadTop();
static void loadGhost();
static void loadRecords() {
  char k[16];
  recKey(k, sizeof k, "hs");
  uint32_t hs = 0;
  if (prefs.isKey(k)) hs = prefs.getUInt(k, 0);
  else if (game.trackIndex() == 0 && game.modeIndex() == 0) hs = prefs.getUInt("hiscore", 0);
  game.setHighScore(hs);
  recKey(k, sizeof k, "bl");
  recordLapMs = prefs.getUInt(k, 0);
  loadTop();
  loadGhost();
}
// TOP 10 do mapa/modo: chave "t_<mapa>_<modo>" (bytes)
static void loadTop() {
  char k[16];
  recKey(k, sizeof k, "t");
  game.top = TopTable();
  if (prefs.getBytesLength(k) == sizeof(TopTable)) prefs.getBytes(k, &game.top, sizeof(TopTable));
  if (game.top.n > 10) game.top = TopTable();
}
static void saveTop() {
  char k[16];
  recKey(k, sizeof k, "t");
  prefs.putBytes(k, &game.top, sizeof(TopTable));
  game.topChanged = false;
}
// Fantasma do Drift Solo (M7): melhor corrida por mapa/modo em LittleFS,
// arquivo "/g_<mapa>_<modo>.bin" = pontos (4 bytes) + amostras de 6 bytes.
static bool fsOk = false;
static void ghostPath(char* p, size_t n) { snprintf(p, n, "/g_%s_%s.bin", game.trackInfo().id, game.modeInfo().id); }
static void loadGhost() {
  game.setGhost(nullptr, 0, 0);
  if (!fsOk || !game.modeInfo().ghost) return;
  char p[32];
  ghostPath(p, sizeof p);
  File f = LittleFS.open(p, "r");
  if (!f) return;
  uint32_t score = 0;
  static GhostSample tmp[GHOST_MAX];
  int n = 0;
  if (f.read((uint8_t*)&score, 4) == 4) n = f.read((uint8_t*)tmp, sizeof(tmp)) / sizeof(GhostSample);
  f.close();
  game.setGhost(tmp, n, score);
}
static void saveGhost() {
  if (!fsOk) return;
  int n;
  uint32_t score;
  const GhostSample* s = game.ghostData(n, score);
  char p[32];
  ghostPath(p, sizeof p);
  File f = LittleFS.open(p, "w");
  if (!f) return;
  f.write((const uint8_t*)&score, 4);
  f.write((const uint8_t*)s, n * sizeof(GhostSample));
  f.close();
}
// estrelas do Drift Solo: "s_<mapa>" = melhor numero de estrelas (0..3)
static int starsOf(int track) {
  char k[16];
  snprintf(k, sizeof k, "s_%s", TRACKS[track].id);
  return prefs.getUChar(k, 0);
}
static void saveStars() {
  int st = game.runStars();
  if (st <= starsOf(game.trackIndex())) return;
  char k[16];
  snprintf(k, sizeof k, "s_%s", game.trackInfo().id);
  prefs.putUChar(k, st);
}

static void saveLapRecord() {
  uint32_t b = game.bestLapMs();
  if (b == 0 || (recordLapMs && b >= recordLapMs)) return;
  recordLapMs = b;
  char k[16];
  recKey(k, sizeof k, "bl");
  prefs.putUInt(k, b);
}

// ------------------------------------------------------------ sound
static bool musicM5 = true;     // chiptune no modo atracao e vinhetas
static bool phoneMusic = false; // o celular ja esta tocando a trilha: o M5Stick nao toca a do menu
static ChipPlayer chip;
static void beep(float freq, uint32_t ms) {
  if (soundOn) M5.Speaker.tone(freq, ms, 0);
}
static void chipTone(float freq, uint32_t ms, int ch) {
  if (soundOn && musicM5) M5.Speaker.tone(freq, ms, ch);
}
static void jingle(int id) {
  if (soundOn && musicM5) chip.play(id, millis());
}
// som do motor (Parte 14): 0 desligado, 1 no M5Stick, 2 no celular, 3 nos dois
static uint8_t engMode = 1;
static EngineSound engine;
static const uint8_t CH_ENG = 3, CH_TYRE = 4, CH_POP = 5;  // os canais 0..2 sao dos bipes e do chiptune
static void engineUpdate(float dt) {
  static bool on = false;
  bool want = soundOn && (engMode & 1) && game.state() != ST_TITLE && !game.replaying();
  if (!want) {
    if (on) { M5.Speaker.stop(CH_ENG); M5.Speaker.stop(CH_TYRE); M5.Speaker.stop(CH_POP); on = false; engine.reset(); }
    return;
  }
  on = true;
  EngineIn ei;
  game.engineInput(ei);
  EngineOut eo = engine.step(ei, dt);
  M5.Speaker.setChannelVolume(CH_ENG, eo.engVol / 2);  // o motor fica por baixo dos bipes
  M5.Speaker.tone(eo.engHz, 200, CH_ENG, true, ENGINE_WAVE, sizeof ENGINE_WAVE);
  if (eo.tyreVol) {
    M5.Speaker.setChannelVolume(CH_TYRE, eo.tyreVol / 3);
    M5.Speaker.tone(eo.tyreHz, 120, CH_TYRE, true);
  } else {
    M5.Speaker.stop(CH_TYRE);
  }
  if (eo.popHz > 0) {
    M5.Speaker.setChannelVolume(CH_POP, 200);
    M5.Speaker.tone(eo.popHz, eo.popMs, CH_POP, true, POP_WAVE, sizeof POP_WAVE);
  }
}

// musica do modo atracao: toca na tela inicial e para ao sair dela
static void musicUpdate() {
  uint32_t now = millis();
  bool title = game.state() == ST_TITLE;
  bool want = title && soundOn && musicM5 && !(phoneMusic && controllers > 0);
  if (want && !chip.playing()) chip.play(SONG_ATTRACT, now);
  if (chip.playing() && chip.current() == SONG_ATTRACT && !want) {
    chip.stop();
    M5.Speaker.stop(1);
    M5.Speaker.stop(2);
  }
  chip.update(now);
}

// ------------------------------------------------------------ websocket
static void parseInput(const char* s) {
  // "i,<steer -100..100>,<throttle 0..100>,<brake 0..100>,<handbrake 0|1>[,<nitro 0|1>]"
  int st = 0, th = 0, br = 0, hb = 0, nt = 0;
  if (sscanf(s, "i,%d,%d,%d,%d,%d", &st, &th, &br, &hb, &nt) >= 4) {
    input.nitro = nt != 0;
    input.steer = constrain(st, -100, 100) / 100.0f;
    input.throttle = constrain(th, 0, 100) / 100.0f;
    input.brake = constrain(br, 0, 100) / 100.0f;
    input.handbrake = hb != 0;
    lastInputMs = millis();
  }
}

// Pacote binario de 6 bytes: 'I', seq, volante (int8 -100..100),
// acelerador (0..100), freio (0..100), bits (bit0 = freio de mao, bit1 = nitro).
static uint32_t pktCount = 0, pktRate = 0, pktWinMs = 0;
static void parseBinary(const uint8_t* p, size_t n) {
  if (n < 6 || p[0] != 'I') return;
  int st = (int8_t)p[2];
  input.steer = constrain(st, -100, 100) / 100.0f;
  input.throttle = (p[3] > 100 ? 100 : p[3]) / 100.0f;
  input.brake = (p[4] > 100 ? 100 : p[4]) / 100.0f;
  input.handbrake = (p[5] & 1) != 0;
  input.nitro = (p[5] & 2) != 0;
  lastInputMs = millis();
  pktCount++;
}

static void sendConfig();
static void sendTop();
static void sendCatalog();
static bool mapDirty = true;  // mandar o mini-mapa (Ct3) na proxima telemetria
static void careerCommand(const char* b);
static void careerImport(uint8_t num, const uint8_t* hex, size_t len);
static void careerExport(uint8_t num);
static void leaveCareer();
// the paint chosen in the garage for the current car (if any)
static void loadPaint() {
  if (prefs.getUChar("ptc", 255) != game.carIndex() || prefs.getBytesLength("pt") != sizeof(CarPaint)) return;
  CarPaint p;
  prefs.getBytes("pt", &p, sizeof(CarPaint));
  if (p.pattern < PT_COUNT) game.setPaint(p);
}

// ---- Parte 15 · Mp9/Mp10: os mapas feitos no aparelho
// apaga recordes, TOP 10, estrelas e fantasmas de um mapa (a pista mudou)
static void clearRecords(int track) {
  char k[24];
  const char* id = TRACKS[track].id;
  for (int m = 0; m < NUM_MODES; m++) {
    static const char* PRE[3] = {"hs", "bl", "t"};
    for (const char* pre : PRE) {
      snprintf(k, sizeof k, "%s_%s_%s", pre, id, MODES[m].id);
      if (strlen(k) < 16 && prefs.isKey(k)) prefs.remove(k);
    }
    snprintf(k, sizeof k, "/g_%s_%s.bin", id, MODES[m].id);
    if (fsOk && LittleFS.exists(k)) LittleFS.remove(k);
  }
  snprintf(k, sizeof k, "s_%s", id);
  if (prefs.isKey(k)) prefs.remove(k);
  if (game.trackIndex() == track) loadRecords();
}
// a Pista do Dia da data do celular: so na tela de titulo (no meio de uma
// corrida fica para depois); o recorde e do dia, entao zera quando muda
static uint32_t dayPending = 0;
static void applyDay(uint32_t ymd) {
  if (ymd < 20000101 || ymd > 29991231) return;
  if (game.state() != ST_TITLE) { dayPending = ymd; return; }
  dayPending = 0;
  if (ymd == game.dailyDate() || !game.makeDaily(ymd)) return;
  if (prefs.getUInt("dday", 0) != ymd) {
    prefs.putUInt("dday", ymd);
    clearRecords(TRACK_DAILY);
  }
  sendCatalog();
  mapDirty = true;
}
// Sua Rua: "rua,x,y,x,y,..." em metros (o celular ja simplificou a rota)
static void streetCommand(uint8_t num, const uint8_t* payload, size_t length) {
  static char b[1200];
  static int16_t pts[GEN_MAXC][2];
  size_t n = length < sizeof(b) - 1 ? length : sizeof(b) - 1;
  memcpy(b, payload, n);
  b[n] = 0;
  int np = 0;
  char* p = b + 4;
  while (*p && np < GEN_MAXC) {
    long x = strtol(p, &p, 10);
    if (*p != ',') break;
    long y = strtol(p + 1, &p, 10);
    pts[np][0] = (int16_t)(x < -30000 ? -30000 : x > 30000 ? 30000 : x);
    pts[np][1] = (int16_t)(y < -30000 ? -30000 : y > 30000 ? 30000 : y);
    np++;
    if (*p == ',') p++;
  }
  bool ok = false;
  const char* why = "";
  if (game.state() != ST_TITLE) why = "termine a corrida antes";
  else if (np < 4) why = "rota curta demais";
  else if (!(ok = game.makeStreet(pts, np))) why = "a rota nao vira uma volta (se cruza ou e estreita)";
  if (ok) {
    prefs.putBytes("rua", pts, np * 4);
    clearRecords(TRACK_STREET);
    sendCatalog();
    mapDirty = true;
  }
  char out[160];
  int k = snprintf(out, sizeof out, "{\"t\":\"rua\",\"ok\":%d,\"n\":%d,\"cl\":%d,\"zn\":%d,\"why\":\"%s\"}", ok ? 1 : 0, np,
                   TRACKS[TRACK_STREET].nclips, TRACKS[TRACK_STREET].nzones, why);
  ws.sendTXT(num, out, k);
}

static void onWsEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
  switch (type) {
    case WStype_CONNECTED:
      controllers = ws.connectedClients();
      beep(1200, 60);
      sendConfig();
      sendCatalog();
      sendTop();
      mapDirty = true;
      break;
    case WStype_DISCONNECTED:
      controllers = ws.connectedClients();
      game.setLookBack(false);
      break;
    case WStype_TEXT: {
      if (length > 4 && memcmp(payload, "rua,", 4) == 0) { streetCommand(num, payload, length); break; }
      if (length > 5 && memcmp(payload, "kimp,", 5) == 0) { careerImport(num, payload + 5, length - 5); break; }  // Ct10
      char buf[48];
      size_t n = length < sizeof(buf) - 1 ? length : sizeof(buf) - 1;
      memcpy(buf, payload, n);
      buf[n] = 0;
      if (buf[0] == 'i') { parseInput(buf); pktCount++; }
      else if (buf[0] == 'p' && buf[1] == ',') {  // ping -> pong com o mesmo id
        char out[40];
        int n2 = snprintf(out, sizeof out, "{\"t\":\"o\",\"v\":%s}", buf + 2);
        ws.sendTXT(num, out, n2);
      }
      else if (strcmp(buf, "start") == 0) startRequested = true;
      else if (strncmp(buf, "day,", 4) == 0) applyDay((uint32_t)strtoul(buf + 4, nullptr, 10));  // Mp9: a data do celular
      else if (strcmp(buf, "replay") == 0) {  // G11: replay do melhor drift (liga/desliga)
        if (game.replaying()) game.replayStop();
        else game.replayStart();
      }
      else if (strncmp(buf, "photo,", 6) == 0) game.photo(buf[6] == '1');  // G11: modo foto
      else if (strcmp(buf, "shot") == 0) shotClient = num;  // G11: manda o quadro
      else if (strcmp(buf, "kexp") == 0) careerExport(num);  // Ct10: backup
      else if (buf[0] == 'k') careerCommand(buf);
      else if (strncmp(buf, "assist,", 7) == 0) {  // ajudas: 0 pro, 1 normal, 2 iniciante
        game.setAssist(atoi(buf + 7));
        prefs.putUChar("assist", game.assist());
        sendConfig();
      }
      else if (strncmp(buf, "ini,", 4) == 0) {  // iniciais do TOP 10
        if (game.enterInitials(buf + 4)) { saveTop(); sendTop(); }
      }
      else if (strcmp(buf, "top") == 0) sendTop();
      else if (strcmp(buf, "cat") == 0) sendCatalog();
      else if (strncmp(buf, "sel,", 4) == 0) {  // sel,<mapa>,<modo>,<carro>
        int t = 0, m = 0, c = 0;
        if (sscanf(buf, "sel,%d,%d,%d", &t, &m, &c) == 3 && (game.state() == ST_TITLE || game.state() == ST_FINISH)) {
          if (game.state() == ST_FINISH) game.toTitle();
          if (game.topChanged) saveTop();
          leaveCareer();  // jogo livre
          bool ok = game.setTrack(t) && game.setMode(m) && game.setCar(c);
          if (ok) {
            if (prefs.getUChar("car", 0) != c) prefs.putUChar("ptc", 255);  // other car: its own paint
            else loadPaint();
            prefs.putUChar("trk", game.trackIndex()); prefs.putUChar("md2", m); prefs.putUChar("car", c);
          }
          loadRecords();
          sendCatalog();
          sendTop();
        }
      }
      else if (strncmp(buf, "pt,", 3) == 0) {  // pt,<carro>,<rrggbb carroceria>,<rrggbb vinil>,<padrao> (garagem)
        unsigned b = 0, v = 0;
        int pat = 0, car = -1;
        if (sscanf(buf, "pt,%d,%6x,%6x,%d", &car, &b, &v, &pat) == 4 && car == game.carIndex() && pat >= 0 && pat < PT_COUNT) {
          CarPaint p;
          p.body[0] = b >> 16; p.body[1] = b >> 8; p.body[2] = b;
          p.vinyl[0] = v >> 16; p.vinyl[1] = v >> 8; p.vinyl[2] = v;
          const CarModel& m = CAR_MODELS[game.carIndex()];
          for (int i = 0; i < 3; i++) p.rim[i] = m.rimCol[i];
          p.pattern = (uint8_t)pat;
          game.setPaint(p);
          prefs.putBytes("pt", &p, sizeof(CarPaint));
          prefs.putUChar("ptc", game.carIndex());
          sendCatalog();
        }
      }
      else if (strcmp(buf, "ptr") == 0) {  // volta a pintura original do carro
        game.setCar(game.carIndex());
        prefs.putUChar("ptc", 255);
        sendCatalog();
      }
      else if (strncmp(buf, "scan,", 5) == 0) {  // filtro de linhas no M5Stick
        game.scanlineFx = buf[5] == '1';
        prefs.putBool("scan", game.scanlineFx);
        sendConfig();
      }
      else if (strncmp(buf, "pm,", 3) == 0) phoneMusic = buf[3] == '1';  // celular tocando musica
      else if (strncmp(buf, "eng,", 4) == 0) {  // som do motor: 0 nenhum, 1 M5Stick, 2 celular, 3 os dois
        engMode = (uint8_t)(atoi(buf + 4) & 3);
        prefs.putUChar("eng", engMode);
        sendConfig();
      }
      else if (strncmp(buf, "mus,", 4) == 0) {  // musica no M5Stick
        musicM5 = buf[4] == '1';
        prefs.putBool("mus", musicM5);
        sendConfig();
      }
      else if (strncmp(buf, "amb,", 4) == 0) {  // amb,<hora 0..3>,<clima 0..2> (Mp5)
        int h = 0, w = 0;
        if (sscanf(buf, "amb,%d,%d", &h, &w) == 2 && game.state() != ST_RACE && game.state() != ST_COUNTDOWN &&
            game.state() != ST_PAUSED) {
          game.setAmbient(h, w);
          prefs.putUChar("hr", game.ambientTod());
          prefs.putUChar("wx", game.ambientWeather());
        }
        sendConfig();
      }
      else if (strncmp(buf, "cam,", 4) == 0) {  // camera: 0 perseguicao, 1 para-choque, 2 de cima (G8)
        game.setCamera(atoi(buf + 4));
        prefs.putUChar("cam", game.camera());
        sendConfig();
      }
      else if (strncmp(buf, "lb,", 3) == 0) game.setLookBack(buf[3] == '1');  // olhar para tras (segurando)
      else if (strncmp(buf, "ai,", 3) == 0) {  // rivais: ai,<nivel 0..2>,<corrida 3..5>,<drift 0..5>
        int lv = 1, ct = 5, dc = -1;
        sscanf(buf + 3, "%d,%d,%d", &lv, &ct, &dc);
        game.setRivals(lv, ct, dc);
        prefs.putUChar("ail", game.rivalLevel());
        prefs.putUChar("aic", game.rivalCount());
        prefs.putUChar("aid", game.driftRivalCount());
        sendConfig();
      }
      else if (strncmp(buf, "phys,", 5) == 0) {  // fisica: 0 classica, 1 = 2.0 (teste A/B)
        game.setPhysics(atoi(buf + 5));
        prefs.putUChar("phys", game.physics());
        sendConfig();
      }
      break;
    }
    case WStype_BIN:
      parseBinary(payload, length);
      break;
    default:
      break;
  }
}

// mini-mapa (Ct3): o contorno do mapa em 0..250 mantendo a proporcao; os carros
// vao na telemetria na mesma escala
static float mmX0, mmY0, mmK = 1;
static int mapTrack = -1;
static void mapScale() {
  const Track& t = game.track;
  float w = t.maxX - t.minX, h = t.maxY - t.minY, e = w > h ? w : h;
  mmK = e > 1 ? 250.0f / e : 1;
  mmX0 = t.minX - (e - w) * 0.5f;
  mmY0 = t.minY - (e - h) * 0.5f;
}
static int mmx(float x) { return (int)((x - mmX0) * mmK); }
static int mmy(float y) { return (int)((y - mmY0) * mmK); }
static void sendMap() {
  const Track& t = game.track;
  mapScale();
  char buf[900];
  int n = snprintf(buf, sizeof buf, "{\"t\":\"mm\",\"tk\":%d,\"p\":[", game.trackIndex());
  int step = t.n > 96 ? (t.n + 95) / 96 : 1;
  for (int i = 0, k = 0; i < t.n && n < (int)sizeof buf - 24; i += step, k++)
    n += snprintf(buf + n, sizeof buf - n, "%s%d,%d", k ? "," : "", mmx(t.c[i].x), mmy(t.c[i].y));
  n += snprintf(buf + n, sizeof buf - n, "],\"ry\":%d}", game.photoMode() ? 2 : game.replaying() ? 1 : 0);
  ws.broadcastTXT(buf, n);
}

static void sendTelemetry() {
  char buf[512];
  int n = snprintf(buf, sizeof(buf),
                   "{\"t\":\"s\",\"st\":%d,\"sc\":%lu,\"pd\":%lu,\"m\":%.1f,\"sp\":%d,\"lap\":%d,\"laps\":%d,"
                   "\"tm\":%lu,\"bl\":%lu,\"hi\":%lu,\"dr\":%d,\"rl\":%lu,\"tk\":%d,\"md\":%d,\"tp\":%d,\"q\":%d,"
                   "\"ps\":%d,\"pn\":%d,\"nt\":%d}",
                   (int)game.state(), (unsigned long)game.score(), (unsigned long)game.pending(), game.mult(),
                   game.speedKmh(), game.lap(), game.laps(), (unsigned long)game.raceMs(),
                   (unsigned long)game.bestLapMs(), (unsigned long)game.highScore(), game.drifting() ? 1 : 0,
                   (unsigned long)recordLapMs, game.trackIndex(), game.modeIndex(), game.topRank() + 1, game.getQuality(),
                   game.rivals() && !game.duel() ? game.place() : 0, game.racers(),
                   game.raceMode() && !game.duel() ? (int)(game.nitro() * 100) : -1);
  // duelo: tipo, quem lidera, bateria, distancia (px e decimos de s) e proximidade
  if (game.duel()) {
    n--;
    n += snprintf(buf + n, sizeof buf - n, ",\"du\":%d,\"dl\":%d,\"hn\":%d,\"gp\":%d,\"gs\":%d,\"px\":%d,\"pv\":%d,\"ph\":%d}",
                  game.duel(), game.duelYouLead() ? 1 : 0, game.duelHeatNo() + 1, (int)game.duelGapPx(),
                  (int)(game.duelGapS() * 10), (int)(game.duelProx() * 100), (int)game.duelPress(0), (int)game.duelPress(1));
  }
  // HUD (Ct3): marcha, giro, angulo e as posicoes no mini-mapa (voce primeiro)
  int gear, rpm, ang;
  game.hudGauges(gear, rpm, ang);
  n--;  // tira o '}'
  n += snprintf(buf + n, sizeof buf - n, ",\"g\":%d,\"rp\":%d,\"an\":%d,\"xy\":[%d,%d", gear, rpm, ang,
                mmx(game.player().pos.x), mmy(game.player().pos.y));
  for (int i = 0; i < game.botCount() && n < (int)sizeof buf - 16; i++)
    n += snprintf(buf + n, sizeof buf - n, ",%d,%d", mmx(game.bot(i).pos.x), mmy(game.bot(i).pos.y));
  n += snprintf(buf + n, sizeof buf - n, "]}");
  ws.broadcastTXT(buf, n);
}

// duelo: as baterias ate agora (depois de cada uma e no fim)
static void sendDuel() {
  char buf[600];
  float you, him;
  game.duelTotals(you, him);
  int n = snprintf(buf, sizeof buf, "{\"t\":\"du\",\"k\":%d,\"w\":%d,\"om\":%d,\"ty\":%d,\"th\":%d,\"h\":[", game.duel(),
                   game.duelWinner(), game.duelOneMore() ? 1 : 0, (int)(you * 10), (int)(him * 10));
  for (int i = 0; i < game.duelHeatsDone(); i++) {
    const DuelHeat& H = game.duelHeat(i);
    // voce e ele (x10), voce liderou, linha, angulo, estilo, proximidade, ultrapassagem
    n += snprintf(buf + n, sizeof buf - n, "%s[%d,%d,%d,%d,%d,%d,%d,%d]", i ? "," : "", (int)(H.you * 10), (int)(H.him * 10),
                  H.youLead, H.line, H.ang, H.style, H.prox, H.pass);
  }
  n += snprintf(buf + n, sizeof buf - n, "]}");
  ws.broadcastTXT(buf, n);
}

// resultado com rivais: a ordem, com o carro e o tempo de chegada (Corrida;
// 0 = ainda correndo) ou os pontos (Drift); o jogador e o indice 0
static void sendResult() {
  int idx[Game::MAX_BOTS + 1];
  int k = game.order(idx);
  char buf[300];
  const bool race = game.raceMode();
  int n = snprintf(buf, sizeof(buf), "{\"t\":\"r\",\"k\":%d,\"e\":[", race ? 0 : 1);
  float start = game.racer(0).finish - game.raceMs() / 1000.0f;
  for (int i = 0; i < k; i++) {
    int r = idx[i];
    const Racer& rc = game.racer(r);
    int m = r == 0 ? game.carIndex() : game.bot(r - 1).model;
    n += snprintf(buf + n, sizeof(buf) - n, "%s[%d,\"%s\",%lu]", i ? "," : "", r == 0 ? 1 : 0, CAR_MODELS[m].name,
                  !race ? (unsigned long)game.racerPoints(r)
                        : rc.finish > 0 ? (unsigned long)((rc.finish - start) * 1000) : 0UL);
  }
  n += snprintf(buf + n, sizeof(buf) - n, "]}");
  ws.broadcastTXT(buf, n);
}

static void sendPerf() {
  char buf[200];
  uint32_t now = millis();
  if (now - pktWinMs >= 1000) { pktRate = pktCount * 1000 / (now - pktWinMs); pktCount = 0; pktWinMs = now; }
  int n = snprintf(buf, sizeof(buf), "{\"t\":\"p\",\"fps\":%.1f,\"ft\":%.2f,\"mx\":%.2f,\"dma\":%d,\"ps\":%lu,\"pk\":%lu,\"s\":[",
                   perf.fps, perf.frameMs, perf.maxMs, dmaOn ? (dualBuf ? 2 : 1) : 0, (unsigned long)(psramBytes / 1024),
                   (unsigned long)pktRate);
  for (int i = 0; i < PF_COUNT && n < (int)sizeof(buf) - 12; i++)
    n += snprintf(buf + n, sizeof(buf) - n, "%s%.2f", i ? "," : "", perf.avg[i]);
  n += snprintf(buf + n, sizeof(buf) - n, "]}");
  ws.broadcastTXT(buf, n);
}

// ajudas e fisica atuais (o celular mostra no menu)
static void sendConfig() {
  char buf[128];
  int n = snprintf(buf, sizeof(buf),
                   "{\"t\":\"c\",\"as\":%d,\"ph\":%d,\"pm\":%.1f,\"sl\":%d,\"mu\":%d,\"hr\":%d,\"wx\":%d,\"cm\":%d,"
                   "\"en\":%d,\"ai\":[%d,%d,%d]}",
                   game.assist(), game.physics(), game.assistPointMul(), game.scanlineFx ? 1 : 0, musicM5 ? 1 : 0,
                   game.ambientTod(), game.ambientWeather(), game.camera(), engMode, game.rivalLevel(), game.rivalCount(), game.driftRivalCount());
  ws.broadcastTXT(buf, n);
}

// TOP 10 do mapa/modo atual
static void sendTop() {
  char buf[300];
  int n = snprintf(buf, sizeof(buf), "{\"t\":\"t\",\"tr\":\"%s\",\"md\":\"%s\",\"e\":[", game.trackInfo().name,
                   game.modeInfo().name);
  for (int i = 0; i < game.top.n && n < (int)sizeof(buf) - 30; i++)
    n += snprintf(buf + n, sizeof(buf) - n, "%s[\"%s\",%lu]", i ? "," : "", game.top.e[i].ini,
                  (unsigned long)game.top.e[i].score);
  n += snprintf(buf + n, sizeof(buf) - n, "]}");
  ws.broadcastTXT(buf, n);
}

// catalogo para os menus do celular: mapas, modos, carros e a escolha atual
static void sendCatalog() {
  static char buf[4096];  // 22 mapas, 7 modos e 12 carros: ~3 KB (o limite antigo cortava os touges)
  const int LIM = (int)sizeof(buf) - 256;
  int n = snprintf(buf, sizeof(buf), "{\"t\":\"l\",\"tr\":[");
  for (int i = 0; i < NUM_TRACKS && n < LIM; i++)
    n += snprintf(buf + n, sizeof(buf) - n, "%s[\"%s\",\"%s\",\"%s\",\"%s\",%d]", i ? "," : "", TRACKS[i].id,
                  TRACKS[i].name, TRACKS[i].theme->name, TRACKS[i].music, starsOf(i));
  n += snprintf(buf + n, sizeof(buf) - n, "],\"md\":[");
  for (int i = 0; i < NUM_MODES && n < LIM; i++)
  {
    // modes: id, name, laps, race (1) or drift (0), the maps of the mode and
    // the duel kind (0 none, 1 tandem, 2 touge) and the traffic (Mp4)
    n += snprintf(buf + n, sizeof(buf) - n, "%s[\"%s\",\"%s\",%d,%d,[", i ? "," : "", MODES[i].id, MODES[i].name,
                  MODES[i].laps, MODES[i].race ? 1 : 0);
    int k = 0;
    for (int t = 0; t < NUM_TRACKS; t++)
      if (modeHasTrack(i, t)) n += snprintf(buf + n, sizeof(buf) - n, "%s%d", k++ ? "," : "", t);
    n += snprintf(buf + n, sizeof(buf) - n, "],%d,%d]", MODES[i].duel, MODES[i].traffic);
  }
  n += snprintf(buf + n, sizeof(buf) - n, "],\"car\":[");
  // cars: id, name, class, signature paint (body, vinyl, pattern), and the
  // spec x10 (power, top speed, grip, steering, drift, mass) for the garage
  for (int i = 0; i < NUM_CAR_MODELS && n < LIM; i++) {
    const CarModel& m = CAR_MODELS[i];
    const CarSpec& sp = m.spec;
    n += snprintf(buf + n, sizeof(buf) - n,
                  "%s[\"%s\",\"%s\",\"%s\",\"%02x%02x%02x\",\"%02x%02x%02x\",%d,[%d,%d,%d,%d,%d,%d]]", i ? "," : "",
                  m.id, m.name, CLASS_NAMES[sp.cls], m.body[0], m.body[1], m.body[2], m.vinyl[0], m.vinyl[1], m.vinyl[2],
                  m.pattern, (int)(sp.power * 10 + .5f), (int)(sp.vmax * 10 + .5f), (int)(sp.grip * 10 + .5f),
                  (int)(sp.steer * 10 + .5f), (int)(sp.drift * 10 + .5f), (int)(sp.mass * 10 + .5f));
  }
  const CarPaint& pt = game.carPaint();
  n += snprintf(buf + n, sizeof(buf) - n, "],\"sel\":[%d,%d,%d],\"pt\":[\"%02x%02x%02x\",\"%02x%02x%02x\",%d]}",
                game.trackIndex(), game.modeIndex(), game.carIndex(), pt.body[0], pt.body[1], pt.body[2], pt.vinyl[0],
                pt.vinyl[1], pt.vinyl[2], pt.pattern);
  ws.broadcastTXT(buf, n);
}

// conta completa do drift somado (MECANICAS.md P2)
static void sendBreakdown() {
  const DriftBreak& d = game.lastBreak();
  char buf[240];
  int n = snprintf(buf, sizeof(buf),
                   "{\"t\":\"b\",\"base\":%lu,\"len\":%lu,\"lm\":%d,\"ang\":%lu,\"ad\":%d,\"spd\":%lu,\"sk\":%d,"
                   "\"tr\":%lu,\"tn\":%d,\"w\":%d,\"sv\":%d,\"gz\":%d,\"m\":%.1f,\"as\":%.1f,\"tot\":%lu}",
                   (unsigned long)d.base, (unsigned long)d.lenPts, (int)(d.sidePx / 8), (unsigned long)d.angPts, (int)d.maxDeg,
                   (unsigned long)d.spdPts, (int)d.maxKmh, (unsigned long)d.transPts, d.trans, d.walls, d.saves, d.grazes, d.mult, d.assist,
                   (unsigned long)d.total);
  ws.broadcastTXT(buf, n);
}

static void sendEvent(const char* name, uint32_t value) {
  char buf[64];
  int n = snprintf(buf, sizeof(buf), "{\"t\":\"e\",\"e\":\"%s\",\"v\":%lu}", name, (unsigned long)value);
  ws.broadcastTXT(buf, n);
}


// ------------------------------------------------------------ carreira
// (docs/CARREIRA.md) A Lista dos Reis, a liga, a batalha e a garagem. O save
// fica no Preferences ("cr2"; um "cr1" da versao 1 e convertido); as regras
// ficam em career.cpp.
static CareerSave cs;
static career::Battle battle;
static int8_t careerEv = -1;      // evento da liga em andamento
static bool careerBattle = false; // rodada de batalha em andamento
static uint32_t revealAt = 0;     // mostrar o carro ganho no M5Stick
static char chTop[32], chSub[48];

static void loadCareer() {
  if (prefs.getBytesLength("cr2") == sizeof(CareerSave)) prefs.getBytes("cr2", &cs, sizeof cs);
  else if (prefs.getBytesLength("cr1") == (size_t)career::v1Size()) {  // a save of the Partes 10-11
    static uint8_t v1[512];
    prefs.getBytes("cr1", v1, career::v1Size());
    if (career::upgrade(v1, career::v1Size(), cs)) prefs.putBytes("cr2", &cs, sizeof cs);
  }
  if (!career::valid(cs)) career::reset(cs);
}
static void saveCareer() { prefs.putBytes("cr2", &cs, sizeof cs); }

// texto JSON com aspas escapadas
static int jstr(char* b, size_t n, const char* s) {
  size_t i = 0;
  if (i < n) b[i++] = '"';
  for (; *s && i + 3 < n; s++) {
    if (*s == '"' || *s == '\\') b[i++] = '\\';
    b[i++] = *s;
  }
  if (i < n) b[i++] = '"';
  if (i < n) b[i] = 0;
  return (int)i;
}

static void sendCareer(const char* msg = "") {
  static char buf[14336];  // 40 events, 10 rivals, 14 feats, the garage
  const int N = sizeof buf;
  int cur = career::current(cs);
  int n = snprintf(buf, N, "{\"t\":\"k\",\"rep\":%lu,\"cr\":%lu,\"car\":%d,\"cur\":%d,\"beat\":%u,\"prize\":%d,\"boost\":%d,"
                   "\"story\":%d,\"stars\":%d,\"pc\":[%d,%d,%d],\"ppc\":%d,\"plus\":%d,\"rem\":%d,\"msg\":",
                   (unsigned long)cs.rep, (unsigned long)cs.credits, cs.car, cur, cs.beaten, cs.prize, cs.repBoost, cs.story | cs.storyHi << 8,
                   career::totalStars(cs), career::partCost(1), career::partCost(2), career::partCost(3), career::paintCost(), cs.plus,
                   cs.remA | cs.remB << 8);
  n += jstr(buf + n, N - n, msg);
  n += snprintf(buf + n, N - n, ",\"open\":");
  n += jstr(buf + n, N - n, CAREER_OPENING);
  n += snprintf(buf + n, N - n, ",\"end\":");
  n += jstr(buf + n, N - n, CAREER_ENDING);
  // feitos: nomes e os ja cumpridos (bits)
  n += snprintf(buf + n, N - n, ",\"fe\":%lu,\"fn\":[", (unsigned long)cs.feats);
  for (int f = 0; f < FT_COUNT; f++) {
    if (f) buf[n++] = ',';
    n += jstr(buf + n, N - n, FEAT_NAMES[f]);
  }
  buf[n++] = ']';
  // a Lista dos Reis: n, nome, estilo, carro, classe, casa, REP, vitorias pedidas/feitas, feito, pode, jogavel, rodadas
  n += snprintf(buf + n, N - n, ",\"riv\":[");
  for (int r = 0; r < NUM_RIVALS && n < N - 400; r++) {
    const RivalDef& d = RIVALS[r];
    int m = career::findModel(d.car);
    n += snprintf(buf + n, N - n, "%s[%d,", r ? "," : "", d.no);
    n += jstr(buf + n, N - n, d.name);
    buf[n++] = ',';
    n += jstr(buf + n, N - n, d.style);
    n += snprintf(buf + n, N - n, ",%d,\"%s\",\"%s\",%lu,%d,%d,", m, CLASS_NAMES[CAR_MODELS[m].spec.cls],
                  TRACKS[career::findTrack(d.home)].name, (unsigned long)d.rep, d.needWins, career::leagueWins(cs, r));
    n += jstr(buf + n, N - n, d.need);
    n += snprintf(buf + n, N - n, ",%d,%d,[", career::canChallenge(cs, r) ? 1 : 0, d.playable ? 1 : 0);
    int nr = d.nround == 3 ? 3 : 2;
    for (int k = 0; k < nr; k++)
      n += snprintf(buf + n, N - n, "%s[%d,\"%s\"]", k ? "," : "", d.round[k].fmt, TRACKS[career::findTrack(d.round[k].track)].name);
    n += snprintf(buf + n, N - n, "],%d,%d,%lu]", d.firstEvent, d.nEvents, (unsigned long)d.needFeats);
  }
  // o rival atual: frases
  if (cur < NUM_RIVALS) {
    const RivalDef& d = RIVALS[cur];
    n += snprintf(buf + n, N - n, "],\"rc\":{\"taunt\":");
    n += jstr(buf + n, N - n, d.taunt);
    n += snprintf(buf + n, N - n, ",\"story\":");
    n += jstr(buf + n, N - n, d.story);
    n += snprintf(buf + n, N - n, ",\"hint\":");
    n += jstr(buf + n, N - n, cs.loss[cur] >= 3 ? d.hint : "");
    n += snprintf(buf + n, N - n, ",\"loss\":%d}", cs.loss[cur]);
  } else {
    n += snprintf(buf + n, N - n, "],\"rc\":{}");
  }
  // eventos: nome, formato, mapa, rivais, limite de classe, estrelas, vencido, metas
  n += snprintf(buf + n, N - n, ",\"ev\":[");
  for (int e = 0; e < NUM_CAREER_EVENTS && n < N - 200; e++) {
    const CareerEvent& d = CAREER_EVENTS[e];
    n += snprintf(buf + n, N - n, "%s[", e ? "," : "");
    n += jstr(buf + n, N - n, d.name);
    n += snprintf(buf + n, N - n, ",%d,\"%s\",%d,\"%s\",%d,%d,[%lu,%lu,%lu]]", d.fmt, TRACKS[career::findTrack(d.track)].name, d.rivals,
                  d.maxCls == 255 ? "" : CLASS_NAMES[d.maxCls], cs.evStars[e], (int)career::evWonAt(cs, e), (unsigned long)d.goal[0],
                  (unsigned long)d.goal[1], (unsigned long)d.goal[2]);
  }
  // garagem: carro, ID, classe, pecas, pintura, maestria (nivel, XP, XP do proximo)
  n += snprintf(buf + n, N - n, "],\"cars\":[");
  int k = 0;
  for (int m = 0; m < NUM_CAR_MODELS && m < 16 && n < N - 120; m++) {
    if (!career::owns(cs, m)) continue;
    int id = career::carIndex(cs, m);
    const uint8_t* p = cs.parts[m];
    const CarPaint& pt = cs.paint[m];
    int ml = career::masteryLevel(cs.xp[m]);
    n += snprintf(buf + n, N - n, "%s[%d,%d,\"%s\",[%d,%d,%d,%d,%d,%d],\"%02x%02x%02x\",\"%02x%02x%02x\",%d,%d,%u,%d]", k++ ? "," : "", m, id,
                  CLASS_NAMES[career::classOfIndex(id)], p[0], p[1], p[2], p[3], p[4], p[5], pt.body[0], pt.body[1], pt.body[2],
                  pt.vinyl[0], pt.vinyl[1], pt.vinyl[2], pt.pattern, ml, cs.xp[m], career::masteryNext(ml));
  }
  n += snprintf(buf + n, N - n, "]}");
  ws.broadcastTXT(buf, n);
}

static void sendBattle() {
  char buf[300];
  const RivalDef& d = RIVALS[battle.rival < 0 ? 0 : battle.rival];
  int nr = d.nround == 3 ? 3 : 2;
  int n = snprintf(buf, sizeof buf, "{\"t\":\"kb\",\"r\":%d,\"round\":%d,\"you\":%d,\"them\":%d,\"done\":%d,\"won\":%d,\"res\":[%d,%d,%d],"
                   "\"fmt\":[%d,%d,%d],\"yv\":[%lu,%lu,%lu],\"hv\":[%lu,%lu,%lu],\"nr\":%d,\"nf\":%lu,\"ml\":%d,\"rm\":%d,\"ld\":%d}",
                   battle.rival, battle.round, battle.you, battle.them, battle.done, battle.won, battle.res[0], battle.res[1],
                   battle.res[2], d.round[0].fmt, d.round[1].fmt, d.round[2].fmt, (unsigned long)battle.youVal[0],
                   (unsigned long)battle.youVal[1], (unsigned long)battle.youVal[2], (unsigned long)battle.himVal[0],
                   (unsigned long)battle.himVal[1], (unsigned long)battle.himVal[2], nr, (unsigned long)battle.newFeats, battle.mastery, battle.rematch,
                   battle.lenda);
  ws.broadcastTXT(buf, n);
}

static void showRival(int r) {
  if (r < 0 || r >= NUM_RIVALS) { game.hideChallenge(); return; }
  const RivalDef& d = RIVALS[r];
  int m = career::findModel(d.car);
  CarPaint p;
  car3d::paintOf(CAR_MODELS[m], p);
  memcpy(p.body, d.body, 3);
  memcpy(p.vinyl, d.vinyl, 3);
  p.pattern = d.pattern;
  snprintf(chTop, sizeof chTop, "#%d DA LISTA DOS REIS", d.no);
  snprintf(chSub, sizeof chSub, "%s  classe %s  %s", CAR_MODELS[m].name, CLASS_NAMES[CAR_MODELS[m].spec.cls],
           TRACKS[career::findTrack(d.home)].name);
  if (game.state() == ST_FINISH) game.toTitle();
  game.showChallenge(m, p, chTop, d.name, chSub, d.taunt);
  if (r < NUM_RIVALS && r < 10) jingle(SONG_RIVAL0 + r);  // o tema do rival (S6); O Rei: a Coroa
}

// sai da carreira: volta o carro, a pintura e os rivais do jogo livre
static void leaveCareer() {
  careerEv = -1;
  careerBattle = false;
  career::leave(game);
  game.hideChallenge();
  game.setRivals(prefs.getUChar("ail", 1), prefs.getUChar("aic", 5), prefs.getUChar("aid", 3));
}

static bool careerIdle() { return game.state() == ST_TITLE || game.state() == ST_FINISH; }

// ---- Ct10: backup da carreira. O celular baixa o save (os bytes em hex,
// com a versao e uma soma) e pode devolver depois: confere e grava
static uint16_t careerSum(const uint8_t* p, size_t n) {
  uint16_t s = 0x5a5a;
  for (size_t i = 0; i < n; i++) s = (uint16_t)((s << 3 | s >> 13) ^ p[i]);
  return s;
}
static void careerExport(uint8_t num) {
  static char out[sizeof(CareerSave) * 2 + 80];
  const uint8_t* p = (const uint8_t*)&cs;
  int k = snprintf(out, sizeof out, "{\"t\":\"kx\",\"v\":%d,\"ck\":%u,\"d\":\"", cs.version, careerSum(p, sizeof cs));
  static const char HX[] = "0123456789abcdef";
  for (size_t i = 0; i < sizeof cs; i++) { out[k++] = HX[p[i] >> 4]; out[k++] = HX[p[i] & 15]; }
  k += snprintf(out + k, sizeof out - k, "\"}");
  ws.sendTXT(num, out, k);
}
static void careerImport(uint8_t num, const uint8_t* hex, size_t len) {
  // "kimp,<ck>,<hex>"
  char* end = nullptr;
  char ckb[8] = {0};
  size_t i = 0;
  while (i < len && i < 7 && hex[i] != ',') { ckb[i] = (char)hex[i]; i++; }
  unsigned long ck = strtoul(ckb, &end, 10);
  const uint8_t* h = hex + i + 1;
  size_t hl = len > i + 1 ? len - i - 1 : 0;
  CareerSave t;
  uint8_t* p = (uint8_t*)&t;
  bool ok = hl == sizeof t * 2;
  for (size_t j = 0; ok && j < sizeof t; j++) {
    auto nib = [](uint8_t c) -> int { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; };
    int a = nib(h[2 * j]), b = nib(h[2 * j + 1]);
    if (a < 0 || b < 0) ok = false;
    else p[j] = (uint8_t)(a << 4 | b);
  }
  if (!ok || careerSum(p, sizeof t) != ck || !career::valid(t)) { sendCareer("Backup invalido ou de outra versao"); return; }
  if (!careerIdle()) { sendCareer("Termine a corrida antes de restaurar"); return; }
  cs = t;
  battle = career::Battle();
  saveCareer();
  sendCareer("Carreira restaurada!");
  (void)num;
}

static void careerCommand(const char* b) {
  int a = 0, c = 0, d = 0;
  if (strcmp(b, "kget") == 0) sendCareer();
  else if (strcmp(b, "knew") == 0) { career::reset(cs); battle = career::Battle(); saveCareer(); sendCareer("Carreira nova!"); }
  else if (sscanf(b, "kstory,%d", &a) == 1) {  // bits 0..7 in story, 8..15 in storyHi (rivals 7..9, the ending)
    if (a >= 0 && a < 8) cs.story |= (uint8_t)(1 << a);
    else if (a >= 8 && a < 16) cs.storyHi |= (uint16_t)(1 << (a - 8));
    saveCareer();
  }
  else if (sscanf(b, "kcar,%d", &a) == 1) {
    if (career::owns(cs, a)) { cs.car = (uint8_t)a; saveCareer(); }
    sendCareer();
  }
  else if (sscanf(b, "kview,%d", &a) == 1) { if (careerIdle()) showRival(a); }
  else if (sscanf(b, "kev,%d", &a) == 1) {
    if (!careerIdle()) return;
    if (!career::setupEvent(game, cs, a, cs.car)) { sendCareer("Este carro nao pode correr este evento"); return; }
    careerEv = (int8_t)a;
    careerBattle = false;
    game.hideChallenge();
    startRequested = true;
  }
  else if (sscanf(b, "kbat,%d", &a) == 1) {
    if (!careerIdle() || !career::canChallenge(cs, a)) { sendCareer("Ainda nao da para desafiar"); return; }
    battle = career::Battle();
    battle.rival = (int8_t)a;
    career::setupRound(game, cs, battle, cs.car);
    careerEv = -1;
    careerBattle = true;
    game.hideChallenge();
    sendBattle();
    startRequested = true;
  }
  else if (sscanf(b, "krem,%d", &a) == 1) {  // C8: revanche
    if (!careerIdle() || !career::canRematch(cs, a)) { sendCareer("Revanche so depois da coroa"); return; }
    battle = career::Battle();
    battle.rival = (int8_t)a;
    battle.rematch = true;
    career::setupRound(game, cs, battle, cs.car);
    careerEv = -1;
    careerBattle = true;
    game.hideChallenge();
    sendBattle();
    startRequested = true;
  }
  else if (strcmp(b, "kplus") == 0) {  // C8: Nova Coroa+
    if (!careerIdle() || !career::newCrown(cs)) { sendCareer("Nova Coroa+ so depois de vencer O Rei"); return; }
    battle = career::Battle();
    saveCareer();
    char m[48];
    snprintf(m, sizeof m, "Nova Coroa+%d: a Lista dos Reis de novo!", cs.plus);
    sendCareer(m);
  }
  else if (strcmp(b, "knext") == 0) {
    if (!careerIdle() || battle.rival < 0 || battle.done) return;
    career::setupRound(game, cs, battle, cs.car);
    careerBattle = true;
    game.hideChallenge();
    startRequested = true;
  }
  else if (sscanf(b, "kpart,%d,%d", &a, &c) == 2) {
    static const char* const ERR[5] = {"", "Creditos insuficientes", "Peca no nivel maximo", "Passaria da classe seguinte", "Carro fora da garagem"};
    int r = career::buyPart(cs, a, c);
    if (!r) saveCareer();
    sendCareer(ERR[r < 5 ? r : 0]);
  }
  else if (strncmp(b, "kpaint,", 7) == 0) {
    unsigned b1 = 0, v1 = 0;
    if (sscanf(b, "kpaint,%d,%6x,%6x,%d", &a, &b1, &v1, &d) == 4) {
      CarPaint p = cs.paint[a < 16 ? a : 0];
      p.body[0] = b1 >> 16; p.body[1] = b1 >> 8; p.body[2] = b1;
      p.vinyl[0] = v1 >> 16; p.vinyl[1] = v1 >> 8; p.vinyl[2] = v1;
      p.pattern = (uint8_t)(d % PT_COUNT);
      int r = career::buyPaint(cs, a, p);
      if (!r) saveCareer();
      sendCareer(r == 1 ? "Creditos insuficientes" : r ? "Carro fora da garagem" : "");
    }
  }
  else if (sscanf(b, "kprize,%d", &a) == 1) { career::takePrize(cs, a); saveCareer(); sendCareer(); }
  else if (strcmp(b, "kquit") == 0) leaveCareer();
}

// fim de corrida dentro da carreira: premia, salva e avisa o celular
static void careerFinish() {
  if (careerEv >= 0) {
    career::Outcome o = career::finishEvent(game, cs, careerEv);
    saveCareer();
    char buf[240];
    int n = snprintf(buf, sizeof buf, "{\"t\":\"ko\",\"ev\":%d,\"place\":%d,\"stars\":%d,\"pts\":%lu,\"rep\":%lu,\"cr\":%lu,\"won\":%d,\"first\":%d,"
                     "\"ms\":%lu,\"nf\":%lu,\"ml\":%d}",
                     careerEv, o.place, o.stars, (unsigned long)o.points, (unsigned long)o.rep, (unsigned long)o.credits, o.won, o.first,
                     (unsigned long)game.raceMs(), (unsigned long)o.newFeats, o.mastery);
    ws.broadcastTXT(buf, n);
    sendCareer();
  } else if (careerBattle) {
    career::finishRound(game, cs, battle);
    careerBattle = false;
    saveCareer();
    sendBattle();
    battle.newFeats = 0;  // avisados uma vez
    battle.mastery = 0;
    sendCareer();
    if (battle.done && battle.won && (!battle.rematch || battle.lenda)) revealAt = millis() + 4500;
    if (battle.done && battle.won && battle.rival == NUM_RIVALS - 1 && !battle.rematch) jingle(SONG_CROWN);  // a coroa e sua
  }
}

// ------------------------------------------------------------ http
// paginas e musicas embutidas, ja compactadas (gzip)
static void serveWeb(const DkWebFile& f) {
  http.sendHeader("Content-Encoding", "gzip");
  http.sendHeader("Cache-Control", f.url[1] == 'm' ? "max-age=86400" : "no-cache");
  http.send_P(200, f.mime, (const char*)f.gz, f.len);
}
static void handleRoot() { serveWeb(DK_WEB_FILES[0]); }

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
  for (int i = 1; i < DK_WEB_COUNT; i++) {
    const DkWebFile* f = &DK_WEB_FILES[i];
    http.on(f->url, [f]() { serveWeb(*f); });
  }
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
  uint32_t ev = game.takeEvents();
  if (!ev) return;
  if (ev & (1 << EV_COUNT)) { beep(880, 120); sendEvent("count", 0); }
  if (ev & (1 << EV_GO)) { if (soundOn && musicM5) jingle(SONG_GO); else beep(1760, 300); sendEvent("go", 0); }
  if (ev & (1 << EV_BEST)) { jingle(SONG_BEST); sendEvent("best", game.bestLapMs()); }
  if (ev & (1 << EV_TOP)) sendEvent("top", game.topRank() + 1);
  if (ev & (1 << EV_MULT)) { beep(1400 + (int)(game.mult() * 150), 40); sendEvent("mult", (uint32_t)(game.mult() * 10)); }
  if (ev & (1 << EV_BANK)) { beep(2093, 90); sendEvent("bank", game.lastBank()); sendBreakdown(); }
  if (ev & (1 << EV_WIPE)) { beep(160, 250); sendEvent("wipe", 0); }
  if (ev & (1 << EV_CRASH)) { beep(110, 120); sendEvent("crash", 0); }
  if (ev & (1 << EV_CLIP)) { beep(2349, 60); sendEvent("clip", game.clipsCount()); }
  if (ev & (1 << EV_ZONE)) {
    int z = game.lastZoneStars();
    if (z < 0) beep(220, 200);
    else beep(1047 + z * 262, 120);
    sendEvent("zone", (uint32_t)(z + 1));  // 0 = falhou, 1..4 = 0..3 estrelas
  }
  if (ev & (1 << EV_GUTTER)) sendEvent("gutter", 0);  // valeta: o celular treme
  if (ev & (1 << EV_MEDAL)) {  // medalha do grampo: v = grampo*4 + (0 nada .. 3 ouro)
    int m = game.lastMedalTier();
    if (m > 0) beep(784 + m * 262, 90);
    sendEvent("medal", (uint32_t)(game.lastMedalHairpin() * 4 + m));
  }
  if (ev & (1 << EV_STAR)) {
    sendEvent("star", game.runStars());
    saveStars();
  }
  if (ev & (1 << EV_LAP)) { beep(1568, 150); sendEvent("lap", game.lap()); saveLapRecord(); }
  if (ev & (1u << EV_CROWD)) { beep(1319, 60); sendEvent("crowd", 0); }  // a torcida do Festival (Mp8)
  // Mp4: o transito
  if (ev & (1u << EV_GRAZE)) { beep(1760, 25); sendEvent("graze", 0); }
  if (ev & (1u << EV_WEAVE)) { beep(2093, 50); sendEvent("weave", 0); }
  if (ev & (1u << EV_TOUCH)) { beep(220, 70); sendEvent("touch", 0); }
  // Mp6: a cidade
  if (ev & (1u << EV_REDLIGHT)) { beep(1568, 40); sendEvent("red", 0); }
  if (ev & (1u << EV_SHORTCUT)) sendEvent("short", 0);
  // Mp7: eventos vivos
  if (ev & (1u << EV_LIVE)) { beep(880, 120); sendEvent("live", game.liveKind()); }
  if (ev & (1u << EV_TRAIN)) { beep(1760, 80); sendEvent("train", 0); }
  if (ev & (1u << EV_HEAT)) {
    beep(game.duelHeat(game.duelHeatsDone() - 1).you >= game.duelHeat(game.duelHeatsDone() - 1).him ? 1760 : 440, 250);
    sendDuel();
  }
  if (ev & (1 << EV_FINISH)) {
    if (soundOn && musicM5 && (game.duel() || careerBattle)) jingle(game.place() == 1 ? SONG_WIN : SONG_LOSE);  // S6
    else if (soundOn && musicM5) jingle(game.newHigh() || game.topRank() >= 0 ? SONG_RECORD : SONG_FINISH);
    else beep(2637, 400);
    sendEvent("finish", game.score());
    if (game.duel()) sendDuel();
    else if (game.rivals()) sendResult();
    careerFinish();
    saveLapRecord();
    if (game.takeGhostSaved()) saveGhost();
    if (game.modeInfo().stars && game.solo()) sendCatalog();  // estrelas novas na lista de mapas
    if (game.newHigh()) {
      char k[16];
      recKey(k, sizeof k, "hs");
      prefs.putUInt(k, game.highScore());
    }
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
      beginDraw();
      loading.render(canvas, (now - t0) * 0.001f, shown, msg);
      present();
      dkProf.clear();
      if ((skip || now - start >= minMs) && target - shown < 0.01f) break;
    }
  };

  animate(0.10f, "Ligando o motor", 700, false);
  prefs.begin("driftking", false);
  fsOk = LittleFS.begin(true);
  soundOn = prefs.getBool("sound", true);
  game.begin(0);
  {  // Mp9/Mp10: a ultima Pista do Dia e a Sua Rua salva
    uint32_t dd = prefs.getUInt("dday", 0);
    if (dd) game.makeDaily(dd);
    size_t rb = prefs.getBytesLength("rua");
    if (rb >= 16 && rb <= GEN_MAXC * 4) {
      static int16_t pts[GEN_MAXC][2];
      prefs.getBytes("rua", pts, rb);
      game.makeStreet(pts, (int)(rb / 4));
    }
  }
  game.setAssist(prefs.getUChar("assist", 1));
  game.setPhysics(prefs.getUChar("phys", 1));
  game.setRivals(prefs.getUChar("ail", 1), prefs.getUChar("aic", 5), prefs.getUChar("aid", 3));
  game.setTrack(prefs.getUChar("trk", 0));
  game.setMode(prefs.getUChar("md2", 0));
  game.setCar(prefs.getUChar("car", 0));
  loadPaint();
  game.setAmbient(prefs.getUChar("hr", 0), prefs.getUChar("wx", 0));
  game.setCamera(prefs.getUChar("cam", 0));
  game.scanlineFx = prefs.getBool("scan", false);
  musicM5 = prefs.getBool("mus", true);
  engMode = prefs.getUChar("eng", 1) & 3;
  chip.begin(chipTone);
  loadRecords();
  loadCareer();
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

  psramBytes = ESP.getPsramSize();
  canvasBuf[0].setColorDepth(16);
  canvasBuf[0].setPsram(false);  // DMA precisa de RAM interna
  if (!canvasBuf[0].createSprite(M5.Display.width(), M5.Display.height())) {
    M5.Display.println("sem memoria para o sprite");
  }
  M5.Display.startWrite();  // reserva o barramento para o DMA rodar sozinho
  dmaOn = true;

  bootSequence();
  tryDualBuffer();
}

void loop() {
  static uint32_t frameStart = micros();
  uint32_t fNow = micros();
  perfFrameEnd(fNow - frameStart);
  frameStart = fNow;
  dkProf.begin();

  M5.update();
  dns.processNextRequest();
  http.handleClient();
  ws.loop();
  dkProf.mark(PF_NET);

  uint32_t now = millis();
  net.stations = WiFi.softAPgetStationNum();
  net.controller = controllers > 0;

  if (dayPending && game.state() == ST_TITLE) applyDay(dayPending);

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
    game.hideChallenge();
    game.start();
  }
  // carreira: o carro ganho aparece girando no M5Stick
  if (revealAt && (int32_t)(now - revealAt) >= 0) {
    revealAt = 0;
    if (game.state() == ST_FINISH && battle.won) {
      const RivalDef& d = RIVALS[battle.rival];
      int m = career::findModel(d.car);
      snprintf(chTop, sizeof chTop, battle.lenda ? "VERSAO LENDA NA GARAGEM" : "NOVO CARRO NA GARAGEM");
      snprintf(chSub, sizeof chSub, "era de %s", d.name);
      game.toTitle();
      game.showChallenge(m, cs.paint[m], chTop, CAR_MODELS[m].name, chSub, d.respect);
    }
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
  dkProf.mark(PF_PHYS);
  handleEvents();
  if (game.topChanged) saveTop();
  musicUpdate();
  engineUpdate(frame);

  // ---- telemetria para o celular
  static uint32_t lastTel = 0, lastPerf = 0;
  if (now - lastTel >= TELEMETRY_MS) {
    lastTel = now;
    if (mapDirty || mapTrack != game.trackIndex()) {
      mapDirty = false;
      mapTrack = game.trackIndex();
      sendMap();
    }
    sendTelemetry();
    // corrida: a ordem de chegada enquanto os rivais terminam
    static uint8_t resTick = 0;
    if (game.rivals() && game.state() == ST_FINISH && ++resTick % 8 == 0) sendResult();
  }
  if (now - lastPerf >= 500) {
    lastPerf = now;
    sendPerf();
  }
  dkProf.mark(PF_NET);

  // ---- desenho
  beginDraw();
  game.render(canvas, net);
  if (shotClient >= 0) {  // G11: a foto vai antes do FPS (RGB565, bytes na ordem da tela)
    char hd[64];
    int hn = snprintf(hd, sizeof hd, "{\"t\":\"shot\",\"w\":%d,\"h\":%d}", (int)canvas.width(), (int)canvas.height());
    ws.sendTXT((uint8_t)shotClient, hd, hn);
    // em faixas de 20 linhas: a biblioteca copia cada mensagem (64 KB de uma vez nao cabem)
    const uint8_t* px = (const uint8_t*)canvas.getBuffer();
    const size_t row = (size_t)canvas.width() * 2;
    for (int y = 0; y < canvas.height(); y += 20) {
      int rows = canvas.height() - y < 20 ? canvas.height() - y : 20;
      ws.sendBIN((uint8_t)shotClient, px + y * row, rows * row);
    }
    shotClient = -1;
  }
  if (showFps) {
    drawPerfOverlay();
    dkProf.mark(PF_HUD);
  }
  present();
}
