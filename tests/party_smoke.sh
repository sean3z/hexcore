#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
GODOT_BIN="${GODOT_BIN:-godot}"
LOG="$(mktemp)"
trap 'rm -f "$LOG"' EXIT

"$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --party-smoke >"$LOG" 2>&1
cat "$LOG"
if grep -q "HEXCORE_PARTY_SAVED" "$LOG" && grep -q "HEXCORE_PARTY_LOADED" "$LOG" && grep -q "HEXCORE_PARTY_FEATURES_OK" "$LOG" && grep -q "HEXCORE_PARTY_SMOKE_OK" "$LOG"; then
  echo "PARTY_SMOKE_OK"
  exit 0
fi
echo "party smoke failed" >&2
exit 1
