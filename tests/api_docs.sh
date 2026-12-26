#!/usr/bin/env bash
# Compare registered Hexcore methods and signals with docs/api.md.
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
  echo "API_DOCS_FAIL: starter API check needs a built GDExtension library" >&2
  exit 1
fi

SCRIPT="$STARTER/api_docs.gd"
cp -f "$ROOT/tests/api_docs.gd" "$SCRIPT"

GODOT_BIN="${GODOT:-${GODOT_BIN:-godot}}"
DUMP_FILE="$(mktemp)"
trap 'rm -f "$SCRIPT" "$DUMP_FILE"' EXIT
set +e
"$GODOT_BIN" --headless --path "$STARTER" --script res://api_docs.gd >"$DUMP_FILE" 2>&1
godot_status=$?
set -e
cat "$DUMP_FILE"
if [[ "$godot_status" -ne 0 ]] || ! grep -q "API_DOCS_DUMP_OK" "$DUMP_FILE"; then
  echo "API_DOCS_FAIL: Godot did not dump registered methods" >&2
  exit 1
fi

python3 - "$ROOT/docs/api.md" "$DUMP_FILE" <<'PY'
import re
import sys
from collections import defaultdict

docs_path = sys.argv[1]
dump = open(sys.argv[2], encoding="utf-8").read().splitlines()

registered = defaultdict(lambda: {"methods": set(), "signals": set()})
for line in dump:
    parts = line.strip().split()
    if len(parts) == 3 and parts[0] == "METHOD":
        registered[parts[1]]["methods"].add(parts[2])
    elif len(parts) == 3 and parts[0] == "SIGNAL":
        registered[parts[1]]["signals"].add(parts[2])

text = open(docs_path, encoding="utf-8").read()
section_map = {
    "Hexcore": "Hexcore",
    "Hexcore.dice": "HexcoreDice",
    "Hexcore.rules and Hexcore.party": "HexcoreCreator",
    "Hexcore.combat, Hexcore.areas, and Hexcore.saves": "HexcoreEncounter",
    "Hexcore.packs and Hexcore.content": "HexcorePack",
    "Hexcore.assets": "HexcoreAssets",
    "Hexcore.net": "HexcoreSession",
    "HexcoreArea": "HexcoreArea",
    "HexcoreSpawnPoint": "HexcoreSpawnPoint",
    "HexcoreActorSpawn": "HexcoreActorSpawn",
    "HexcoreEncounterTrigger": "HexcoreEncounterTrigger",
    "HexcoreDoor": "HexcoreDoor",
    "HexcoreAreaLink": "HexcoreAreaLink",
    "HexcoreCombatGrid": "HexcoreCombatGrid",
}

documented = defaultdict(lambda: {"methods": set(), "signals": set()})
current = None
mode = None
for raw in text.splitlines():
    line = raw.strip()
    heading = None
    if line.startswith("## "):
        heading = line[3:]
    elif line.startswith("### "):
        heading = line[4:]
    if heading is not None:
        current = section_map.get(heading)
        mode = None
        continue
    if current is None:
        continue
    if line == "Methods:":
        mode = "methods"
        continue
    if line == "Signals:":
        mode = "signals"
        continue
    if line.startswith("Properties:"):
        mode = None
        continue
    match = re.match(r"- `([A-Za-z0-9_]+)", line)
    if match and mode in {"methods", "signals"}:
        documented[current][mode].add(match.group(1))

failed = False
for class_name, live in registered.items():
    docs = documented[class_name]
    missing_methods = sorted(live["methods"] - docs["methods"])
    extra_methods = sorted(docs["methods"] - live["methods"])
    missing_signals = sorted(live["signals"] - docs["signals"])
    extra_signals = sorted(docs["signals"] - live["signals"])
    if missing_methods or extra_methods or missing_signals or extra_signals:
        failed = True
        print(f"API_DOCS_FAIL {class_name}")
        if missing_methods:
            print("  undocumented methods:", ", ".join(missing_methods))
        if extra_methods:
            print("  documented methods missing from bindings:", ", ".join(extra_methods))
        if missing_signals:
            print("  undocumented signals:", ", ".join(missing_signals))
        if extra_signals:
            print("  documented signals missing from bindings:", ", ".join(extra_signals))

if failed:
    sys.exit(1)
print("API_DOCS_OK")
PY
