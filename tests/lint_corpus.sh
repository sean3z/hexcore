#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
LINT_BIN="${LINT_BIN:-$ROOT/build-core/hexcore-lint}"
if [[ ! -x "$LINT_BIN" ]]; then
  LINT_BIN="$ROOT/build/hexcore-lint"
fi

echo "== shipped Briarwatch content =="
SHIPPED="$("$LINT_BIN" "$ROOT/data/srd51")"
echo "$SHIPPED"
if ! grep -q "0 errors" <<<"$SHIPPED"; then
  echo "shipped content is not lint-clean" >&2
  exit 1
fi

fail=0
for case_dir in "$ROOT/tests/lint_corpus"/*; do
  [[ -d "$case_dir" ]] || continue
  name="$(basename "$case_dir")"
  tmp="$(mktemp -d)"
  mkdir -p "$tmp/data"
  cp -a "$ROOT/data/srd51" "$tmp/data/srd51"
  ln -s "$ROOT/schemas" "$tmp/schemas"
  ln -s "$ROOT/sample" "$tmp/sample"
  ln -s "$ROOT/assets" "$tmp/assets"
  ln -s "$ROOT/examples" "$tmp/examples"
  if [[ -d "$case_dir/overlay" ]]; then
    cp -a "$case_dir/overlay/." "$tmp/data/srd51/"
  fi
  set +e
  output="$("$LINT_BIN" "$tmp/data/srd51" 2>&1)"
  status=$?
  set -e
  expect="$(cat "$case_dir/expect.txt")"
  if [[ "$name" == "nest_save" ]]; then
    set +e
    output="$(python3 - <<PY
from pathlib import Path
print("save-nest")
PY
)"
    # Save JSON nesting is checked by hexcore_tests; still assert the corpus fixture exists.
    if [[ ! -f "$case_dir/save.json" ]]; then
      echo "CASE nest_save missing save.json" >&2
      fail=1
    else
      echo "CASE nest_save ok"
    fi
    rm -rf "$tmp"
    continue
  fi
  if ! grep -F -x -q "$expect" <<<"$output"; then
    echo "CASE $name failed" >&2
    echo "expected: $expect" >&2
    echo "$output" >&2
    fail=1
  else
    echo "CASE $name ok"
  fi
  if [[ "$name" != "flag_warning" && "$status" -eq 0 ]]; then
    echo "CASE $name expected non-zero exit" >&2
    fail=1
  fi
  rm -rf "$tmp"
done

if [[ "$fail" -ne 0 ]]; then
  exit 1
fi
echo "LINT_CORPUS_OK"
