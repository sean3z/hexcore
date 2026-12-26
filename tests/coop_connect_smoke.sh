#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
GODOT_BIN="${GODOT_BIN:-godot}"
LOG="$(mktemp)"
trap 'rm -f "$LOG"' EXIT

set +e
timeout 20 "$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --coop-connect-smoke --join 127.0.0.1:1 >"$LOG" 2>&1
status=$?
set -e
cat "$LOG"
if ! grep -Eq "No host answered|Could not join" "$LOG"; then
  echo "co-op connect failure message missing" >&2
  exit 1
fi
if ! grep -q "COOP_CONNECT_ERROR_OK" "$LOG"; then
  echo "co-op connect smoke marker missing" >&2
  exit 1
fi
echo "COOP_CONNECT_SMOKE_OK"
