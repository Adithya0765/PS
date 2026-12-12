#!/bin/sh
# Headless verification for WHAT REMAINS.
# The game is Win32, but every rule lives in headers + game.cpp, so the whole
# simulation and the whole interface can be driven without a window.
set -e
cd "$(dirname "$0")/.."
CXX=${CXX:-g++}
FLAGS="-std=c++17 -O2 -Isrc -I."

echo "== build =="
$CXX $FLAGS tests/e2e.cpp src/game/game.cpp -o /tmp/wr_e2e
$CXX $FLAGS tests/path.cpp src/game/game.cpp -o /tmp/wr_path
$CXX $FLAGS tests/reach.cpp src/game/game.cpp -o /tmp/wr_reach

echo "== end-to-end (clicks, tab, releases, both endings) =="
/tmp/wr_e2e

echo "== optimal line =="
/tmp/wr_path

echo "== reachability (4000 randomised runs) =="
/tmp/wr_reach
