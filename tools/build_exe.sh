#!/usr/bin/env bash

set -euo pipefail
cd "$(dirname "$0")/.."

LEVEL="${1:-levels/level.json}"
: "${GODOT:?set GODOT to the Godot console executable}"
ROOT="$(pwd -W 2>/dev/null || pwd)"

[ -f godot/project/bin/td_godot.dll ] || { echo "build td_godot first (see docs/EXE_PIPELINE.md)"; exit 1; }

cp "$LEVEL" godot/project/level.json
trap 'rm -f godot/project/level.json' EXIT

[ -f godot/project/.godot/extension_list.cfg ] || "$GODOT" --headless --path godot/project --import

mkdir -p dist
"$GODOT" --headless --path godot/project --export-release "Windows Desktop" "$ROOT/dist/TowerDefence.exe"

cp -n godot/project/bin/td_godot.dll dist/
echo "Done: dist/TowerDefence.exe"
