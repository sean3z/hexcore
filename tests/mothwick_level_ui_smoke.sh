#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
# shellcheck source=resolve_godot.sh
source "$ROOT/tests/resolve_godot.sh"
PACK="${MOTHWICK_PACK:-${HEXCORE_CAMPAIGN_ROOT:?set HEXCORE_CAMPAIGN_ROOT}/mothwick_vale}"

if ! GODOT_BIN="$(resolve_godot)"; then
  echo "MOTHWICK_LEVEL_UI_SKIP no Godot binary (set GODOT or GODOT_BIN)"
  exit 0
fi

LOG="$(mktemp)"
trap 'rm -f "$LOG"' EXIT

set +e
"$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --campaign "$PACK" --demo-party --mothwick-level-ui-smoke >"$LOG" 2>&1
status=$?
set -e
cat "$LOG"
if grep -q "MOTHWICK_LEVEL_UI_OK" "$LOG"; then
  echo "MOTHWICK_LEVEL_UI_OK"
  exit 0
fi
echo "mothwick level-up UI smoke failed (status $status)" >&2
exit 1
