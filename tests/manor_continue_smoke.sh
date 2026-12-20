#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
GODOT_BIN="${GODOT_BIN:-godot}"
SAVE_LOG="$(mktemp)"
LOAD_LOG="$(mktemp)"
trap 'rm -f "$SAVE_LOG" "$LOAD_LOG"' EXIT

"$GODOT_BIN" --headless --path "$ROOT/sample" -- --continue-save-smoke --demo-party >"$SAVE_LOG" 2>&1
cat "$SAVE_LOG"
if ! grep -q "MANOR_CONTINUE_SAVE_OK" "$SAVE_LOG"; then
  echo "continue save smoke failed" >&2
  exit 1
fi

"$GODOT_BIN" --headless --path "$ROOT/sample" -- --continue-smoke --demo-party >"$LOAD_LOG" 2>&1
cat "$LOAD_LOG"
if grep -q "MANOR_CONTINUE_SMOKE_OK" "$LOAD_LOG"; then
  echo "MANOR_CONTINUE_SMOKE_OK"
  exit 0
fi
echo "continue smoke failed" >&2
exit 1
