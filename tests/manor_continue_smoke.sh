#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
GODOT_BIN="${GODOT_BIN:-godot}"
SAVE_LOG="$(mktemp)"
LOAD_LOG="$(mktemp)"
PARTY_LOG="$(mktemp)"
trap 'rm -f "$SAVE_LOG" "$LOAD_LOG" "$PARTY_LOG"' EXIT

run_continue() {
  local label="$1"
  shift
  "$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --continue-save-smoke "$@" >"$SAVE_LOG" 2>&1
  cat "$SAVE_LOG"
  if ! grep -q "MANOR_CONTINUE_SAVE_OK" "$SAVE_LOG"; then
    echo "continue save smoke failed ($label)" >&2
    exit 1
  fi

  "$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --continue-smoke "$@" >"$LOAD_LOG" 2>&1
  cat "$LOAD_LOG"
  if ! grep -q "MANOR_CONTINUE_SMOKE_OK" "$LOAD_LOG"; then
    echo "continue smoke failed ($label)" >&2
    exit 1
  fi
}

run_continue "demo-party" --demo-party

"$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --party-smoke >"$PARTY_LOG" 2>&1
cat "$PARTY_LOG"
if ! grep -q "HEXCORE_PARTY_SAVED" "$PARTY_LOG"; then
  echo "created-character party smoke failed to save a sheet" >&2
  exit 1
fi

run_continue "created-character" --party=user://party_smoke_fighter.json

echo "MANOR_CONTINUE_SMOKE_OK"
