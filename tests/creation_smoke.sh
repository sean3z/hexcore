#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
GODOT_BIN="${GODOT_BIN:-godot}"
LOG="$(mktemp)"
trap 'rm -f "$LOG"' EXIT

"$GODOT_BIN" --headless --path "$ROOT/sample" -- --creation-smoke >"$LOG" 2>&1
cat "$LOG"
if grep -q "HEXCORE_CREATION_SMOKE_OK" "$LOG" && grep -q "HEXCORE_PREVIEW_IDLE_OK Idle" "$LOG"; then
  echo "CREATION_SMOKE_OK"
  exit 0
fi
echo "creation smoke failed" >&2
exit 1
