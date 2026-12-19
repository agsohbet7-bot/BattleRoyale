#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
python3 Tests/content.py
python3 Tests/package.py
python3 -m compileall -q Art Scripts Tests
c++ -std=c++17 -Wall -Wextra -Werror -pedantic Tests/rules.cpp -o "$tmp/rules"
"$tmp/rules"
for script in Scripts/*.sh; do bash -n "$script"; done
