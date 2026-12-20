#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
DIST="$ROOT/dist"
VERSION="0.1.0"

python3 "$ROOT/tools/stage_runtime.py" --repo "$ROOT" --dest "$DIST/linux"
python3 "$ROOT/tools/stage_runtime.py" --repo "$ROOT" --dest "$DIST/windows"

# Player zips
rm -f "$DIST/hexcore-player-linux-x86_64-${VERSION}.zip" "$DIST/hexcore-player-windows-x86_64-${VERSION}.zip"
( cd "$DIST/linux" && zip -qr "../hexcore-player-linux-x86_64-${VERSION}.zip" . )
( cd "$DIST/windows" && zip -qr "../hexcore-player-windows-x86_64-${VERSION}.zip" . )

# Author SDK: both games, both linters, example pack, docs, licenses
SDK="$DIST/sdk"
rm -rf "$SDK"
mkdir -p "$SDK/linux" "$SDK/windows" "$SDK/examples" "$SDK/docs"
cp -a "$DIST/linux/." "$SDK/linux/"
cp -a "$DIST/windows/." "$SDK/windows/"
cp -a "$ROOT/examples/briarwatch_manor" "$SDK/examples/briarwatch_manor"
cp -a "$ROOT/docs/." "$SDK/docs/"
cp -f "$ROOT/LICENSE" "$ROOT/NOTICE" "$ROOT/CHANGELOG.md" "$SDK/"
cp -f "$ROOT/assets/CREDITS.md" "$ROOT/assets/LICENSES.md" "$SDK/"
if [[ -x "$ROOT/build-linux/hexcore-lint" ]]; then
  cp -f "$ROOT/build-linux/hexcore-lint" "$SDK/linux/hexcore-lint"
  cp -f "$ROOT/build-linux/hexcore-lint" "$SDK/hexcore-lint"
fi
if [[ -f "$ROOT/build-windows/hexcore-lint.exe" ]]; then
  cp -f "$ROOT/build-windows/hexcore-lint.exe" "$SDK/windows/hexcore-lint.exe"
  cp -f "$ROOT/build-windows/hexcore-lint.exe" "$SDK/hexcore-lint.exe"
elif [[ -f "$ROOT/build-windows/hexcore-lint" ]]; then
  cp -f "$ROOT/build-windows/hexcore-lint" "$SDK/windows/hexcore-lint.exe"
fi
( cd "$SDK" && zip -qr "../hexcore-author-sdk-${VERSION}.zip" . )

ls -l "$DIST"/hexcore-*.zip
echo "PACKAGE_OK"
