#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
GODOT_BIN="${GODOT_BIN:-godot}"
LOG="$(mktemp)"
trap 'rm -f "$LOG"' EXIT

"$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --manor-campaign-smoke --demo-party >"$LOG" 2>&1
cat "$LOG"
if grep -q "MANOR_CAMPAIGN_SMOKE_OK" "$LOG"; then
  CONT_LOG="$(mktemp)"
  "$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --continue --demo-party --continue-ending-smoke >"$CONT_LOG" 2>&1
  cat "$CONT_LOG"
  if grep -q "MANOR_CONTINUE_ENDING_SMOKE_OK" "$CONT_LOG" && grep -q "modal=false" "$CONT_LOG"; then
    rm -f "$CONT_LOG"
    echo "MANOR_CAMPAIGN_SMOKE_OK"
    exit 0
  fi
  rm -f "$CONT_LOG"
  echo "continue on ending save left the modal visible" >&2
  exit 1
fi
echo "manor campaign smoke failed" >&2
exit 1
