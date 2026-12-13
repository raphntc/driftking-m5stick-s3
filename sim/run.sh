#!/bin/sh
# Compila e roda o simulador do jogo no PC (testes + capturas de tela).
set -e
cd "$(dirname "$0")/.."
mkdir -p sim/out
g++ -O2 -std=c++17 -Wall -DDK_HOST_SIM -I DriftKing sim/sim.cpp DriftKing/game.cpp -o sim/dksim
./sim/dksim sim/out
python3 sim/render.py sim/out
