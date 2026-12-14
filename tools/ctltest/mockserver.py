"""Servidor falso do M5Stick para testar o controle no PC.

Serve web/controller.html na porta 8080 e um WebSocket na 81 que imita o
jogo: manda telemetria, eventos e desempenho, responde ao ping e grava os
comandos recebidos (pacotes binarios decodificados) num arquivo de log.

    python3 tools/ctltest/mockserver.py web/controller.html /tmp/log.txt [porta_ws]

O controle se conecta na porta do WebSocket passada em ?ws= (81 no aparelho).
"""
import asyncio, json, http.server, threading, sys, random, os
import websockets

html = open(sys.argv[1], 'rb').read()
music_dir = os.path.join(os.path.dirname(os.path.abspath(sys.argv[1])), 'music')

CATALOG = {"t": "l", "tr": [["sol", "Por do Sol", "Entardecer", "horizonteroxo", 2],
                            ["orla", "Orla", "Amanhecer na praia", "orlaproibida", 0],
                            ["porto", "Porto Brasa", "Porto ao anoitecer", "conteiner808", 3],
                            ["neon", "Grade Neon", "Grade Neon", "horizonteroxo", 1],
                            ["zigue", "Zigue-Zague", "Tarde na serra", "valetaturbo", 0],
                            ["kiri", "Monte Kiri", "Noite no Monte Kiri", "descidadekiri", 0],
                            ["garagem", "Garagem Espiral", "Garagem a noite", "neonnachuva", 0]],
           "md": [["da", "Drift Attack", 3, 0], ["solo", "Drift Solo", 2, 0], ["trem", "Trem de Drift", 3, 0],
                  ["corrida", "Corrida", 3, 1]],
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


RACE = {"on": False, "ai": [1, 5]}
RESULT = {"t": "r", "e": [[0, "Raijin", 101230], [1, "Proto", 103400], [0, "Lince", 104010], [0, "Orca", 0],
                          [0, "Kumo", 0], [0, "Bisao", 0]]}


async def handler(ws):
    async def tel():
        i = 0
        while True:
            i += 1
            await ws.send(json.dumps({"t": "s", "st": 2, "sc": 4321, "pd": 512, "m": 3, "sp": 137, "lap": 2,
                                      "laps": 3, "tm": 1000, "bl": 0, "hi": 9000, "dr": 1,
                                      "ps": 2 if RACE["on"] else 0, "pn": 6, "nt": 100}))
            if i == 1:
                await ws.send(json.dumps({"t": "c", "as": 1, "ph": 1, "pm": 0.8, "sl": 0, "mu": 1}))
                await ws.send(json.dumps(CATALOG))
            if i == 5:
                await ws.send(json.dumps({"t": "e", "e": "bank", "v": 1234}))
                await ws.send(json.dumps({"t": "e", "e": "clip", "v": 1}))
                await ws.send(json.dumps({"t": "e", "e": "zone", "v": 3}))
                await ws.send(json.dumps({"t": "e", "e": "gutter", "v": 0}))
                await ws.send(json.dumps({"t": "e", "e": "medal", "v": 2 * 4 + 3}))
                await ws.send(json.dumps({"t": "b", "base": 2340, "len": 420, "lm": 52, "ang": 180, "ad": 52,
                                          "spd": 150, "sk": 138, "tr": 300, "tn": 3, "w": 1, "sv": 0,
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
                    await ws.send(json.dumps(CATALOG))
                if m.startswith('pt,'):
                    a = m.split(',')
                    if int(a[1]) == CATALOG["sel"][2]:
                        CATALOG["pt"] = [a[2], a[3], int(a[4])]
                    await ws.send(json.dumps(CATALOG))
                if m == 'start' and RACE["on"]:
                    await ws.send(json.dumps(RESULT))
                if m.startswith('ai,'):
                    RACE["ai"] = [int(x) for x in m.split(',')[1:3]]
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
                log.write(m + "\n")
            log.flush()
    finally:
        t.cancel()


async def main():
    async with websockets.serve(handler, '127.0.0.1', WS_PORT):
        await asyncio.Future()

asyncio.run(main())
