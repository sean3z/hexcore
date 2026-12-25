#!/usr/bin/env bash
# Cheap packaging layout check. Stages dummy extras and inspects zip lists.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

EXTRAS="$TMP/extras"
DEST="$TMP/dist"
mkdir -p "$EXTRAS/kaykit"

python3 - "$EXTRAS" <<'PY'
import sys
import zipfile
from pathlib import Path

extras = Path(sys.argv[1])
adventurers = extras / "kaykit" / "KayKit_Adventurers_2.0_EXTRA.zip"
dungeon = extras / "kaykit" / "KayKit_Dungeon_Pack_1.1_EXTRA.zip"

with zipfile.ZipFile(adventurers, "w") as archive:
    archive.writestr("Druid.glb", b"dummy-druid")
    archive.writestr("adventurer_texture.png", b"dummy-texture")

with zipfile.ZipFile(dungeon, "w") as archive:
    archive.writestr("dummy_prop.gltf", b'{"asset":{"version":"2.0"}}')
    archive.writestr("dungeon_texture.png", b"dummy-dungeon")
PY

# Isolate from any real extras folder or paid files on this machine.
unset HEXCORE_EXTRAS_DIR
unset HEXCORE_SIGNING_KEY
"$ROOT/tools/package_release.sh" --extras "$EXTRAS" --dest "$DEST" --dev

VERSION="$(tr -d '[:space:]' < "$ROOT/VERSION")"
PLAYER_LINUX="$DEST/hexcore-player-linux-x86_64-${VERSION}.zip"
PLAYER_WINDOWS="$DEST/hexcore-player-windows-x86_64-${VERSION}.zip"
SDK_ZIP="$DEST/hexcore-author-sdk-${VERSION}.zip"

fail() {
  echo "PACKAGE_LAYOUT_FAIL: $*" >&2
  exit 1
}

require_zip() {
  local zip_path="$1"
  [[ -f "$zip_path" ]] || fail "missing $zip_path"
}

list_zip() {
  unzip -Z1 "$1"
}

has_path() {
  local listing="$1"
  local needle="$2"
  grep -F -q "$needle" <<<"$listing"
}

require_zip "$PLAYER_LINUX"
require_zip "$PLAYER_WINDOWS"
require_zip "$SDK_ZIP"

LINUX_LIST="$(list_zip "$PLAYER_LINUX")"
WINDOWS_LIST="$(list_zip "$PLAYER_WINDOWS")"
SDK_LIST="$(list_zip "$SDK_ZIP")"

for listing_name in LINUX_LIST WINDOWS_LIST; do
  listing="${!listing_name}"
  has_path "$listing" "packs/srd51.hxpak" || fail "$listing_name is missing packs/srd51.hxpak"
  has_path "$listing" "packs/goblin_den.hxpak" || fail "$listing_name is missing packs/goblin_den.hxpak"
  has_path "$listing" "packs/briarwatch_manor.hxpak" || fail "$listing_name is missing packs/briarwatch_manor.hxpak"
  has_path "$listing" "packs/mothwick_vale.hxpak" || fail "$listing_name is missing packs/mothwick_vale.hxpak"
  if has_path "$listing" "campaigns/"; then
    fail "$listing_name still ships loose campaigns/"
  fi
  if has_path "$listing" "data/srd51/"; then
    fail "$listing_name still ships loose data/srd51 YAML"
  fi
  if has_path "$listing" "examples/goblin_den/"; then
    fail "$listing_name still ships loose examples YAML"
  fi
done

has_path "$SDK_LIST" "examples/goblin_den/pack.yaml" || fail "SDK zip is missing examples/goblin_den"
has_path "$SDK_LIST" "data/srd51" || fail "SDK zip is missing loose data/srd51"
has_path "$SDK_LIST" "linux/hexcore-pack" || fail "SDK zip is missing linux/hexcore-pack"
has_path "$SDK_LIST" "examples/mothwick_vale/pack.yaml" || fail "SDK zip is missing examples/mothwick_vale"

has_path "$LINUX_LIST" "assets/kaykit/extras" || fail "linux player zip is missing extras"
has_path "$WINDOWS_LIST" "assets/kaykit/extras" || fail "windows player zip is missing extras"
if has_path "$SDK_LIST" "kaykit/extras"; then
  fail "SDK zip contains paid extras path"
fi
if has_path "$SDK_LIST" "assets/kaykit/extras"; then
  fail "SDK zip contains assets/kaykit/extras"
fi

[[ -f "$DEST/linux/packs/goblin_den.hxpak" ]] || fail "linux stage is missing goblin_den pack"
[[ -f "$DEST/windows/packs/goblin_den.hxpak" ]] || fail "windows stage is missing goblin_den pack"
[[ -d "$DEST/linux/assets/kaykit/extras" ]] || fail "linux stage is missing extras"
[[ -d "$DEST/windows/assets/kaykit/extras" ]] || fail "windows stage is missing extras"
[[ -f "$DEST/sdk/examples/goblin_den/pack.yaml" ]] || fail "SDK stage is missing goblin_den"
[[ ! -e "$DEST/linux/data/srd51" ]] || fail "linux stage still has loose data/srd51"
[[ ! -e "$DEST/sdk/linux/assets/kaykit/extras" ]] || fail "SDK linux stage still has extras"
[[ ! -e "$DEST/sdk/windows/assets/kaykit/extras" ]] || fail "SDK windows stage still has extras"

echo "PACKAGE_LAYOUT_OK"
