#!/bin/sh
# Compila e roda o simulador do jogo no PC (testes + capturas de tela).
set -e
cd "$(dirname "$0")/.."
rm -rf sim/out && mkdir -p sim/out
g++ -O2 -std=c++17 -Wall -DDK_HOST_SIM -I DriftKing sim/sim.cpp DriftKing/game.cpp DriftKing/game3d.cpp DriftKing/render3d.cpp DriftKing/carmesh.cpp DriftKing/cars.cpp DriftKing/content.cpp DriftKing/scenery.cpp DriftKing/career.cpp DriftKing/duel.cpp DriftKing/traffic.cpp DriftKing/city.cpp DriftKing/engine.cpp DriftKing/replay.cpp DriftKing/gen.cpp -o sim/dksim
./sim/dksim sim/out
python3 sim/render.py sim/out

# tela de carregamento 3D
rm -rf sim/out_loading && mkdir -p sim/out_loading
g++ -O2 -std=c++17 -Wall -DDK_HOST_SIM -I DriftKing sim/sim_loading.cpp DriftKing/loading.cpp DriftKing/render3d.cpp DriftKing/carmesh.cpp DriftKing/cars.cpp -o sim/dkload
./sim/dkload sim/out_loading 90
python3 sim/render.py sim/out_loading

# showroom dos carros (CARROS.md K1)
rm -rf sim/out_cars && mkdir -p sim/out_cars
g++ -O2 -std=c++17 -Wall -DDK_HOST_SIM -I DriftKing sim/showroom.cpp DriftKing/render3d.cpp DriftKing/carmesh.cpp DriftKing/cars.cpp -o sim/dkshow
./sim/dkshow sim/out_cars
python3 sim/showroom.py sim/out_cars

# fisica 2.0 (MECANICAS.md F1)
g++ -O2 -std=c++17 -Wall -DDK_HOST_SIM -I DriftKing sim/phys_test.cpp DriftKing/game.cpp DriftKing/game3d.cpp DriftKing/render3d.cpp DriftKing/carmesh.cpp DriftKing/cars.cpp DriftKing/content.cpp DriftKing/scenery.cpp DriftKing/duel.cpp DriftKing/traffic.cpp DriftKing/city.cpp DriftKing/engine.cpp DriftKing/replay.cpp DriftKing/gen.cpp -o sim/dkphys
./sim/dkphys
