#!/bin/sh
# Parte 16 · regenerates the whole README showcase (docs/showcase) from the
# game itself: map banners, the hero GIF, the mechanics, the trailer, the
# cars, the phone controller video and the device montage; then checks that
# the READMEs point only at files that exist.
#   ./tools/showcase/make_all.sh            (needs g++, python3 + pillow, ffmpeg, node + playwright)
set -e
cd "$(dirname "$0")/../.."
OUT=$(mktemp -d)
# 1. the phone controller (Playwright + the fake M5Stick), also used by the montage
mkdir -p tools/ctltest/out
python3 tools/ctltest/mockserver.py web/controller.html "$OUT/log.txt" &
SRV=$!
trap 'kill $SRV 2>/dev/null; rm -rf "$OUT"' EXIT
sleep 1
NODE_PATH=${NODE_PATH:-$(npm root -g)} node tools/showcase/phone.js "$OUT"
ffmpeg -y -loglevel error -i "$OUT/controle.webm" -vf "fps=10,scale=520:-1:flags=lanczos,split[a][b];[a]palettegen=max_colors=96:stats_mode=diff[p];[b][p]paletteuse=dither=none:diff_mode=rectangle" docs/showcase/controle.gif
ffmpeg -y -loglevel error -ss 6 -i "$OUT/controle.webm" -frames:v 1 tools/ctltest/out/ctl_drive.png
# 2. everything filmed from the game
python3 tools/showcase/make_all.py
# 3. the READMEs point only at files that exist
python3 tools/showcase/check_links.py README.md README.en.md
