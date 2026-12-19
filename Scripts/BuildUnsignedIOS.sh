#!/usr/bin/env bash
# Development build only. No code signing identities, profiles or deployment.
set -euo pipefail
: "${UE_ROOT:?Set UE_ROOT to Unreal Engine 5.6}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
[[ "$(uname -s)" = Darwin ]] || { echo "Mac, iOS SDK and Unreal Editor required"; exit 1; }
cd "$ROOT"
test -s Content/Northshore/Maps/NS_Island.umap
test -s Content/Northshore/Parts/M_Field.uasset
xcodebuild -version
xcrun --sdk iphoneos --show-sdk-version
mkdir -p Saved Artifacts
work="$(mktemp -d "$ROOT/Saved/unsigned.XXXXXX")"
trap 'rm -rf "$work"' EXIT
export XCODE_XCCONFIG_FILE="$work/Unsigned.xcconfig"
cat > "$XCODE_XCCONFIG_FILE" <<'XCC'
CODE_SIGNING_ALLOWED = NO
CODE_SIGNING_REQUIRED = NO
CODE_SIGN_IDENTITY =
DEVELOPMENT_TEAM =
PROVISIONING_PROFILE_SPECIFIER =
XCC
touch "$work/start"
bash "$UE_ROOT/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun \
  -project="$ROOT/BattleRoyale.uproject" -target=BattleRoyale -platform=IOS -clientconfig=Development \
  -unattended -nop4 -utf8output -nocompileeditor -build -cook -map=/Game/Northshore/Maps/NS_Island \
  -stage -pak -iostore -package -archive -archivedirectory="$work/export"
python3 Scripts/CollectIOS.py "$work" "$ROOT"
