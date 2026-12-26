#!/usr/bin/env bash
# Malicious pack map scenes must be rejected by the C++ validator.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BIN="${HEXCORE_PACK_BIN:-}"
if [[ -z "$BIN" ]]; then
  if [[ -x "$ROOT/build/hexcore-pack" ]]; then
    BIN="$ROOT/build/hexcore-pack"
  elif [[ -x "$ROOT/build-linux/hexcore-pack" ]]; then
    BIN="$ROOT/build-linux/hexcore-pack"
  else
    echo "MAP_SCENE_SECURITY_FAIL: hexcore-pack is missing" >&2
    exit 1
  fi
fi

TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

cat > "$TMP/ok.tscn" <<'EOF'
[gd_scene format=3]

[ext_resource type="PackedScene" path="res://assets/kaykit/dungeon/wall.gltf.glb" id="1"]

[node name="Root" type="Node3D"]
EOF

cat > "$TMP/script.tscn" <<'EOF'
[gd_scene format=3]

[ext_resource type="GDScript" path="res://assets/evil.gd" id="1"]

[node name="Root" type="Node3D"]
script = ExtResource("1")
EOF

printf 'RSRC\0\0\0\0binary' > "$TMP/binary.scn"

mkdir -p "$TMP/shipped/assets/kaykit/dungeon"
"$BIN" validate-scene "$TMP/ok.tscn" --pack "$TMP" --shipped "$TMP/shipped"
if "$BIN" validate-scene "$TMP/script.tscn" --pack "$TMP" --shipped "$TMP/shipped"; then
  echo "MAP_SCENE_SECURITY_FAIL: GDScript scene was accepted" >&2
  exit 1
fi
if "$BIN" validate-scene "$TMP/binary.scn" --pack "$TMP" --shipped "$TMP/shipped"; then
  echo "MAP_SCENE_SECURITY_FAIL: binary scene was accepted" >&2
  exit 1
fi

echo "MAP_SCENE_SECURITY_OK"
