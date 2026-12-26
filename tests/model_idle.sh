#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
# shellcheck source=resolve_godot.sh
source "$ROOT/tests/resolve_godot.sh"

if ! GODOT_BIN="$(resolve_godot)"; then
  echo "MODEL_IDLE_SKIP no Godot binary (set GODOT or GODOT_BIN)"
  exit 0
fi

LOG="$(mktemp)"
trap 'rm -f "$LOG"' EXIT
set +e
"$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --campaign "${HEXCORE_CAMPAIGN_ROOT:?set HEXCORE_CAMPAIGN_ROOT}/mothwick_vale" --demo-party --model-idle-check >"$LOG" 2>&1
status=$?
set -e
cat "$LOG"
if grep -q "MODEL_IDLE_OK" "$LOG"; then
  echo "MODEL_IDLE_OK"
  exit 0
fi
echo "model idle check failed (status $status)" >&2
exit 1
