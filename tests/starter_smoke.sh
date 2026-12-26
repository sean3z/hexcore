#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
STARTER="$ROOT/templates/starter"
export HEXCORE_ROOT="$ROOT"
export HEXCORE_GAME_ROOT="$STARTER"
export HEXCORE_SCHEMA_ROOT="$ROOT/schemas/v1"
export HEXCORE_DATA_ROOT="$ROOT/data"
export HEXCORE_ASSET_ROOT="$STARTER"
export HEXCORE_BUILD_DIR="${HEXCORE_BUILD_DIR:-$ROOT/build}"

mkdir -p "$STARTER/bin"
copied=0
for lib in "$ROOT/gdextension/bin"/libhexcore*; do
  [[ -e "$lib" ]] || continue
  cp -f "$lib" "$STARTER/bin/"
  copied=1
done
if [[ "$copied" -eq 0 ]]; then
  echo "starter smoke needs a built GDExtension library" >&2
  exit 1
fi

"$STARTER/tools/check.sh"
