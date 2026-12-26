#!/usr/bin/env bash
set -euo pipefail

ROOT="${HEXCORE_ROOT:-$(cd "$(dirname "$0")/.." && pwd)}"
GAME_ROOT="${HEXCORE_GAME_ROOT:-}"
CAMPAIGN_ROOT="${HEXCORE_CAMPAIGN_ROOT:-}"
ASSET_ROOT="${HEXCORE_ASSET_ROOT:-$GAME_ROOT}"
GODOT_BIN="${GODOT_BIN:-godot}"
PLATFORM="${1:-linux}"
if [[ -z "$GAME_ROOT" ]]; then
  echo "set HEXCORE_GAME_ROOT to the consumer Godot project" >&2
  exit 2
fi

fail_if_export_log_bad() {
  local log="$1"
  if grep -E -q "SCRIPT ERROR|Parse Error|Parse error|GDExtension.*(not found|failed|error)|Cannot load GDExtension|Error loading GDExtension|Failed to load GDExtension|dynamic library not found" "$log"; then
    echo "export log contains script, parse, or GDExtension errors:" >&2
    grep -E "SCRIPT ERROR|Parse Error|Parse error|GDExtension|dynamic library not found" "$log" >&2 || true
    exit 1
  fi
}

import_project() {
  local log="$1"
  "$GODOT_BIN" --headless --path "$GAME_ROOT" --import >"$log" 2>&1 || true
  fail_if_export_log_bad "$log"
}

copy_linux_lib() {
  local dest="$1"
  mkdir -p "$GAME_ROOT/bin" "$dest/bin"
  local built
  local out_dir="${HEXCORE_GDEXTENSION_OUTPUT_DIR:-$ROOT/gdextension/bin}"
  built="$(ls "$out_dir"/libhexcore.linux.template_release.x86_64.so 2>/dev/null || true)"
  if [[ -z "$built" ]]; then
    built="$(ls "$out_dir"/libhexcore.linux*.so 2>/dev/null | head -1 || true)"
  fi
  if [[ -z "$built" ]]; then
    echo "linux gdextension library missing" >&2
    exit 1
  fi
  cp -f "$built" "$GAME_ROOT/bin/libhexcore.linux.template_release.x86_64.so"
  cp -f "$built" "$GAME_ROOT/bin/libhexcore.linux.template_debug.x86_64.so"
  cp -f "$built" "$dest/bin/libhexcore.linux.template_release.x86_64.so"
  cp -f "$built" "$dest/libhexcore.linux.template_release.x86_64.so"
}

copy_windows_lib() {
  local dest="$1"
  mkdir -p "$GAME_ROOT/bin" "$dest/bin"
  local built
  local out_dir="${HEXCORE_GDEXTENSION_OUTPUT_DIR:-$ROOT/gdextension/bin}"
  built="$(ls "$out_dir"/libhexcore.windows.template_release*.dll 2>/dev/null | head -1 || true)"
  if [[ -z "$built" ]]; then
    built="$(find "${HEXCORE_WINDOWS_BUILD:-$ROOT/build-windows}" -name 'libhexcore.windows*.dll' | head -1 || true)"
  fi
  if [[ -z "$built" ]]; then
    echo "windows gdextension library missing" >&2
    exit 1
  fi
  cp -f "$built" "$GAME_ROOT/bin/libhexcore.windows.template_release.x86_64.dll"
  cp -f "$built" "$GAME_ROOT/bin/libhexcore.windows.template_debug.x86_64.dll"
  cp -f "$built" "$dest/bin/libhexcore.windows.template_release.x86_64.dll"
  cp -f "$built" "$dest/libhexcore.windows.template_release.x86_64.dll"
}

write_sidecar_gdextension() {
  local dest="$1"
  local platform="$2"
  if [[ "$platform" == "linux" ]]; then
    cat > "$dest/hexcore.gdextension" <<'EOF'
[configuration]
entry_symbol = "hexcore_library_init"
compatibility_minimum = "4.5"
reloadable = false

[libraries]
linux.release.x86_64 = "res://bin/libhexcore.linux.template_release.x86_64.so"
EOF
  else
    cat > "$dest/hexcore.gdextension" <<'EOF'
[configuration]
entry_symbol = "hexcore_library_init"
compatibility_minimum = "4.5"
reloadable = false

[libraries]
windows.release.x86_64 = "res://bin/libhexcore.windows.template_release.x86_64.dll"
EOF
  fi
}

if [[ "$PLATFORM" == "linux" ]]; then
  DEST="$ROOT/dist/linux"
  rm -rf "$DEST"
  mkdir -p "$DEST"
  copy_linux_lib "$DEST"
  IMPORT_LOG="$(mktemp)"
  EXPORT_LOG="$(mktemp)"
  import_project "$IMPORT_LOG"
  set +e
  "$GODOT_BIN" --headless --path "$GAME_ROOT" --export-release "Linux" "$DEST/Hexcore.x86_64" >"$EXPORT_LOG" 2>&1
  export_status=$?
  set -e
  cat "$EXPORT_LOG"
  if [[ "$export_status" -ne 0 ]]; then
    echo "linux export failed with status $export_status" >&2
    exit "$export_status"
  fi
  fail_if_export_log_bad "$EXPORT_LOG"
  python3 "$ROOT/tools/stage_runtime.py" --hexcore-root "$ROOT" --game-root "$GAME_ROOT" --campaign-root "$CAMPAIGN_ROOT" --asset-root "$ASSET_ROOT" --dest "$DEST" ${HEXCORE_EXTRAS_DIR:+--extras "$HEXCORE_EXTRAS_DIR"}
  write_sidecar_gdextension "$DEST" linux
  rm -f "$IMPORT_LOG" "$EXPORT_LOG"
  echo "LINUX_EXPORT_OK $DEST"
elif [[ "$PLATFORM" == "windows" ]]; then
  DEST="$ROOT/dist/windows"
  rm -rf "$DEST"
  mkdir -p "$DEST"
  copy_windows_lib "$DEST"
  IMPORT_LOG="$(mktemp)"
  EXPORT_LOG="$(mktemp)"
  import_project "$IMPORT_LOG"
  set +e
  "$GODOT_BIN" --headless --path "$GAME_ROOT" --export-release "Windows Desktop" "$DEST/Hexcore.exe" >"$EXPORT_LOG" 2>&1
  export_status=$?
  set -e
  cat "$EXPORT_LOG"
  if [[ "$export_status" -ne 0 ]]; then
    echo "windows export failed with status $export_status" >&2
    exit "$export_status"
  fi
  fail_if_export_log_bad "$EXPORT_LOG"
  python3 "$ROOT/tools/stage_runtime.py" --hexcore-root "$ROOT" --game-root "$GAME_ROOT" --campaign-root "$CAMPAIGN_ROOT" --asset-root "$ASSET_ROOT" --dest "$DEST" ${HEXCORE_EXTRAS_DIR:+--extras "$HEXCORE_EXTRAS_DIR"}
  write_sidecar_gdextension "$DEST" windows
  rm -f "$IMPORT_LOG" "$EXPORT_LOG"
  echo "WINDOWS_EXPORT_OK $DEST"
else
  echo "usage: tools/export_game.sh linux|windows" >&2
  exit 2
fi
