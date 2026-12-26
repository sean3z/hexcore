#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
fail=0

while IFS= read -r file; do
  if grep -n "add_theme_" "$file"; then
    echo "HUD script still calls add_theme_*: $file" >&2
    fail=1
  fi
  if grep -n "Color(str" "$file"; then
    echo "HUD script still uses Color(str(...)): $file" >&2
    fail=1
  fi
done < <(find "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -type f \( -name 'main.gd' -o -name 'unit_figure.gd' -o -path '*/ui/hud/*.gd' -o -name 'yaml_config.gd' \) | sort)

if [[ "$fail" -ne 0 ]]; then
  echo "hud style check failed" >&2
  exit 1
fi
echo "HUD_STYLE_OK"
