#!/usr/bin/env bash
# Standalone entry point on a Mac with a UE 5.6 source checkout and dependencies.
set -euo pipefail
: "${UE_ROOT:?Set UE_ROOT to Unreal Engine 5.6}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
[[ "$(uname -s)" = Darwin ]] || { echo "Unreal Editor for macOS is required"; exit 1; }
cd "$UE_ROOT"
ue="$PWD"
project="$ROOT/BattleRoyale.uproject"
build="$ue/Engine/Build/BatchFiles/Mac/Build.sh"
if [[ ! -f Engine/Binaries/DotNET/UnrealBuildTool/UnrealBuildTool.dll ]]; then
    bash GenerateProjectFiles.sh -project="$project" -game -engine
fi
test -f Engine/Binaries/DotNET/UnrealBuildTool/UnrealBuildTool.dll
if [[ ! -f Engine/Build/InstalledBuild.txt ]]; then
    bash "$build" ShaderCompileWorker Mac Development -architecture=arm64
fi
bash "$build" BattleRoyaleEditor Mac Development -project="$project" -architecture=arm64
df -h .
editor="$ue/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
test -x "$editor"
cd "$ROOT"
mkdir -p Saved
rm -f Saved/Northshore.ready
"$editor" "$project" -unattended -nosplash -NoSound -NullRHI -NoP4 -stdout -FullStdOutLogOutput \
    -ExecutePythonScript="$ROOT/Scripts/BuildNorthshore.py"
test -s Saved/Northshore.ready
test -s Content/Northshore/Maps/NS_Island.umap
test -s Content/Northshore/Parts/M_Field.uasset
cat Saved/Northshore.ready
