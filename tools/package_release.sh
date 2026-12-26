#!/usr/bin/env bash
# Build a Hexcore SDK zip for one platform. Player game exports belong to the
# consumer repository.
set -euo pipefail

ROOT="${HEXCORE_ROOT:-$(cd "$(dirname "$0")/.." && pwd)}"
DIST="${HEXCORE_DIST:-$ROOT/dist}"
VERSION="$(tr -d '[:space:]' < "$ROOT/VERSION")"
PLATFORM=""

usage() {
  echo "usage: tools/package_release.sh --platform linux|windows [--dest <dir>]"
  echo "HEXCORE_DIST or --dest selects the output directory (default: dist/)."
  echo "HEXCORE_BUILD_DIR, HEXCORE_LINUX_BUILD, and HEXCORE_WINDOWS_BUILD locate built tools."
  echo "HEXCORE_GDEXTENSION_OUTPUT_DIR locates GDExtension libraries."
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --platform)
      if [[ $# -lt 2 ]]; then
        usage >&2
        exit 2
      fi
      PLATFORM="$2"
      shift 2
      ;;
    --platform=*)
      PLATFORM="${1#--platform=}"
      shift
      ;;
    --dest)
      if [[ $# -lt 2 ]]; then
        usage >&2
        exit 2
      fi
      DIST="$2"
      shift 2
      ;;
    --dest=*)
      DIST="${1#--dest=}"
      shift
      ;;
    -h|--help)
      usage
      exit 0
      ;;
    *)
      echo "unknown argument: $1" >&2
      usage >&2
      exit 2
      ;;
  esac
done

if [[ "$PLATFORM" != "linux" && "$PLATFORM" != "windows" ]]; then
  echo "pass --platform linux or --platform windows" >&2
  usage >&2
  exit 2
fi

first_existing() {
  local candidate
  for candidate in "$@"; do
    if [[ -n "$candidate" && -e "$candidate" ]]; then
      printf '%s\n' "$candidate"
      return 0
    fi
  done
  return 1
}

copy_tree() {
  local src="$1"
  local dest="$2"
  python3 - "$src" "$dest" <<'PY'
import shutil
import sys
from pathlib import Path

src = Path(sys.argv[1])
dest = Path(sys.argv[2])
if dest.exists():
    shutil.rmtree(dest)
shutil.copytree(
    src,
    dest,
    symlinks=False,
    ignore=shutil.ignore_patterns(".godot", "*.import", "__pycache__", "*.so", "*.dll", "*.dylib"),
)
PY
}

zip_dir() {
  local source="$1"
  local dest="$2"
  python3 - "$source" "$dest" <<'PY'
import sys
import zipfile
from pathlib import Path

source = Path(sys.argv[1])
dest = Path(sys.argv[2])
if dest.exists():
    dest.unlink()
with zipfile.ZipFile(dest, "w", compression=zipfile.ZIP_DEFLATED) as archive:
    for path in sorted(source.rglob("*")):
        if path.is_file():
            archive.write(path, path.relative_to(source).as_posix())
PY
}

find_gdextension_lib() {
  local name="$1"
  local dir
  for dir in \
    "${HEXCORE_GDEXTENSION_OUTPUT_DIR:-}" \
    "$ROOT/gdextension/bin" \
    "${HEXCORE_BUILD_DIR:-}" \
    "${HEXCORE_LINUX_BUILD:-}" \
    "${HEXCORE_WINDOWS_BUILD:-}" \
    "$ROOT/build-linux" \
    "$ROOT/build-windows" \
    "$ROOT/build"
  do
    if [[ -n "$dir" && -f "$dir/$name" ]]; then
      printf '%s\n' "$dir/$name"
      return 0
    fi
    if [[ -n "$dir" && -f "$dir/bin/$name" ]]; then
      printf '%s\n' "$dir/bin/$name"
      return 0
    fi
  done
  return 1
}

STAGE="$DIST/sdk-${PLATFORM}-x86_64"
ZIP_PATH="$DIST/hexcore-sdk-${PLATFORM}-x86_64-${VERSION}.zip"
rm -rf "$STAGE"
mkdir -p "$STAGE/bin" "$DIST"

copied_lib=0
if [[ "$PLATFORM" == "linux" ]]; then
  for lib_name in \
    libhexcore.linux.template_release.x86_64.so \
    libhexcore.linux.template_debug.x86_64.so
  do
    if lib_path="$(find_gdextension_lib "$lib_name")"; then
      cp -f "$lib_path" "$STAGE/bin/$lib_name"
      copied_lib=1
    fi
  done
  LINT_SRC="$(first_existing \
    "${HEXCORE_BUILD_DIR:+$HEXCORE_BUILD_DIR/hexcore-lint}" \
    "${HEXCORE_LINUX_BUILD:+$HEXCORE_LINUX_BUILD/hexcore-lint}" \
    "$ROOT/build-linux/hexcore-lint" \
    "$ROOT/build/hexcore-lint" || true)"
  PACK_SRC="$(first_existing \
    "${HEXCORE_BUILD_DIR:+$HEXCORE_BUILD_DIR/hexcore-pack}" \
    "${HEXCORE_LINUX_BUILD:+$HEXCORE_LINUX_BUILD/hexcore-pack}" \
    "$ROOT/build-linux/hexcore-pack" \
    "$ROOT/build/hexcore-pack" || true)"
  LINT_DEST="$STAGE/hexcore-lint"
  PACK_DEST="$STAGE/hexcore-pack"
else
  for lib_name in \
    libhexcore.windows.template_release.x86_64.dll \
    libhexcore.windows.template_debug.x86_64.dll
  do
    if lib_path="$(find_gdextension_lib "$lib_name")"; then
      cp -f "$lib_path" "$STAGE/bin/$lib_name"
      copied_lib=1
    fi
  done
  LINT_SRC="$(first_existing \
    "${HEXCORE_WINDOWS_BUILD:+$HEXCORE_WINDOWS_BUILD/hexcore-lint.exe}" \
    "${HEXCORE_WINDOWS_BUILD:+$HEXCORE_WINDOWS_BUILD/hexcore-lint}" \
    "$ROOT/build-windows/hexcore-lint.exe" \
    "$ROOT/build-windows/hexcore-lint" || true)"
  PACK_SRC="$(first_existing \
    "${HEXCORE_WINDOWS_BUILD:+$HEXCORE_WINDOWS_BUILD/hexcore-pack.exe}" \
    "${HEXCORE_WINDOWS_BUILD:+$HEXCORE_WINDOWS_BUILD/hexcore-pack}" \
    "$ROOT/build-windows/hexcore-pack.exe" \
    "$ROOT/build-windows/hexcore-pack" || true)"
  LINT_DEST="$STAGE/hexcore-lint.exe"
  PACK_DEST="$STAGE/hexcore-pack.exe"
fi

if [[ "$copied_lib" -eq 0 ]]; then
  echo "no $PLATFORM GDExtension library found" >&2
  exit 1
fi
if [[ -z "${LINT_SRC}" || ! -f "$LINT_SRC" ]]; then
  echo "$PLATFORM hexcore-lint binary missing" >&2
  exit 1
fi
if [[ -z "${PACK_SRC}" || ! -f "$PACK_SRC" ]]; then
  echo "$PLATFORM hexcore-pack binary missing" >&2
  exit 1
fi

cp -f "$ROOT/gdextension/hexcore.gdextension" "$STAGE/hexcore.gdextension"
cp -f "$LINT_SRC" "$LINT_DEST"
cp -f "$PACK_SRC" "$PACK_DEST"
chmod +x "$LINT_DEST" "$PACK_DEST" || true
copy_tree "$ROOT/schemas" "$STAGE/schemas"
mkdir -p "$STAGE/data"
copy_tree "$ROOT/data/srd51" "$STAGE/data/srd51"
copy_tree "$ROOT/templates/starter" "$STAGE/templates/starter"
copy_tree "$ROOT/docs" "$STAGE/docs"
cp -f "$ROOT/LICENSE" "$ROOT/NOTICE" "$ROOT/LICENSES.md" "$STAGE/"

rm -f "$ZIP_PATH"
zip_dir "$STAGE" "$ZIP_PATH"
ls -l "$ZIP_PATH"
echo "PACKAGE_OK $ZIP_PATH"
