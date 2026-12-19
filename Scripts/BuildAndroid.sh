#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
bash "$ROOT/Scripts/Prepare.sh"
"$UE_ROOT/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$ROOT/BattleRoyale.uproject" -platform=Android -cookflavor=ASTC -clientconfig=Development -build -cook -stage -package -archive -archivedirectory="$ROOT/Artifacts/Android" -unattended
