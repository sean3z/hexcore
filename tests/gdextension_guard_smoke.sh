#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
GODOT_BIN="${GODOT_BIN:-godot}"
LOG="$(mktemp)"
trap 'rm -f "$LOG"' EXIT

"$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --gdextension-guard-smoke >"$LOG" 2>&1
status=$?
cat "$LOG"
if [[ "$status" -ne 0 ]]; then
  echo "gdextension guard smoke aborted with status $status" >&2
  exit 1
fi
if grep -q "GDEXTENSION_GUARD_SMOKE_OK" "$LOG"; then
  echo "GDEXTENSION_GUARD_SMOKE_OK"
  exit 0
fi
echo "gdextension guard smoke failed" >&2
exit 1
