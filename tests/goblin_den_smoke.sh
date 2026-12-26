#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
GODOT_BIN="${GODOT_BIN:-godot}"
PACK="${GOBLIN_DEN_PACK:-$ROOT/tests/fixtures/goblin_den}"
LOG="$(mktemp)"
trap 'rm -f "$LOG"' EXIT

set +e
"$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --campaign "$PACK" --demo-party --goblin-den-smoke >"$LOG" 2>&1
status=$?
set -e
cat "$LOG"
if grep -q "GOBLIN_DEN_SMOKE_OK" "$LOG"; then
  echo "GOBLIN_DEN_SMOKE_OK"
  exit 0
fi
echo "goblin den smoke failed (status $status)" >&2
exit 1
