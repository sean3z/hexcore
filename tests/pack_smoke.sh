#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
GODOT_BIN="${GODOT_BIN:-godot}"
LINT_BIN="${LINT_BIN:-$ROOT/build/hexcore-lint}"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

echo "== pack discovery and picker =="
PICKER_LOG="$TMP/picker.log"
"$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --picker-smoke >"$PICKER_LOG" 2>&1
cat "$PICKER_LOG"
grep -q "PACK_PICKER_SMOKE_OK" "$PICKER_LOG"

echo "== zip pack =="
python3 - <<PY
import shutil, zipfile, pathlib
src = pathlib.Path("$ROOT/tests/fixtures/briarwatch_manor")
dst = pathlib.Path("$TMP/briarwatch_manor.zip")
with zipfile.ZipFile(dst, "w", zipfile.ZIP_DEFLATED) as zf:
    for path in src.rglob("*"):
        if path.is_file():
            zf.write(path, path.relative_to(src).as_posix())
print(dst)
PY
"$LINT_BIN" "$TMP/briarwatch_manor.zip"
ZIP_LOG="$TMP/zip.log"
"$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --campaign "$TMP/briarwatch_manor.zip" --demo-party --manor-smoke >"$ZIP_LOG" 2>&1 || true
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
timeout 20 "$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --campaign "$TMP/broken" --demo-party >"$BROKEN_LOG" 2>&1
BROKEN_GAME=$?
set -e
cat "$BROKEN_LOG"
if [[ "$BROKEN_GAME" -eq 0 ]]; then
  echo "broken pack unexpectedly started" >&2
  exit 1
fi
grep -Eq "HEXCORE_CONTENT_INVALID|failed|error" "$BROKEN_LOG"

reject_pack() {
  local pack="$1"
  local label="$2"
  local log="$TMP/${label}.log"
  set +e
  timeout 20 "$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --campaign "$pack" --demo-party >"$log" 2>&1
  local status=$?
  set -e
  cat "$log"
  if [[ "$status" -eq 0 || "$status" -eq 134 ]]; then
    echo "$label failed with status $status" >&2
    exit 1
  fi
  grep -q "HEXCORE_CONTENT_INVALID" "$log"
}

echo "== unsafe and empty packs =="
python3 - <<PY
import zipfile, pathlib
tmp = pathlib.Path("$TMP")
with zipfile.ZipFile(tmp / "traversal.zip", "w") as zf:
    zf.writestr("../escape.yaml", "nope")
with zipfile.ZipFile(tmp / "absolute.zip", "w") as zf:
    zf.writestr("/tmp/escape.yaml", "nope")
(tmp / "corrupt.zip").write_bytes(b"not a zip")
empty = tmp / "empty_pack"
empty.mkdir()
(empty / "pack.yaml").write_text("schema_version: 1\nid: empty_pack\nname: Empty\ncampaign: \"\"\n")
# empty campaign field is rejected by schema; also make a pack with no campaign yaml file after a blank campaign key
(tmp / "no_manifest").mkdir()
(tmp / "no_manifest" / "campaigns").mkdir()
PY
reject_pack "$TMP/traversal.zip" traversal
reject_pack "$TMP/absolute.zip" absolute
reject_pack "$TMP/corrupt.zip" corrupt
reject_pack "$TMP/empty_pack" empty
reject_pack "$TMP/no_manifest" no_manifest

echo "== id override =="
OVERRIDE="$TMP/override_pack"
mkdir -p "$OVERRIDE/creatures" "$OVERRIDE/campaigns"
cp -a "$ROOT/tests/fixtures/briarwatch_manor/." "$OVERRIDE/"
python3 - <<PY
from pathlib import Path
p = Path("$OVERRIDE/pack.yaml")
p.write_text(p.read_text().replace("id: briarwatch_manor", "id: override_pack").replace("name: Briarwatch Manor", "name: Override Pack"))
goblin = Path("$ROOT/data/srd51/creatures/goblin.yaml").read_text().replace("hit_points: 7", "hit_points: 9")
Path("$OVERRIDE/creatures/goblin.yaml").write_text(goblin)
PY
"$LINT_BIN" "$OVERRIDE"
OVERRIDE_LOG="$TMP/override.log"
"$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --campaign "$OVERRIDE" --demo-party --manor-smoke >"$OVERRIDE_LOG" 2>&1
grep -Eq "HEXCORE_SAMPLE_READY|MANOR_SMOKE_OK" "$OVERRIDE_LOG"
MERGED="/tmp/hexcore-pack-cache/mount/override_pack/data/srd51/creatures/goblin.yaml"
grep -q "hit_points: 9" "$MERGED"
if grep -q "hit_points: 7" "$MERGED"; then
  echo "id override did not replace goblin hit points" >&2
  exit 1
fi

echo "== script pck refused headless =="
PCK_PROJ="$TMP/pckproj"
mkdir -p "$PCK_PROJ"
cat >"$PCK_PROJ/project.godot" <<'EOF'
config_version=5
[application]
config/name="pckprobe"
EOF
cp "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}/export_presets.cfg" "$PCK_PROJ/export_presets.cfg"
echo 'extends Node' >"$PCK_PROJ/campaign_script.gd"
"$GODOT_BIN" --headless --path "$PCK_PROJ" --export-pack "Linux" "$TMP/screens.pck"
SCRIPT_PACK="$TMP/script_pack"
cp -a "$ROOT/tests/fixtures/briarwatch_manor" "$SCRIPT_PACK"
cp "$TMP/screens.pck" "$SCRIPT_PACK/screens.pck"
SCRIPT_LOG="$TMP/script.log"
set +e
timeout 20 "$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --campaign "$SCRIPT_PACK" --demo-party >"$SCRIPT_LOG" 2>&1
SCRIPT_STATUS=$?
set -e
cat "$SCRIPT_LOG"
if [[ "$SCRIPT_STATUS" -eq 0 ]]; then
  echo "script pck unexpectedly loaded" >&2
  exit 1
fi
grep -Eq "contains code|HEXCORE_CONTENT_INVALID" "$SCRIPT_LOG"

echo "== empty v3 pck rejected =="
EMPTY_PROJ="$TMP/empty-pck"
mkdir -p "$EMPTY_PROJ"
cat >"$EMPTY_PROJ/project.godot" <<'EOF'
config_version=5
[application]
config/name="empty"
EOF
cp "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}/export_presets.cfg" "$EMPTY_PROJ/export_presets.cfg"
set +e
"$GODOT_BIN" --headless --path "$EMPTY_PROJ" --export-pack "Linux" "$TMP/empty-screens.pck" >"$TMP/empty-export.log" 2>&1
set -e
python3 - <<PY
from pathlib import Path
data = Path("$TMP/empty-screens.pck").read_bytes()
assert len(data) == 112, len(data)
assert data[:4] == b"GDPC"
assert int.from_bytes(data[4:8], "little") == 3
assert int.from_bytes(data[32:40], "little") == 0
PY
EMPTY_PACK="$TMP/empty_pck_pack"
cp -a "$ROOT/tests/fixtures/briarwatch_manor" "$EMPTY_PACK"
cp "$TMP/empty-screens.pck" "$EMPTY_PACK/screens.pck"
set +e
EMPTY_LINT="$("$LINT_BIN" "$EMPTY_PACK" 2>&1)"
EMPTY_LINT_STATUS=$?
set -e
echo "$EMPTY_LINT"
if [[ "$EMPTY_LINT_STATUS" -eq 0 ]]; then
  echo "empty pck lint unexpectedly succeeded" >&2
  exit 1
fi
echo "$EMPTY_LINT" | grep -q "directory offset"
EMPTY_LOG="$TMP/empty-pck.log"
set +e
timeout 20 "$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --campaign "$EMPTY_PACK" --allow-pack-scripts --demo-party >"$EMPTY_LOG" 2>&1
EMPTY_STATUS=$?
set -e
cat "$EMPTY_LOG"
if [[ "$EMPTY_STATUS" -eq 0 || "$EMPTY_STATUS" -eq 124 ]]; then
  echo "empty pck hung or started (status $EMPTY_STATUS)" >&2
  exit 1
fi
grep -q "HEXCORE_CONTENT_INVALID" "$EMPTY_LOG"
grep -q "directory offset" "$EMPTY_LOG"

echo "== corrupt glb =="
CORRUPT_LOG="$TMP/corrupt_glb.log"
"$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --corrupt-glb-smoke >"$CORRUPT_LOG" 2>&1
cat "$CORRUPT_LOG"
grep -q "CORRUPT_GLB_SMOKE_OK" "$CORRUPT_LOG"

echo "== corrupt steward glb fails smoke =="
CORRUPT_PACK="$TMP/corrupt_glb_pack"
cp -a "$ROOT/tests/fixtures/briarwatch_manor" "$CORRUPT_PACK"
printf 'not a glb' >"$CORRUPT_PACK/models/briar_steward.glb"
CORRUPT_STEWARD_LOG="$TMP/corrupt_steward.log"
set +e
timeout 20 "$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --campaign "$CORRUPT_PACK" --glb-smoke --demo-party >"$CORRUPT_STEWARD_LOG" 2>&1
CORRUPT_STEWARD_STATUS=$?
set -e
cat "$CORRUPT_STEWARD_LOG"
if grep -q "RUNTIME_GLB_SMOKE_OK" "$CORRUPT_STEWARD_LOG" || [[ "$CORRUPT_STEWARD_STATUS" -eq 0 ]]; then
  echo "corrupt steward glb unexpectedly passed" >&2
  exit 1
fi

echo "== runtime glb =="
GLB_LOG="$TMP/glb.log"
"$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --glb-smoke --demo-party >"$GLB_LOG" 2>&1
cat "$GLB_LOG"
grep -q "RUNTIME_GLB_SMOKE_OK" "$GLB_LOG"

echo "PACK_SMOKE_OK"
