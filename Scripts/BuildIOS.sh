#!/usr/bin/env bash
set -euo pipefail
: "${UE_ROOT:?Set UE_ROOT to the installed Unreal Engine directory}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
if [[ "$(uname -s)" != Darwin ]]; then echo "macOS required"; exit 1; fi
xcodebuild -version
bash "$ROOT/Scripts/Prepare.sh"
"$UE_ROOT/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$ROOT/BattleRoyale.uproject" -platform=IOS -clientconfig=Development -build -cook -stage -package -archive -archivedirectory="$ROOT/Artifacts/iOS" -unattended
