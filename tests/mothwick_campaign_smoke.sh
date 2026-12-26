#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
# shellcheck source=resolve_godot.sh
source "$ROOT/tests/resolve_godot.sh"
PACK="${MOTHWICK_PACK:-$ROOT/campaign/mothwick_vale}"

if ! GODOT_BIN="$(resolve_godot)"; then
  echo "MOTHWICK_CAMPAIGN_SMOKE_SKIP no Godot binary (set GODOT or GODOT_BIN)"
  exit 0
fi

LOG="$(mktemp)"
trap 'rm -f "$LOG"' EXIT

set +e
"$GODOT_BIN" --headless --path "$ROOT/sample" -- --campaign "$PACK" --demo-party --mothwick-campaign-smoke >"$LOG" 2>&1
status=$?
set -e
cat "$LOG"
if grep -q "MOTHWICK_CAMPAIGN_SMOKE_OK" "$LOG"; then
  echo "MOTHWICK_CAMPAIGN_SMOKE_OK"
  exit 0
fi
echo "mothwick campaign smoke failed (status $status)" >&2
exit 1
