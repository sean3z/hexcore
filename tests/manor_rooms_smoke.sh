#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
GODOT_BIN="${GODOT_BIN:-godot}"
LOG="$(mktemp)"
trap 'rm -f "$LOG"' EXIT

"$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --manor-rooms-smoke --demo-party >"$LOG" 2>&1
cat "$LOG"
if grep -q "MANOR_ROOMS_SMOKE_OK" "$LOG"; then
  echo "MANOR_ROOMS_SMOKE_OK"
  exit 0
fi
echo "manor rooms smoke failed" >&2
exit 1
