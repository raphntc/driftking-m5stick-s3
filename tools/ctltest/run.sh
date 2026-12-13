#!/bin/sh
# Roda o teste do controle: servidor falso + Playwright. Saida em tools/ctltest/out
set -e
cd "$(dirname "$0")/../.."
mkdir -p tools/ctltest/out
python3 tools/ctltest/mockserver.py web/controller.html tools/ctltest/out/log.txt &
SRV=$!
trap 'kill $SRV 2>/dev/null' EXIT
sleep 1
NODE_PATH=${NODE_PATH:-$(npm root -g)} node tools/ctltest/test.js tools/ctltest/out tools/ctltest/out/log.txt
