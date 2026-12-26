#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
# shellcheck source=resolve_godot.sh
source "$ROOT/tests/resolve_godot.sh"

if ! GODOT_BIN="$(resolve_godot)"; then
  echo "FRAME_TIME_SKIP no Godot binary (set GODOT or GODOT_BIN)"
  exit 0
fi

run_area() {
  local pack="$1"
  local log
  log="$(mktemp)"
  set +e
  "$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --campaign "$pack" --demo-party --frame-bench >"$log" 2>&1
  local status=$?
  set -e
  cat "$log"
  if ! grep -q "HEXCORE_FRAME_BENCH_OK" "$log"; then
    echo "frame time bench failed for $pack (status $status)" >&2
    rm -f "$log"
    exit 1
  fi
  rm -f "$log"
}

run_area "${HEXCORE_CAMPAIGN_ROOT:?set HEXCORE_CAMPAIGN_ROOT}/mothwick_vale"
run_area "$ROOT/tests/fixtures/briarwatch_manor"
echo "FRAME_TIME_OK"
