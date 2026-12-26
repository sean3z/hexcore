#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
GODOT_BIN="${GODOT_BIN:-godot}"
LOG="$(mktemp)"
trap 'rm -f "$LOG"' EXIT

"$GODOT_BIN" --headless --path "$ROOT/sample" -- --theme-smoke >"$LOG" 2>&1
cat "$LOG"
grep -q "THEME_SMOKE_OK" "$LOG"
echo "THEME_SMOKE_OK"
