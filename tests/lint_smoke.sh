#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
GODOT_BIN="${GODOT_BIN:-godot}"
TMP="$(mktemp -d)"
LOG="$(mktemp)"
trap 'rm -rf "$TMP" "$LOG"' EXIT

mkdir -p "$TMP/data" "$TMP/examples" "$TMP/campaigns"
cp -a "$ROOT/data/srd51" "$TMP/data/srd51"
cp -a "$ROOT/tests/fixtures/briarwatch_manor" "$TMP/tests/fixtures/briarwatch_manor"
cp -a "$ROOT/tests/fixtures/briarwatch_manor" "$TMP/campaigns/briarwatch_manor"
cp -a "$ROOT/examples/rules.yaml" "$TMP/examples/rules.yaml"
ln -s "$ROOT/schemas" "$TMP/schemas"
ln -s "$ROOT/assets" "$TMP/assets"
# Break a shipped creature so campaign load must refuse the pack.
python3 - <<PY
from pathlib import Path
p = Path("$TMP/data/srd51/creatures/skeleton.yaml")
p.write_text(p.read_text().replace("hit_points: 13", "hit_points: 0"))
PY

# Point the sample at the broken pack by swapping data via a copied project tree.
mkdir -p "$TMP/sample"
cp -a "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}/." "$TMP/sample/"
# sample looks at ../data
set +e
timeout 20 "$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --demo-party >"$LOG" 2>&1
status=$?
set -e
cat "$LOG"
if [[ "$status" -eq 0 ]]; then
  echo "broken pack unexpectedly started" >&2
  exit 1
fi
if [[ "$status" -eq 124 ]]; then
  echo "headless broken pack hung" >&2
  exit 1
fi
if ! grep -q "HEXCORE_CONTENT_INVALID\|hit_points must be between\|Failed to start" "$LOG"; then
  echo "broken pack did not report validation errors" >&2
  exit 1
fi
echo "LINT_SMOKE_OK"
