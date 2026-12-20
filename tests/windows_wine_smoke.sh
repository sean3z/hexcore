#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
EXE="$ROOT/dist/windows/Hexcore.exe"
if [[ ! -f "$EXE" ]]; then
  bash "$ROOT/tools/build_windows.sh"
  bash "$ROOT/tools/export_game.sh" windows
fi
if [[ ! -f "$EXE" ]]; then
  echo "windows export missing: $EXE" >&2
  exit 1
fi
if ! command -v wine >/dev/null 2>&1 && ! command -v wine64 >/dev/null 2>&1; then
  echo "wine is required for the Windows export smoke" >&2
  exit 1
fi
WINE_BIN="$(command -v wine64 || command -v wine)"
LOG="$(mktemp)"
trap 'rm -f "$LOG"' EXIT
set +e
timeout 40 "$WINE_BIN" "$EXE" --headless -- --demo-party --manor-smoke >"$LOG" 2>&1
status=$?
set -e
cat "$LOG"
if grep -q "HEXCORE_CONTENT_INVALID" "$LOG"; then
  echo "windows export rejected campaign content" >&2
  exit 1
fi
if grep -Eq "HEXCORE_SAMPLE_READY|MANOR_SMOKE_OK" "$LOG"; then
  echo "WINDOWS_WINE_SMOKE_OK"
  exit 0
fi
echo "windows export did not start under Wine (status $status)" >&2
exit 1
