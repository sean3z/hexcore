#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
GODOT_BIN="${GODOT_BIN:-godot}"
LOG="$(mktemp)"
trap 'rm -f "$LOG"' EXIT

"$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --creation-smoke >"$LOG" 2>&1
cat "$LOG"
if grep -q "Invalid color" "$LOG"; then
  echo "creation smoke failed: invalid color in log" >&2
  exit 1
fi
if grep -q "HEXCORE_CREATION_SMOKE_OK" "$LOG" && grep -q "HEXCORE_PREVIEW_IDLE_OK Idle" "$LOG" && grep -q "HEXCORE_STAGE_COLORS_OK" "$LOG" && grep -q "HEXCORE_SAVE_EMPTY_NAME_OK" "$LOG" && grep -q "HEXCORE_SAVE_OK" "$LOG" && grep -q "HEXCORE_DEFAULT_COMBOS_OK" "$LOG"; then
  echo "CREATION_SMOKE_OK"
  exit 0
fi
echo "creation smoke failed" >&2
exit 1
