<p align="center">
  <img src="docs/showcase/hero.gif" alt="DRIFT KING — 3D drifting on the M5StickS3, driven from your phone" width="100%">
</p>

<p align="center">
  <img alt="ESP32-S3" src="https://img.shields.io/badge/ESP32--S3-M5StickS3-ff6a0a?style=for-the-badge">
  <img alt="Arduino" src="https://img.shields.io/badge/Arduino-core%203.x-00b4ff?style=for-the-badge&logo=arduino&logoColor=white">
  <img alt="Software 3D" src="https://img.shields.io/badge/3D-software%20rendered-ff2aa8?style=for-the-badge">
  <a href="../../actions/workflows/ci.yml"><img alt="CI" src="https://img.shields.io/github/actions/workflow/status/raphntc/driftking-m5stick-s3/ci.yml?style=for-the-badge&label=CI"></a>
  <img alt="23 maps" src="https://img.shields.io/badge/maps-23-ffd600?style=for-the-badge">
  <img alt="12 cars" src="https://img.shields.io/badge/cars-12-ff2aa8?style=for-the-badge">
  <img alt="7 modes" src="https://img.shields.io/badge/modes-7-00e676?style=for-the-badge">
  <img alt="MIT license" src="https://img.shields.io/badge/license-MIT-3ee55e?style=for-the-badge">
</p>

<p align="center">
  <b>A 3D drift game that runs entirely inside an M5StickS3.</b><br>
  The M5Stick creates its own Wi‑Fi network and serves the controller:
  connect your phone, open the page and drive. No internet, no app.<br>
  <sub><a href="README.md">Versão em português</a></sub>
</p>

<p align="center">
  <a href="docs/showcase/trailer.mp4"><img src="docs/showcase/trailer.gif" alt="DriftKing trailer: maps, cars, night, rain, racing and TV cameras" width="720"></a><br>
  <sub>▶ 33 s trailer, filmed by the game itself (click for the <a href="docs/showcase/trailer.mp4">MP4</a>; no audio)</sub>
</p>

---

## Contents

- [In 3 steps](#in-3-steps)
- [See it in action](#see-it-in-action)
- [The 23 maps](#the-23-maps)
- [The 12 cars](#the-12-cars)
- [Game modes](#game-modes)
- [Career: the King's List](#career-the-kings-list)
- [Features](#features)
- [What you need](#what-you-need)
- [Installing](#installing)
- [How to play](#how-to-play)
- [How it works](#how-it-works)
- [Project layout](#project-layout)
- [Development and simulator](#development-and-simulator)
- [Credits](#credits)
- [License](#license)

## In 3 steps

<p align="center">
  <img src="docs/showcase/aparelho.png" alt="The M5StickS3 next to the phone, which is the wheel and the pedals" width="760">
</p>

1. **Flash** `DriftKing/DriftKing.ino` to the M5StickS3 ([installing](#installing)).
2. **Connect** the phone to the `DriftKing-XXXX` Wi‑Fi using the QR code on the screen; the controller opens at `http://192.168.4.1`.
3. **Drive**: phone in landscape, wheel on the left, pedals on the right, and hold that drift.

The game and the controller are in Brazilian Portuguese.

## See it in action

Everything below was filmed by the game itself (the same code as the M5Stick,
running on a PC) with `tools/showcase/make_all.sh`.

<table>
<tr>
<td align="center" width="50%"><img src="docs/showcase/combo.gif" alt="Drift combo raising the multiplier"><br><b>Combo</b> · hold the drift and the multiplier climbs to ×5</td>
<td align="center" width="50%"><img src="docs/showcase/zona.gif" alt="Drift zone and clipping point"><br><b>Zones and clipping points</b> · get close to the cones for more</td>
</tr>
<tr>
<td align="center"><img src="docs/showcase/fumaca.gif" alt="Tyre smoke in the vinyl colour"><br><b>Smoke</b> · from both wheels, thicker with angle; at ×5 it takes the vinyl colour</td>
<td align="center"><img src="docs/showcase/kiri.gif" alt="Downhill on Monte Kiri at night"><br><b>Touge</b> · Monte Kiri with gutter and hairpin medals</td>
</tr>
<tr>
<td align="center"><img src="docs/showcase/corrida.gif" alt="Race against 5 rivals"><br><b>Race</b> · up to 5 AI rivals, nitro charged by drifting</td>
<td align="center"><img src="docs/showcase/chuva.gif" alt="Rain at night with reflections"><br><b>Weather and time</b> · rain, fog, night with headlights</td>
</tr>
<tr>
<td align="center"><img src="docs/showcase/trem.gif" alt="Live event: the train crossing"><br><b>Living maps</b> · train, drawbridge, crane and blackout</td>
<td align="center"><img src="docs/showcase/farois.gif" alt="Pop-up headlights rising at dusk"><br><b>Details</b> · pop-up headlights, spinning wheels, brake lights</td>
</tr>
</table>

<p align="center">
  <img src="docs/showcase/controle.gif" alt="The phone controller: menus, garage paint, wheel, pedals and the 90s dashboard theme" width="560"><br>
  <sub>The phone controller: menus, live garage paint, wheel, pedals and the <i>90s dashboard</i> theme</sub>
</p>

## The 23 maps

<table>
<tr><td align="center" width="25%"><img src="docs/showcase/mapas/sol.png" alt="Por do Sol"><br><b>Por do Sol</b><br><sub>Entardecer</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/orla.png" alt="Orla"><br><b>Orla</b><br><sub>Amanhecer na praia</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/porto.png" alt="Porto"><br><b>Porto</b><br><sub>Porto ao anoitecer</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/neon.png" alt="Grade Neon"><br><b>Grade Neon</b><br><sub>Grade Neon</sub></td></tr>
<tr><td align="center" width="25%"><img src="docs/showcase/mapas/zigue.png" alt="Zigue-Zague"><br><b>Zigue-Zague</b><br><sub>Tarde na serra</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/kiri.png" alt="Monte Kiri"><br><b>Monte Kiri</b><br><sub>Noite no Monte Kiri</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/garagem.png" alt="Garagem Espiral"><br><b>Garagem Espiral</b><br><sub>Garagem à noite</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/festival.png" alt="Festival"><br><b>Festival</b><br><sub>Festival</sub></td></tr>
<tr><td align="center" width="25%"><img src="docs/showcase/mapas/centro.png" alt="Centro"><br><b>Centro</b><br><sub>Centro à tarde</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/elevado.png" alt="Elevado"><br><b>Elevado</b><br><sub>Elevado ao anoitecer</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/cneon.png" alt="Cidade Neon"><br><b>Cidade Neon</b><br><sub>Cidade Neon</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/cana.png" alt="Canavial"><br><b>Canavial</b><br><sub>Canavial à tarde</sub></td></tr>
<tr><td align="center" width="25%"><img src="docs/showcase/mapas/patio.png" alt="Pátio de Trem"><br><b>Pátio de Trem</b><br><sub>Pátio de trem ao anoitecer</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/aero.png" alt="Aeroporto"><br><b>Aeroporto</b><br><sub>Aeroporto abandonado</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/deserto.png" alt="Deserto"><br><b>Deserto</b><br><sub>Canyon do deserto</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/lago.png" alt="Lago Congelado"><br><b>Lago Congelado</b><br><sub>Lago congelado à noite</sub></td></tr>
<tr><td align="center" width="25%"><img src="docs/showcase/mapas/iroha.png" alt="Iroha Duplo"><br><b>Iroha Duplo</b><br><sub>Outono em Iroha</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/turnpike.png" alt="Turnpike"><br><b>Turnpike</b><br><sub>Amanhecer na Turnpike</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/sete.png" alt="Sete Curvas"><br><b>Sete Curvas</b><br><sub>Sete Curvas</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/passo.png" alt="Passo Velho"><br><b>Passo Velho</b><br><sub>Passo Velho ao anoitecer</sub></td></tr>
<tr><td align="center" width="25%"><img src="docs/showcase/mapas/quarto.png" alt="Quarto Gigante"><br><b>Quarto Gigante</b><br><sub>Quarto à tarde</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/dia.png" alt="Pista do Dia"><br><b>Pista do Dia</b><br><sub>Entardecer</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/rua.png" alt="Sua Rua"><br><b>Sua Rua</b><br><sub>Centro à tarde</sub></td></tr>
</table>

## The 12 cars

<p align="center">
  <img src="docs/showcase/garagem.png" alt="The 12 cars side by side" width="760">
</p>

<table>
<tr><td align="center" width="25%"><img src="docs/showcase/carros/00_proto.png" alt="Protótipo DK"><br><b>Protótipo DK</b> · class C<br><sub>the day-one car</sub></td><td align="center" width="25%"><img src="docs/showcase/carros/01_pardal.png" alt="Pardal R"><br><b>Pardal R</b> · class D<br><sub>light 80s hatch</sub></td><td align="center" width="25%"><img src="docs/showcase/carros/02_lince.png" alt="Lince S"><br><b>Lince S</b> · class D<br><sub>compact 90s coupé</sub></td><td align="center" width="25%"><img src="docs/showcase/carros/03_kitsune.png" alt="Kitsune G"><br><b>Kitsune G</b> · class D<br><sub>modern compact coupé</sub></td></tr>
<tr><td align="center" width="25%"><img src="docs/showcase/carros/04_daimyo.png" alt="Daimyo X"><br><b>Daimyo X</b> · class C<br><sub>4-door luxury sedan</sub></td><td align="center" width="25%"><img src="docs/showcase/carros/05_lincesx.png" alt="Lince SX"><br><b>Lince SX</b> · class C<br><sub>90s fastback with pop-up lights</sub></td><td align="center" width="25%"><img src="docs/showcase/carros/06_toro.png" alt="Toro E3"><br><b>Toro E3</b> · class B<br><sub>European three-box coupé</sub></td><td align="center" width="25%"><img src="docs/showcase/carros/07_kumo.png" alt="Kumo R"><br><b>Kumo R</b> · class B<br><sub>boxy 90s GT</sub></td></tr>
<tr><td align="center" width="25%"><img src="docs/showcase/carros/08_raijin.png" alt="Raijin 7"><br><b>Raijin 7</b> · class A<br><sub>curvy rotary coupé</sub></td><td align="center" width="25%"><img src="docs/showcase/carros/09_orca.png" alt="Orca 4"><br><b>Orca 4</b> · class A<br><sub>curvy 90s GT</sub></td><td align="center" width="25%"><img src="docs/showcase/carros/10_bisao.png" alt="Bisão GT"><br><b>Bisão GT</b> · class S<br><sub>muscle fastback</sub></td><td align="center" width="25%"><img src="docs/showcase/carros/11_fera.png" alt="Fera V8"><br><b>Fera V8</b> · class S<br><sub>wide modern sports car</sub></td></tr>
</table>

All original, low‑poly and built from the same pattern ([docs/CARROS.md](docs/CARROS.md), in Portuguese).
Beating a career rival gives you their car; after the crown each one gets a **Legend** version.

## Game modes

| Mode | How you win | Where |
|---|---|---|
| 🌀 **Drift** | most points in 3 laps; alone with a **ghost** and 3 stars per map, or against up to 5 rivals | 14 corner-heavy maps |
| 🏁 **Race** | first across the line; up to 5 AI rivals and **nitro** charged by drifting | 12 maps with straights |
| 🤝 **Tandem** | two heats swapping leader and chaser; a judge scores line, angle, style and proximity | 9 maps |
| ⛰️ **Touge** | cat and mouse downhill: the chaser gains the gap, an overtake wins the edge | 6 mountain roads |
| 📉 **Pressure** | a bar drains for whoever falls behind; empty bar, you lose | 8 road maps |
| 🚕 **Rush Hour** | drift attack in traffic: near-misses score, crashes cost | 4 city maps |
| 🅰️➡️🅱️ **Sprint A→B** | point to point against 3 rivals, with shortcuts and light traffic | Centro, Sete Curvas |

Every mode takes a **time of day** (day, dusk, night) and **weather** (dry,
rain, fog, snow), picked on the phone.

## Career: the King's List

Ten rivals, from #10 up to **The King**. Race each rival's league (4 events)
for **REP** and credits, complete the **feats** they ask for and challenge
them: the battle has 3 rounds and, if you win, **their car joins your garage**.
Upgrades (engine, turbo, tyres, suspension, steering, differential) raise the
car's rating up to its class limit. Progress is saved on the M5Stick, and the
phone can **back it up** to a file.

| # | Rival | Style | Car (the prize) | 3-round battle |
|:-:|---|---|:-:|---|
| 10 | **Duda "Careca"** | loud rookie, brakes late | <img src="docs/showcase/carros/02_lince.png" width="120" alt="Lince S"><br>Lince S | Race · Pôr do Sol → Drift · Orla → Race · Zigue-Zague |
| 9 | **Mika Sato** | stylish, high angle | <img src="docs/showcase/carros/03_kitsune.png" width="120" alt="Kitsune G"><br>Kitsune G | Drift · Orla → Tandem · Festival → Drift · Grade Neon |
| 8 | **Barbosa "Daimyo"** | heavy and steady, never crashes | <img src="docs/showcase/carros/04_daimyo.png" width="120" alt="Daimyo X"><br>Daimyo X | Race · Porto → Time attack · Pôr do Sol → Race · Zigue-Zague |
| 7 | **Iara Vento** | tandem master, glued to your bumper | <img src="docs/showcase/carros/05_lincesx.png" width="120" alt="Lince SX"><br>Lince SX | Tandem · Orla → Tandem · Monte Kiri → Race · Zigue-Zague |
| 6 | **Theo "Professor" Lange** | technical, perfect line | <img src="docs/showcase/carros/06_toro.png" width="120" alt="Toro E3"><br>Toro E3 | Tandem · Aeroporto → Drift · Grade Neon → Tandem · Orla |
| 5 | **Nina Raio** | aggressive on straights, nitro to the limit | <img src="docs/showcase/carros/07_kumo.png" width="120" alt="Kumo R"><br>Kumo R | Race · Deserto → Pressure · Canavial → Race · Turnpike |
| 4 | **Kenji Mori** | touge legend, runs at night | <img src="docs/showcase/carros/08_raijin.png" width="120" alt="Raijin 7"><br>Raijin 7 | Touge · Monte Kiri → Tandem · Iroha Duplo → Pressure · Turnpike |
| 3 | **Tom "Orca"** | pure speed, defends position | <img src="docs/showcase/carros/09_orca.png" width="120" alt="Orca 4"><br>Orca 4 | Race · Porto → Race · Pátio de Trem → Drift · Aeroporto |
| 2 | **Rex Bisão** | brute force, endless smoke | <img src="docs/showcase/carros/10_bisao.png" width="120" alt="Bisão GT"><br>Bisão GT | Drift · Lago Congelado → Pressure · Deserto → Race · Canavial |
| 1 | **The King (O Rei)** | complete, changes style every round | <img src="docs/showcase/carros/11_fera.png" width="120" alt="Fera V8"><br>Fera V8 | Race · Turnpike → Tandem · Iroha Duplo → Pressure · Zigue-Zague |

After the crown: **rematches** against each rival at their best (winning gives
the gold, fully upgraded **Legend** version of their car) and **New Crown+**,
the list again with tougher rivals and bigger prizes.

## Features

- 🏎️ **Software 3D** on the 240×135 screen: double buffer with DMA, dithered sky, fog, night with headlights and reflections, rain, translucent smoke, TV-style cameras and a replay with photo mode.
- 🛞 **Drift physics** at 120 Hz: slip angle, handbrake, clutch kick, weight transfer, dirt, snow and wet grip, three assist levels.
- 🎮 **Modes**: Drift (points, solo with ghost or with rivals), Race (position, nitro), Tandem with a judge (line, angle, style), Rush Hour traffic, city Sprint A→B, touge battles and the Pressure Battle.
- 🏆 **Career**: the King's List — 10 rivals and The King, leagues, upgrades, achievements, rematches, Legend cars and New Crown+.
- 🗺️ **23 maps** in five regions, including the Track of the Day and Your Street, generated on the device.
- 🚗 **12 original cars**, classes D→S, paint and vinyl in the garage.
- 📱 **Phone controller**: analog pedals, tilt steering, 4 layouts, gamepad support, minimap, rev counter, oldschool animated themes (VHS, arcade, 90s dashboard, LCD), CRT filter, career backup.
- 🎵 **Sound**: original eurobeat, phonk and synthwave that react to the combo, a theme per rival, oldschool radios and engine sound on both the M5Stick and the phone.

## What you need

| | |
|---|---|
| **Hardware** | M5StickS3 (ESP32‑S3, 8 MB flash) and a USB‑C cable |
| **Phone** | any smartphone with a browser (Android or iPhone) |
| **Software** | Arduino IDE 2.x, PlatformIO or arduino-cli |
| **Libraries** | M5Unified ≥ 0.2.8 (brings M5GFX) and WebSockets (Markus Sattler) |

## Installing

**Arduino IDE:** install the **esp32 by Espressif** boards (3.x) and the
**M5Unified** and **WebSockets** libraries, open `DriftKing/DriftKing.ino`,
choose the **M5StampS3** board (same ESP32‑S3 as the StickS3) with *USB CDC On
Boot* **Enabled**, *Flash Size* **8MB** and *Partition Scheme* **8M with spiffs
(3MB APP/1.5MB SPIFFS)**, and upload.

**PlatformIO:**

```sh
pio run -t upload
```

**arduino-cli:**

```sh
arduino-cli compile -u -p /dev/ttyACM0 \
  --fqbn "esp32:esp32:m5stack_stamp_s3:CDCOnBoot=cdc,FlashSize=8M,PartitionScheme=default_8MB" DriftKing
```

> The Wi‑Fi password is `AP_PASS` in `DriftKing/app.cpp` (at least 8
> characters). The default is `drift1234`.

## How to play

1. **Turn the M5Stick on.** After the loading screen (button A skips it) a
   **Wi‑Fi QR code** for `DriftKing-XXXX` appears. Scan it with the phone.
2. Once connected, the QR code changes to **http://192.168.4.1**. Many phones
   open the page by themselves.
3. Turn the phone sideways and tap **START**.
4. Drive **3 laps** scoring as many drift points as you can.

| Phone control | What it does |
|---|---|
| Wheel (left side) | drag sideways to steer; let go to centre |
| **ACELERA** | **analog** throttle: the higher your finger, the more gas |
| **FREIO** | analog brake; reverses when stopped |
| **FREIO DE MÃO** | handbrake: locks the rear and starts the drift |
| **CÂM** / **◀◀ TRÁS** | change camera / look back while held |
| **MENU** | quick race, career, modes (mode → map → car, time and weather), garage, top 10 and settings |
| ⚙ | settings: steering, pedals, assists, physics, camera, themes, music, diagnostics |
| **NITRO** | in Race mode: hold to burn the bar your drifting filled |
| 📻 | switch radio station |

The settings also offer four **layouts** (classic, left-handed, arcade ◀ ▶,
one hand). A Bluetooth **gamepad** takes over as soon as you press a button
(left stick or d-pad: steer; triggers: throttle and brake; A or RB: handbrake;
X or LB: nitro; Y: camera; Start: start).

| M5Stick button | Click | Hold |
|---|---|---|
| **A** (front) | start the race / skip loading | back to the title screen |
| **B** (side) | sound on/off | performance overlay (FPS, ms per stage) |

> **Tip:** enter the corner fast, tap the handbrake, countersteer and keep the
> throttle on to hold the car sideways.

## How it works

```
 Phone (browser)                             M5StickS3 (ESP32-S3)
 ┌──────────────────┐   HTTP :80  (page)     ┌───────────────────────────┐
 │ controller.html  │ ◄───────────────────── │ WebServer + captive DNS    │
 │ wheel/pedals     │   WebSocket :81        │ WebSocketsServer          │
 │                  │ ── "i,steer,gas,..." ─►│   └► Input                │
 │ score/vibration  │ ◄── JSON telemetry ── │ Game: 2D physics 120Hz    │
 └──────────────────┘     and events          │ software 3D →    240x135 │
                                             └───────────────────────────┘
```

- **Network:** the M5Stick is an access point (`DriftKing-XXXX`, 192.168.4.1)
  with captive DNS, so any address leads to the controller.
- **Protocol:** the phone sends `i,<steer>,<gas>,<brake>,<handbrake>` on every
  change and every 33 ms; the M5Stick answers with JSON telemetry at 10 Hz and
  events. If the controller drops mid-race, the game pauses.
- **Physics** (`game.cpp`): flat, top-down; velocity is split into longitudinal
  and lateral parts, and lateral grip falls with the handbrake or past ~13° of
  slip. That is the drift.
- **3D** (`render3d.cpp`, `game3d.cpp`): a chase camera, the ground first, then
  walls, props and cars sorted by distance (painter's algorithm), with clipping
  and fog. Cars come from a generator (`carmesh.cpp`) in three levels of
  detail, cached.

## Project layout

```
DriftKing/             the firmware (game, 3D, cars, maps, career, sound, Wi-Fi)
web/controller.html    the phone controller (embedded with gzip by tools/embed_html.py)
web/music/*.json       the soundtrack (own tracker format)
sim/                   PC simulator: tests, captures and the car showroom
tools/ctltest/         automated controller test (fake server + Playwright)
tools/showcase/        films this README's showcase and checks its links
.github/workflows/     CI: firmware, simulator and controller on every push
docs/                  images and design docs (in Portuguese)
```

## Development and simulator

```sh
./sim/run.sh                         # tests + captures + showroom (g++, python3, Pillow)
python3 tools/embed_html.py          # after editing web/controller.html or web/music/
./tools/ctltest/run.sh               # tests the controller (Playwright + fake server)
./tools/showcase/make_all.sh         # rebuilds the whole README showcase (g++, Pillow, ffmpeg, Playwright)
```

## Credits

- **Game, code, cars, maps and music:** original to this project; no real
  brand, car or track is reproduced.
- **Libraries:** [M5Unified/M5GFX](https://github.com/m5stack/M5Unified) and
  [arduinoWebSockets](https://github.com/Links2004/arduinoWebSockets).
- **Tools:** Arduino‑ESP32, Pillow, ffmpeg and Playwright (tests and showcase).
- **README images:** filmed by the game with `tools/showcase/`; the device
  picture is a montage until there is a real photo.

## License

[MIT](LICENSE) © 2026 Raphael Marques
