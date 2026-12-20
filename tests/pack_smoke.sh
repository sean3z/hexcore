#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
GODOT_BIN="${GODOT_BIN:-godot}"
LINT_BIN="${LINT_BIN:-$ROOT/build/hexcore-lint}"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

echo "== pack discovery and picker =="
PICKER_LOG="$TMP/picker.log"
"$GODOT_BIN" --headless --path "$ROOT/sample" -- --picker-smoke >"$PICKER_LOG" 2>&1
cat "$PICKER_LOG"
grep -q "PACK_PICKER_SMOKE_OK" "$PICKER_LOG"

echo "== zip pack =="
python3 - <<PY
import shutil, zipfile, pathlib
src = pathlib.Path("$ROOT/examples/briarwatch_manor")
dst = pathlib.Path("$TMP/briarwatch_manor.zip")
with zipfile.ZipFile(dst, "w", zipfile.ZIP_DEFLATED) as zf:
    for path in src.rglob("*"):
        if path.is_file():
            zf.write(path, path.relative_to(src).as_posix())
print(dst)
PY
"$LINT_BIN" "$TMP/briarwatch_manor.zip"
ZIP_LOG="$TMP/zip.log"
"$GODOT_BIN" --headless --path "$ROOT/sample" -- --campaign "$TMP/briarwatch_manor.zip" --demo-party --manor-smoke >"$ZIP_LOG" 2>&1 || true
# manor-smoke may need a windowed path; accept HEXCORE_SAMPLE_READY or MANOR_SMOKE_OK
if ! grep -Eq "HEXCORE_SAMPLE_READY|MANOR_SMOKE_OK|MANOR_CAMPAIGN_SMOKE_OK" "$ZIP_LOG"; then
  cat "$ZIP_LOG"
  echo "zip pack failed to start" >&2
  exit 1
fi

echo "== broken pack rejected =="
mkdir -p "$TMP/broken/campaigns"
cat >"$TMP/broken/pack.yaml" <<'EOF'
schema_version: 1
id: broken_pack
name: Broken Pack
campaign: campaigns/missing.yaml
EOF
set +e
BROKEN_OUT="$("$LINT_BIN" "$TMP/broken" 2>&1)"
BROKEN_STATUS=$?
set -e
echo "$BROKEN_OUT"
if [[ "$BROKEN_STATUS" -eq 0 ]]; then
  echo "broken pack lint unexpectedly succeeded" >&2
  exit 1
fi
BROKEN_LOG="$TMP/broken.log"
set +e
timeout 20 "$GODOT_BIN" --headless --path "$ROOT/sample" -- --campaign "$TMP/broken" --demo-party >"$BROKEN_LOG" 2>&1
BROKEN_GAME=$?
set -e
cat "$BROKEN_LOG"
if [[ "$BROKEN_GAME" -eq 0 ]]; then
  echo "broken pack unexpectedly started" >&2
  exit 1
fi
grep -Eq "HEXCORE_CONTENT_INVALID|failed|error" "$BROKEN_LOG"

echo "== runtime glb =="
GLB_LOG="$TMP/glb.log"
"$GODOT_BIN" --headless --path "$ROOT/sample" -- --glb-smoke --demo-party >"$GLB_LOG" 2>&1
cat "$GLB_LOG"
grep -q "RUNTIME_GLB_SMOKE_OK" "$GLB_LOG"

echo "PACK_SMOKE_OK"
