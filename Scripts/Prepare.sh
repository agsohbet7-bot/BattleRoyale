#!/usr/bin/env bash
set -euo pipefail
: "${UE_ROOT:?UE_ROOT must point to the Unreal Engine 5.6 installation}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
case "$(uname -s)" in
 Darwin) PLATFORM=Mac; EDITOR="$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor";;
 Linux) PLATFORM=Linux; EDITOR="$UE_ROOT/Engine/Binaries/Linux/UnrealEditor";;
 *) echo "Use the Editor on Windows"; exit 1;;
esac
"$UE_ROOT/Engine/Build/BatchFiles/$PLATFORM/Build.sh" BattleRoyaleEditor "$PLATFORM" Development -Project="$ROOT/BattleRoyale.uproject" -WaitMutex
"$EDITOR" "$ROOT/BattleRoyale.uproject" -ExecutePythonScript="$ROOT/Content/Python/init_unreal.py" -unattended -nop4 -nullrhi -nosplash
test -s "$ROOT/Content/KH/M_Field.uasset"
