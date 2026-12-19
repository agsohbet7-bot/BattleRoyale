#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
file="$(mktemp)"
trap 'rm -f "$file"' EXIT
python3 Tests/CheckArt.py
c++ -std=c++17 -O2 -Wall -Wextra -Wshadow -pedantic -I Source/BattleRoyale Tests/Simulation.cpp -o "$file"
"$file"
