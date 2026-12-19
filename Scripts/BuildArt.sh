#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
export KH_REGIONS="$(mktemp -d)"
trap 'rm -f "$KH_REGIONS/Map0.txt" "$KH_REGIONS/Map1.txt" "$KH_REGIONS/export"; rmdir "$KH_REGIONS"' EXIT
c++ -std=c++17 -O2 -I Source/BattleRoyale Scripts/ExportRegion.cpp -o "$KH_REGIONS/export"
"$KH_REGIONS/export" "$KH_REGIONS"
blender -b --factory-startup -t 4 --python-exit-code 1 -P Art/Source/Foundry.py
