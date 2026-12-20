#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
GODOT_BIN="${GODOT_BIN:-godot}"
PLATFORM="${1:-linux}"

copy_linux_lib() {
  local dest="$1"
  mkdir -p "$ROOT/sample/bin"
  local built
  built="$(ls "$ROOT/gdextension/bin"/libhexcore.linux.template_release.x86_64.so 2>/dev/null || true)"
  if [[ -z "$built" ]]; then
    built="$(ls "$ROOT/build-linux/gdextension/bin"/libhexcore.linux*.so 2>/dev/null | head -1 || true)"
  fi
  if [[ -z "$built" ]]; then
    echo "linux gdextension library missing" >&2
    exit 1
  fi
  cp -f "$built" "$ROOT/sample/bin/libhexcore.linux.template_release.x86_64.so"
  cp -f "$built" "$ROOT/sample/bin/libhexcore.linux.template_debug.x86_64.so"
  cp -f "$built" "$dest/libhexcore.linux.template_release.x86_64.so"
}

copy_windows_lib() {
  local dest="$1"
  mkdir -p "$ROOT/sample/bin"
  local built
  built="$(ls "$ROOT/gdextension/bin"/libhexcore.windows.template_release*.dll 2>/dev/null | head -1 || true)"
  if [[ -z "$built" ]]; then
    built="$(find "$ROOT/build-windows" -name 'libhexcore.windows*.dll' | head -1 || true)"
  fi
  if [[ -z "$built" ]]; then
    echo "windows gdextension library missing" >&2
    exit 1
  fi
  cp -f "$built" "$ROOT/sample/bin/libhexcore.windows.template_release.x86_64.dll"
  cp -f "$built" "$ROOT/sample/bin/libhexcore.windows.template_debug.x86_64.dll"
  cp -f "$built" "$dest/libhexcore.windows.template_release.x86_64.dll"
}

if [[ "$PLATFORM" == "linux" ]]; then
  DEST="$ROOT/dist/linux"
  rm -rf "$DEST"
  mkdir -p "$DEST"
  copy_linux_lib "$DEST"
  "$GODOT_BIN" --headless --path "$ROOT/sample" --export-release "Linux" "$DEST/Hexcore.x86_64"
  python3 "$ROOT/tools/stage_runtime.py" --repo "$ROOT" --dest "$DEST" ${HEXCORE_EXTRAS_DIR:+--extras "$HEXCORE_EXTRAS_DIR"}
  cat > "$DEST/hexcore.gdextension" <<'EOF'
[configuration]
entry_symbol = "hexcore_library_init"
compatibility_minimum = "4.5"
reloadable = false

[libraries]
linux.release.x86_64 = "res://libhexcore.linux.template_release.x86_64.so"
EOF
  rmdir "$DEST/bin" 2>/dev/null || true
  echo "LINUX_EXPORT_OK $DEST"
elif [[ "$PLATFORM" == "windows" ]]; then
  DEST="$ROOT/dist/windows"
  rm -rf "$DEST"
  mkdir -p "$DEST"
  copy_windows_lib "$DEST"
  "$GODOT_BIN" --headless --path "$ROOT/sample" --export-release "Windows Desktop" "$DEST/Hexcore.exe"
  python3 "$ROOT/tools/stage_runtime.py" --repo "$ROOT" --dest "$DEST" ${HEXCORE_EXTRAS_DIR:+--extras "$HEXCORE_EXTRAS_DIR"}
  cat > "$DEST/hexcore.gdextension" <<'EOF'
[configuration]
entry_symbol = "hexcore_library_init"
compatibility_minimum = "4.5"
reloadable = false

[libraries]
windows.release.x86_64 = "res://libhexcore.windows.template_release.x86_64.dll"
EOF
  rmdir "$DEST/bin" 2>/dev/null || true
  echo "WINDOWS_EXPORT_OK $DEST"
else
  echo "usage: tools/export_game.sh linux|windows" >&2
  exit 2
fi
