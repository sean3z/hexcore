#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
GODOT_BIN="${GODOT_BIN:-godot}"
LOG="$(mktemp)"
trap 'rm -f "$LOG"' EXIT

"$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --inventory-smoke --demo-party >"$LOG" 2>&1
cat "$LOG"
if grep -q "INVENTORY_SMOKE_OK" "$LOG"; then
  echo "INVENTORY_SMOKE_OK"
  exit 0
fi
echo "inventory smoke failed" >&2
exit 1
