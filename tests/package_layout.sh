#!/usr/bin/env bash
# Check that the SDK zip layout has the framework files and no game or art.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

DEST="$TMP/dist"
export HEXCORE_BUILD_DIR="${HEXCORE_BUILD_DIR:-$ROOT/build}"
export HEXCORE_GDEXTENSION_OUTPUT_DIR="${HEXCORE_GDEXTENSION_OUTPUT_DIR:-$ROOT/gdextension/bin}"
unset HEXCORE_EXTRAS_DIR
unset HEXCORE_SIGNING_KEY
unset HEXCORE_GAME_ROOT
unset HEXCORE_CAMPAIGN_ROOT
unset HEXCORE_ASSET_ROOT

"$ROOT/tools/package_release.sh" --platform linux --dest "$DEST"

VERSION="$(tr -d '[:space:]' < "$ROOT/VERSION")"
SDK_ZIP="$DEST/hexcore-sdk-linux-x86_64-${VERSION}.zip"

fail() {
  echo "PACKAGE_LAYOUT_FAIL: $*" >&2
  exit 1
}

[[ -f "$SDK_ZIP" ]] || fail "missing $SDK_ZIP"
if ls "$DEST"/hexcore-player-*.zip >/dev/null 2>&1; then
  fail "player zip was written"
fi
if ls "$DEST"/hexcore-author-sdk-*.zip >/dev/null 2>&1; then
  fail "combined author SDK zip was written"
fi

SDK_LIST="$(unzip -Z1 "$SDK_ZIP")"

has_path() {
  local needle="$1"
  grep -F -q "$needle" <<<"$SDK_LIST"
}

require_path() {
  has_path "$1" || fail "SDK zip is missing $1"
}

require_path "hexcore.gdextension"
require_path "hexcore-lint"
require_path "hexcore-pack"
require_path "schemas/"
require_path "data/srd51/"
require_path "templates/starter/project.godot"
require_path "templates/starter/data/rules.yaml"
require_path "docs/releasing.md"
require_path "LICENSE"
require_path "NOTICE"
require_path "LICENSES.md"

if ! grep -E -q '^bin/libhexcore\.linux\..+\.so$' <<<"$SDK_LIST"; then
  fail "SDK zip is missing a Linux GDExtension library"
fi

while IFS= read -r entry; do
  [[ -z "$entry" ]] && continue
  case "$entry" in
    Hexcore.x86_64|Hexcore.exe|Hexcore.pck|*.pck)
      fail "SDK zip contains game file $entry"
      ;;
    sample/*|game/*|campaigns/*|campaign/*|assets/kaykit/*|*/kaykit/*)
      fail "SDK zip contains game or art path $entry"
      ;;
    export_presets.cfg|*/export_presets.cfg)
      fail "SDK zip contains $entry"
      ;;
  esac
  case "$entry" in
    templates/starter/assets/placeholders/*)
      ;;
    *.glb|*.gltf|*.bin|*.png|*.jpg|*.jpeg|*.webp|*.ogg|*.wav|*.mp3|*.ttf|*.otf|*.tres|*.theme)
      fail "SDK zip contains art file $entry"
      ;;
  esac
  if [[ "$entry" == "project.godot" ]]; then
    fail "SDK zip contains a root game project"
  fi
done <<<"$SDK_LIST"

if has_path "assets/kaykit" || has_path "kaykit/extras"; then
  fail "SDK zip contains paid extras or KayKit art"
fi

echo "PACKAGE_LAYOUT_OK"
