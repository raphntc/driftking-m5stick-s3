"""Servidor falso do M5Stick para testar o controle no PC.

Serve web/controller.html na porta 8080 e um WebSocket na 81 que imita o
jogo: manda telemetria, eventos e desempenho, responde ao ping e grava os
comandos recebidos (pacotes binarios decodificados) num arquivo de log.

    python3 tools/ctltest/mockserver.py web/controller.html /tmp/log.txt [porta_ws]

O controle se conecta na porta do WebSocket passada em ?ws= (81 no aparelho).
"""
import asyncio, json, math, http.server, threading, sys, random, os
import websockets

html = open(sys.argv[1], 'rb').read()
music_dir = os.path.join(os.path.dirname(os.path.abspath(sys.argv[1])), 'music')

CATALOG = {"t": "l", "tr": [["sol", "Por do Sol", "Entardecer", "horizonteroxo", 2],
                            ["orla", "Orla", "Amanhecer na praia", "orlaproibida", 0],
                            ["porto", "Porto Brasa", "Porto ao anoitecer", "conteiner808", 3],
                            ["neon", "Grade Neon", "Grade Neon", "horizonteroxo", 1],
                            ["zigue", "Zigue-Zague", "Tarde na serra", "valetaturbo", 0],
                            ["kiri", "Monte Kiri", "Noite no Monte Kiri", "descidadekiri", 3],
                            ["garagem", "Garagem Espiral", "Garagem a noite", "neonnachuva", 0],
                            ["dia", "Pista do Dia", "Canyon do deserto", "poeiravermelha", 0],
                            ["rua", "Sua Rua", "Centro a tarde", "conteiner808", 0]],
           "md": [["da", "Drift", 3, 0, [1, 3, 5, 6, 7, 8]], ["corrida", "Corrida", 3, 1, [0, 2, 4, 5]],
                  ["tandem", "Tandem", 1, 0, [1, 3, 6], 1], ["rush", "Hora do Rush", 2, 0, [0, 1, 2], 0, 2]],
           "car": [["proto", "Prototipo DK", "C", "ff680a", "0ad2ff", 0, [10, 10, 10, 10, 10, 10]],
                   ["pardal", "Pardal R", "D", "ece4e4", "1a1a20", 1, [8, 9, 11, 11, 10, 9]],
                   ["lince", "Lince S", "D", "d61c28", "f5f5f5", 0, [9, 9, 10, 10, 11, 10]],
                   ["fera", "Fera V8", "S", "5c1c96", "ebb928", 0, [15, 12, 12, 10, 11, 13]]],
           "sel": [1, 0, 0], "pt": ["ff680a", "0ad2ff", 0]}
TOP = {"t": "t", "tr": "Por do Sol", "md": "Drift Attack", "e": [["RAF", 9000], ["ACE", 7500], ["K1D", 6000]]}


class H(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        path = self.path.split('?')[0]
        if path.startswith('/m/'):
            f = os.path.join(music_dir, os.path.basename(path))
            if not os.path.exists(f):
                self.send_response(404)
                self.end_headers()
                return
            self.send_response(200)
            self.send_header('Content-Type', 'application/json')
            self.end_headers()
            self.wfile.write(open(f, 'rb').read())
            return
        self.send_response(200)
        self.send_header('Content-Type', 'text/html; charset=utf-8')
        self.end_headers()
        self.wfile.write(html)

    def log_message(self, *a):
        pass


threading.Thread(target=lambda: http.server.ThreadingHTTPServer(('127.0.0.1', 8080), H).serve_forever(),
                 daemon=True).start()
log = open(sys.argv[2], 'w')
WS_PORT = int(sys.argv[3]) if len(sys.argv) > 3 else 8081


# mini-mapa: uma elipse com um gancho
MAP = {"t": "mm", "tk": 0, "p": sum([[125 + int(110 * math.cos(a / 24 * 6.283)), 60 + int(55 * math.sin(a / 24 * 6.283) * (1.6 if a > 12 else 1))] for a in range(24)], [])}

# carreira falsa: 2 rivais (Duda jogavel), 2 eventos, 1 carro
CAREER = {"t": "k", "rep": 1000, "cr": 900, "car": 1, "cur": 0, "beat": 0, "prize": 0, "boost": 0, "story": 0,
          "stars": 5, "pc": [800, 1800, 3500], "ppc": 300, "msg": "", "open": "Dez reis mandam na noite.",
          "fe": 1, "fn": ["1 combo de 5.000 pontos", "3 estrelas numa zona de drift", "vencer uma corrida no Porto"],
          "riv": [[10, "Duda", "agressivo", 2, "D", "Por do Sol", 1000, 3, 3, "", 1, 1,
                   [[0, "Por do Sol"], [1, "Orla"], [0, "Zigue-Zague"]], 0, 2],
                  [9, "Kenji", "preciso", 3, "S", "Monte Kiri", 3000, 0, 0, "vencer Duda", 0, 0,
                   [[2, "Festival"], [3, "Monte Kiri"], [4, "Por do Sol"]], 0, 0, 3]],
          "rc": {"taunt": "Volta pra garagem.", "story": "Duda nunca perdeu no Por do Sol.", "hint": "", "loss": 0},
          "ev": [["Racha do Por do Sol", 0, "Por do Sol", 3, "", 3, 1, [0, 0, 0]],
                 ["Drift Attack na Orla", 1, "Orla", 0, "", 2, 1, [12000, 20000, 32000]]],
          "cars": [[1, 210, "D", [0, 0, 0, 0, 0, 0], "ece4e4", "1a1a20", 1, 2, 75, 160]]}


RACE = {"on": False, "ai": [1, 5, 3]}
RESULT = {"t": "r", "e": [[0, "Raijin", 101230], [1, "Proto", 103400], [0, "Lince", 104010], [0, "Orca", 0],
                          [0, "Kumo", 0], [0, "Bisao", 0]]}


async def handler(ws):
    async def tel():
        i = 0
        while True:
            i += 1
            await ws.send(json.dumps({"t": "s", "st": RACE.get("st", 2), "ry": RACE.get("ry", 0), "sc": 4321, "pd": 512, "m": 3, "sp": 137, "lap": 2,
                                      "laps": 3, "tm": 1000, "bl": 0, "hi": 9000, "dr": 1,
                                      "ps": 2 if RACE["on"] else 0, "pn": 6, "nt": 100,
                                      "g": 3, "rp": 6200, "an": -38,
                                      "du": 1 if RACE.get("duel") else 0, "dl": 0, "hn": 1, "gs": 8, "px": 72, "xy": [125 + int(110 * math.cos(i / 20)), 60 + int(55 * math.sin(i / 20)), 200, 100, 60, 30]}))
            if i == 1:
                await ws.send(json.dumps(MAP))
                await ws.send(json.dumps({"t": "c", "as": 1, "ph": 1, "pm": 0.8, "sl": 0, "mu": 1}))
                await ws.send(json.dumps(CATALOG))
            if i == 5:
                await ws.send(json.dumps({"t": "e", "e": "bank", "v": 1234}))
                await ws.send(json.dumps({"t": "e", "e": "clip", "v": 1}))
                await ws.send(json.dumps({"t": "e", "e": "zone", "v": 3}))
                await ws.send(json.dumps({"t": "e", "e": "gutter", "v": 0}))
                await ws.send(json.dumps({"t": "e", "e": "medal", "v": 2 * 4 + 3}))
                await ws.send(json.dumps({"t": "e", "e": "graze", "v": 0}))
                await ws.send(json.dumps({"t": "e", "e": "live", "v": 4}))
                await ws.send(json.dumps({"t": "b", "base": 2340, "len": 420, "lm": 52, "ang": 180, "ad": 52,
                                          "spd": 150, "sk": 138, "tr": 300, "tn": 3, "w": 1, "sv": 0, "gz": 2,
                                          "m": 3.5, "as": 0.8, "tot": 9492}))
            if i % 5 == 0:
                s = [1.1, 5.8, 7.2, 0.9, 1.0, 2.1, 0.6, random.uniform(0, 4), 0.1]
                await ws.send(json.dumps({"t": "p", "fps": round(1000 / (sum(s) + 6), 1), "ft": sum(s) + 6,
                                          "mx": sum(s) + 12, "dma": 2, "ps": 0, "pk": 61, "s": s}))
            await asyncio.sleep(0.1)

    t = asyncio.create_task(tel())
    try:
        async for m in ws:
            if isinstance(m, bytes):
                if len(m) >= 6 and m[0] == 73:
                    st = m[2] - 256 if m[2] > 127 else m[2]
                    log.write("I %d %d %d %d %d\n" % (m[1], st, m[3], m[4], m[5]))
            else:
                if m.startswith('p,'):
                    await ws.send(json.dumps({"t": "o", "v": int(m[2:])}))
                if m == 'top':
                    await ws.send(json.dumps(TOP))
                if m == 'cat':
                    await ws.send(json.dumps(CATALOG))
                if m.startswith('sel,'):
                    a = [int(x) for x in m.split(',')[1:4]]
                    if a[2] != CATALOG["sel"][2]:
                        c = CATALOG["car"][a[2]]
                        CATALOG["pt"] = [c[3], c[4], c[5]]
                    CATALOG["sel"] = a
                    RACE["on"] = CATALOG["md"][a[1]][3] == 1
                    RACE["duel"] = len(CATALOG["md"][a[1]]) > 5
                    await ws.send(json.dumps(CATALOG))
                if m.startswith('pt,'):
                    a = m.split(',')
                    if int(a[1]) == CATALOG["sel"][2]:
                        CATALOG["pt"] = [a[2], a[3], int(a[4])]
                    await ws.send(json.dumps(CATALOG))
                if m == 'start' and RACE["on"]:
                    await ws.send(json.dumps(RESULT))
                if m == 'start' and RACE.get("duel"):
                    await ws.send(json.dumps({"t": "du", "k": 1, "w": 1, "om": 0, "ty": 1230, "th": 1010,
                                              "h": [[612, 480, 0, 70, 66, 58, 74, 0], [618, 530, 1, 72, 70, 61, 0, 0]]}))
                if m.startswith('ai,'):
                    RACE["ai"] = [int(x) for x in m.split(',')[1:4]]
                    await ws.send(json.dumps({"t": "c", "as": 1, "ph": 1, "pm": 0.8, "sl": 0, "mu": 1, "hr": 0, "wx": 0,
                                              "cm": 0, "ai": RACE["ai"]}))
                if m == 'ptr':
                    c = CATALOG["car"][CATALOG["sel"][2]]
                    CATALOG["pt"] = [c[3], c[4], c[5]]
                    await ws.send(json.dumps(CATALOG))
                if m.startswith('assist,'):
                    await ws.send(json.dumps({"t": "c", "as": int(m[7:]), "ph": 1, "pm": 1.0}))
                if m.startswith('amb,') or m.startswith('cam,'):
                    a = m.split(',')
                    cfg = {"t": "c", "as": 1, "ph": 1, "pm": 0.8, "sl": 0, "mu": 1, "hr": 0, "wx": 0, "cm": 0}
                    if a[0] == 'amb':
                        cfg["hr"], cfg["wx"] = int(a[1]), int(a[2])
                    else:
                        cfg["cm"] = int(a[1])
                    await ws.send(json.dumps(cfg))
                if m.startswith('rua,'):  # Mp10: a rota da Sua Rua
                    n = (len(m.split(',')) - 1) // 2
                    await ws.send(json.dumps({"t": "rua", "ok": int(n >= 4), "n": n, "cl": 4, "zn": 2,
                                              "why": "" if n >= 4 else "rota curta demais"}))
                if m == 'fintest':  # teste: a corrida terminou (G11)
                    RACE["st"] = 4
                if m == 'replay':  # G11: liga / desliga o replay
                    if RACE.get("ry", 0):
                        RACE["ry"], RACE["st"] = 0, 2
                    else:
                        RACE["ry"] = 1
                if m.startswith('photo,') and RACE.get("ry", 0):
                    RACE["ry"] = 2 if m[6] == '1' else 1
                if m == 'shot':  # um quadro 240x135: metade de cima vermelha, a de baixo azul (RGB565, byte alto primeiro)
                    await ws.send(json.dumps({"t": "shot", "w": 240, "h": 135}))
                    top = bytes([0xF8, 0x00]) * (240 * 67)
                    bot = bytes([0x00, 0x1F]) * (240 * 68)
                    img = top + bot
                    for y in range(0, 135, 20):  # em faixas de 20 linhas, como o M5Stick
                        await ws.send(img[y * 480:min(135, y + 20) * 480])
                if m == 'kget':
                    await ws.send(json.dumps(CAREER))
                if m == 'kendtest':  # teste: a carreira terminada (O Rei vencido)
                    CAREER.update({"cur": 10, "beat": 1023, "story": 2047, "rc": {}, "end": "A coroa e sua."})
                    await ws.send(json.dumps(CAREER))
                if m.startswith('krem,'):  # C8: revanche vencida de uma vez, com o Lenda
                    CAREER["rem"] = CAREER.get("rem", 0) | 1 << int(m[5:])
                    await ws.send(json.dumps({"t": "kb", "r": int(m[5:]), "round": 2, "you": 2, "them": 0, "fmt": [0, 1, 0],
                                              "res": [1, 1, -1], "yv": [61200, 21333, 0], "hv": [62900, 14824, 0],
                                              "done": 1, "won": 1, "rm": 1, "ld": 1}))
                    await ws.send(json.dumps(CAREER))
                if m == 'kexp':  # Ct10: backup da carreira (400 bytes em hex)
                    await ws.send(json.dumps({"t": "kx", "v": 2, "ck": 4242, "d": "02" + "ab" * 399}))
                if m.startswith('kimp,'):
                    ok = m.startswith('kimp,4242,02') and len(m) == len('kimp,4242,') + 800
                    CAREER["msg"] = "Carreira restaurada!" if ok else "Backup invalido ou de outra versao"
                    await ws.send(json.dumps(CAREER))
                    CAREER["msg"] = ""
                if m == 'kplus':
                    CAREER.update({"plus": CAREER.get("plus", 0) + 1, "cur": 0, "beat": 0, "msg": "Nova Coroa+1"})
                    await ws.send(json.dumps(CAREER))
                    CAREER["msg"] = ""
                if m.startswith('kstory,'):
                    CAREER["story"] |= 1 << int(m[7:])
                if m.startswith('kpart,'):
                    a = [int(x) for x in m.split(',')[1:3]]
                    c = CAREER["cars"][0]
                    c[3][a[1]] += 1
                    CAREER["cr"] -= CAREER["pc"][c[3][a[1]] - 1]
                    c[1] += 12
                    CAREER["msg"] = "peca instalada"
                    await ws.send(json.dumps(CAREER))
                    CAREER["msg"] = ""
                if m.startswith('kev,'):
                    await ws.send(json.dumps({"t": "ko", "ev": int(m[4:]), "won": 1, "place": 1, "pts": 0, "stars": 3,
                                              "rep": 150, "cr": 400, "first": 0, "ms": 61200, "nf": 4}))
                if m.startswith('kbat,') or m == 'knext':
                    rnd = RACE.get("kb", 0)
                    res = [1, -1, -1] if rnd == 0 else [1, 1, -1]
                    RACE["kb"] = rnd + 1
                    await ws.send(json.dumps({"t": "kb", "r": 0, "round": rnd + 1, "you": rnd + 1, "them": 0,
                                              "fmt": [0, 1, 0], "res": res, "yv": [61200, 21333, 0],
                                              "hv": [62900, 14824, 0], "done": int(rnd == 1), "won": int(rnd == 1)}))
                if m.startswith('kprize,'):
                    CAREER["beat"] = 1
                    CAREER["cur"] = 1
                    CAREER["cars"].append([2, 232, "D", [1, 1, 1, 1, 1, 1], "ffd600", "1c1c22", 3, 1, 0, 60])
                    await ws.send(json.dumps(CAREER))
                log.write(m + "\n")
            log.flush()
    finally:
        t.cancel()


async def main():
    async with websockets.serve(handler, '127.0.0.1', WS_PORT):
        await asyncio.Future()

asyncio.run(main())
