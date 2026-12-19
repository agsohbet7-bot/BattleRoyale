#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
file="$(mktemp)"
trap 'rm -f "$file"' EXIT
python3 Tests/CheckArt.py
python3 Tests/PackageChecks.py
c++ -std=c++17 -O2 -Wall -Wextra -Wshadow -pedantic -I Source/BattleRoyale Tests/Motion.cpp -o "$file"
"$file"
c++ -std=c++17 -O2 -Wall -Wextra -Wshadow -pedantic -I Source/BattleRoyale Tests/Social.cpp -o "$file"
"$file"
c++ -std=c++17 -O2 -Wall -Wextra -Wshadow -pedantic -I Source/BattleRoyale Tests/Simulation.cpp -o "$file"
"$file"
