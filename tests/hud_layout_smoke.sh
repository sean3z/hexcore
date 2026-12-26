#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
GODOT_BIN="${GODOT_BIN:-godot}"

run_size() {
  local size="$1"
  local log
  log="$(mktemp)"
  "$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --hud-layout-smoke --hud-size="$size" --demo-party >"$log" 2>&1
  cat "$log"
  if ! grep -q "HEXCORE_HUD_LAYOUT_OK" "$log" || ! grep -q "HEXCORE_HOTBAR_FIT_OK demo" "$log" || ! grep -q "HEXCORE_HOTBAR_FIT_OK level5" "$log"; then
    echo "hud layout smoke failed at $size" >&2
    rm -f "$log"
    exit 1
  fi
  rm -f "$log"
}

run_size "1280x720"
run_size "1920x1080"
echo "HUD_LAYOUT_SMOKE_OK"
