#!/usr/bin/env bash
set -euo pipefail

ROOT="${HEXCORE_ROOT:-$(cd "$(dirname "$0")/.." && pwd)}"
DIST="${HEXCORE_DIST:-$ROOT/dist}"
GAME_ROOT="${HEXCORE_GAME_ROOT:-}"
CAMPAIGN_ROOT="${HEXCORE_CAMPAIGN_ROOT:-}"
ASSET_ROOT="${HEXCORE_ASSET_ROOT:-}"
VERSION="$(tr -d '[:space:]' < "$ROOT/VERSION")"
EXTRAS="${HEXCORE_EXTRAS_DIR:-}"
DEV=0

while [[ $# -gt 0 ]]; do
  case "$1" in
    --extras)
      if [[ $# -lt 2 ]]; then
        echo "usage: tools/package_release.sh [--extras <dir>] [--dest <dir>] [--dev]" >&2
        exit 2
      fi
      EXTRAS="$2"
      shift 2
      ;;
    --extras=*)
      EXTRAS="${1#--extras=}"
      shift
      ;;
    --dest)
      if [[ $# -lt 2 ]]; then
        echo "usage: tools/package_release.sh [--extras <dir>] [--dest <dir>] [--dev]" >&2
        exit 2
      fi
      DIST="$2"
      shift 2
      ;;
    --dest=*)
      DIST="${1#--dest=}"
      shift
      ;;
    --dev)
      DEV=1
      shift
      ;;
    -h|--help)
      echo "usage: tools/package_release.sh [--extras <dir>] [--dest <dir>] [--dev]"
      echo "HEXCORE_EXTRAS_DIR is used when --extras is omitted."
      echo "HEXCORE_DIST or --dest selects the output directory (default: dist/)."
      echo "Release packaging requires HEXCORE_SIGNING_KEY unless --dev is passed."
      exit 0
      ;;
    *)
      echo "unknown argument: $1" >&2
      echo "usage: tools/package_release.sh [--extras <dir>] [--dest <dir>] [--dev]" >&2
      exit 2
      ;;
  esac
done

if [[ "$DEV" -eq 0 && -z "${HEXCORE_SIGNING_KEY:-}" ]]; then
  echo "HEXCORE_SIGNING_KEY is unset; pass --dev to package an unsigned development build." >&2
  exit 1
fi

mkdir -p "$DIST"

STAGE_ARGS=(--hexcore-root "$ROOT")
if [[ -n "$EXTRAS" ]]; then
  STAGE_ARGS+=(--extras "$EXTRAS")
fi
if [[ -n "$GAME_ROOT" ]]; then
  STAGE_ARGS+=(--game-root "$GAME_ROOT")
fi
if [[ -n "$CAMPAIGN_ROOT" ]]; then
  STAGE_ARGS+=(--campaign-root "$CAMPAIGN_ROOT")
fi
if [[ -n "$ASSET_ROOT" ]]; then
  STAGE_ARGS+=(--asset-root "$ASSET_ROOT")
fi

python3 "$ROOT/tools/stage_runtime.py" --dest "$DIST/linux" "${STAGE_ARGS[@]}"
python3 "$ROOT/tools/stage_runtime.py" --dest "$DIST/windows" "${STAGE_ARGS[@]}"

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

# Player zips
rm -f "$DIST/hexcore-player-linux-x86_64-${VERSION}.zip" "$DIST/hexcore-player-windows-x86_64-${VERSION}.zip"
zip_dir "$DIST/linux" "$DIST/hexcore-player-linux-x86_64-${VERSION}.zip"
zip_dir "$DIST/windows" "$DIST/hexcore-player-windows-x86_64-${VERSION}.zip"

# Author SDK: both games, both linters, example packs, docs, licenses.
# Paid extras stay in the player zips only.
SDK="$DIST/sdk"
rm -rf "$SDK"
mkdir -p "$SDK/linux" "$SDK/windows" "$SDK/examples" "$SDK/docs" "$SDK/tests/fixtures"
cp -a "$DIST/linux/." "$SDK/linux/"
cp -a "$DIST/windows/." "$SDK/windows/"
rm -rf "$SDK/linux/assets/kaykit/extras" "$SDK/windows/assets/kaykit/extras"
mkdir -p "$SDK/data"
cp -a "$ROOT/data/srd51" "$SDK/data/srd51"
cp -a "$ROOT/tests/fixtures/briarwatch_manor" "$SDK/tests/fixtures/briarwatch_manor"
cp -a "$ROOT/tests/fixtures/goblin_den" "$SDK/tests/fixtures/goblin_den"
if [[ -n "$CAMPAIGN_ROOT" && -d "$CAMPAIGN_ROOT" ]]; then
  mkdir -p "$SDK/campaign"
  cp -a "$CAMPAIGN_ROOT/." "$SDK/campaign/"
fi
cp -a "$ROOT/docs/." "$SDK/docs/"
cp -f "$ROOT/LICENSE" "$ROOT/NOTICE" "$ROOT/CHANGELOG.md" "$SDK/"
cp -f "$ROOT/assets/CREDITS.md" "$ROOT/assets/LICENSES.md" "$SDK/"
if [[ -x "$ROOT/build-linux/hexcore-lint" ]]; then
  cp -f "$ROOT/build-linux/hexcore-lint" "$SDK/linux/hexcore-lint"
elif [[ -x "$ROOT/build/hexcore-lint" ]]; then
  cp -f "$ROOT/build/hexcore-lint" "$SDK/linux/hexcore-lint"
fi
if [[ -x "$ROOT/build-linux/hexcore-pack" ]]; then
  cp -f "$ROOT/build-linux/hexcore-pack" "$SDK/linux/hexcore-pack"
elif [[ -x "$ROOT/build/hexcore-pack" ]]; then
  cp -f "$ROOT/build/hexcore-pack" "$SDK/linux/hexcore-pack"
fi
if [[ -f "$ROOT/build-windows/hexcore-lint.exe" ]]; then
  cp -f "$ROOT/build-windows/hexcore-lint.exe" "$SDK/windows/hexcore-lint.exe"
elif [[ -f "$ROOT/build-windows/hexcore-lint" ]]; then
  cp -f "$ROOT/build-windows/hexcore-lint" "$SDK/windows/hexcore-lint.exe"
fi
if [[ -f "$ROOT/build-windows/hexcore-pack.exe" ]]; then
  cp -f "$ROOT/build-windows/hexcore-pack.exe" "$SDK/windows/hexcore-pack.exe"
elif [[ -f "$ROOT/build-windows/hexcore-pack" ]]; then
  cp -f "$ROOT/build-windows/hexcore-pack" "$SDK/windows/hexcore-pack.exe"
fi
rm -f "$DIST/hexcore-author-sdk-${VERSION}.zip"
zip_dir "$SDK" "$DIST/hexcore-author-sdk-${VERSION}.zip"

ls -l "$DIST"/hexcore-*.zip
echo "PACKAGE_OK"
