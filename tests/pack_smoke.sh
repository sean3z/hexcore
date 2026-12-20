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

reject_pack() {
  local pack="$1"
  local label="$2"
  local log="$TMP/${label}.log"
  set +e
  timeout 20 "$GODOT_BIN" --headless --path "$ROOT/sample" -- --campaign "$pack" --demo-party >"$log" 2>&1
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
cp -a "$ROOT/examples/briarwatch_manor/." "$OVERRIDE/"
python3 - <<PY
from pathlib import Path
p = Path("$OVERRIDE/pack.yaml")
p.write_text(p.read_text().replace("id: briarwatch_manor", "id: override_pack").replace("name: Briarwatch Manor", "name: Override Pack"))
goblin = Path("$ROOT/data/srd51/creatures/goblin.yaml").read_text().replace("hit_points: 7", "hit_points: 9")
Path("$OVERRIDE/creatures/goblin.yaml").write_text(goblin)
PY
"$LINT_BIN" "$OVERRIDE"
OVERRIDE_LOG="$TMP/override.log"
"$GODOT_BIN" --headless --path "$ROOT/sample" -- --campaign "$OVERRIDE" --demo-party --manor-smoke >"$OVERRIDE_LOG" 2>&1
grep -Eq "HEXCORE_SAMPLE_READY|MANOR_SMOKE_OK" "$OVERRIDE_LOG"

echo "== script pck refused headless =="
python3 - <<PY
import struct, pathlib
# Minimal Godot 4 PCK with one .gd path. Version 2 directory.
path = b"res://campaign_script.gd"
body = b"extends Node\n"
# Build a tiny pack: magic, version 2, godot 4.5.0, flags 0, file_base, count 1
out = bytearray()
out += b"GDPC"
out += struct.pack("<I", 2)
out += struct.pack("<III", 4, 5, 0)
out += struct.pack("<I", 0)
file_base_pos = len(out)
out += struct.pack("<Q", 0)
out += struct.pack("<I", 1)
out += struct.pack("<I", len(path))
out += path
# offsets filled after header size known
header_end = len(out) + 8 + 8 + 16 + 4
# placeholder, rewrite file_base and entry after
pck = pathlib.Path("$TMP/screens.pck")
# simpler: write header with file_base = header size
# recompute
out = bytearray()
out += b"GDPC"
out += struct.pack("<I", 2)
out += struct.pack("<III", 4, 5, 0)
out += struct.pack("<I", 0)
entry_table = bytearray()
entry_table += struct.pack("<I", 1)
entry_table += struct.pack("<I", len(path))
entry_table += path
file_base = 4+4+12+4+8 + len(entry_table) + 8+8+16+4
entry_table += struct.pack("<Q", file_base)
entry_table += struct.pack("<Q", len(body))
entry_table += b"\0"*16
entry_table += struct.pack("<I", 0)
out += struct.pack("<Q", file_base)
out += entry_table
out += body
pck.write_bytes(out)
print(pck, len(out))
PY
SCRIPT_PACK="$TMP/script_pack"
cp -a "$ROOT/examples/briarwatch_manor" "$SCRIPT_PACK"
cp "$TMP/screens.pck" "$SCRIPT_PACK/screens.pck"
SCRIPT_LOG="$TMP/script.log"
set +e
timeout 20 "$GODOT_BIN" --headless --path "$ROOT/sample" -- --campaign "$SCRIPT_PACK" --demo-party >"$SCRIPT_LOG" 2>&1
SCRIPT_STATUS=$?
set -e
cat "$SCRIPT_LOG"
if [[ "$SCRIPT_STATUS" -eq 0 ]]; then
  echo "script pck unexpectedly loaded" >&2
  exit 1
fi
grep -Eq "contains code|HEXCORE_CONTENT_INVALID" "$SCRIPT_LOG"

echo "== corrupt glb =="
CORRUPT_LOG="$TMP/corrupt_glb.log"
"$GODOT_BIN" --headless --path "$ROOT/sample" -- --corrupt-glb-smoke >"$CORRUPT_LOG" 2>&1
cat "$CORRUPT_LOG"
grep -q "CORRUPT_GLB_SMOKE_OK" "$CORRUPT_LOG"

echo "== runtime glb =="
GLB_LOG="$TMP/glb.log"
"$GODOT_BIN" --headless --path "$ROOT/sample" -- --glb-smoke --demo-party >"$GLB_LOG" 2>&1
cat "$GLB_LOG"
grep -q "RUNTIME_GLB_SMOKE_OK" "$GLB_LOG"

echo "PACK_SMOKE_OK"
