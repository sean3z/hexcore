#!/usr/bin/env bash
set -euo pipefail

STARTER="$(cd "$(dirname "$0")/.." && pwd)"
export HEXCORE_ROOT="${HEXCORE_ROOT:-$(cd "$STARTER/../.." && pwd)}"
export HEXCORE_GAME_ROOT="${HEXCORE_GAME_ROOT:-$STARTER}"
export HEXCORE_SCHEMA_ROOT="${HEXCORE_SCHEMA_ROOT:-$HEXCORE_ROOT/schemas/v1}"
export HEXCORE_DATA_ROOT="${HEXCORE_DATA_ROOT:-$HEXCORE_ROOT/data}"
export HEXCORE_ASSET_ROOT="${HEXCORE_ASSET_ROOT:-$STARTER}"
export HEXCORE_BUILD_DIR="${HEXCORE_BUILD_DIR:-$HEXCORE_ROOT/build-starter}"

if [[ ! -d "$STARTER/bin" ]] || ! ls "$STARTER/bin"/libhexcore* >/dev/null 2>&1; then
  "$STARTER/tools/build.sh"
fi

GODOT_BIN="${GODOT:-${GODOT_BIN:-godot}}"
output="$("$GODOT_BIN" --headless --path "$STARTER" -- --smoke 2>&1)"
echo "$output"
grep -q "STARTER_SMOKE_OK" <<<"$output"
echo "STARTER_CHECK_OK"
