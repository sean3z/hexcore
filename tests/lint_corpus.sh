#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
export HEXCORE_SCHEMA_ROOT="${HEXCORE_SCHEMA_ROOT:-$ROOT/schemas/v1}"
export HEXCORE_DATA_ROOT="${HEXCORE_DATA_ROOT:-$ROOT/data}"
LINT_BIN="${LINT_BIN:-$ROOT/build-core/hexcore-lint}"
if [[ ! -x "$LINT_BIN" ]]; then
  LINT_BIN="$ROOT/build/hexcore-lint"
fi

echo "== shipped SRD content =="
SHIPPED="$("$LINT_BIN" "$ROOT/data/srd51")"
echo "$SHIPPED"
if ! grep -q "0 errors" <<<"$SHIPPED"; then
  echo "shipped content is not lint-clean" >&2
  exit 1
fi
echo "== example Briarwatch pack =="
PACK="$("$LINT_BIN" "$ROOT/tests/fixtures/briarwatch_manor")"
echo "$PACK"
if ! grep -q "0 errors" <<<"$PACK"; then
  echo "example pack is not lint-clean" >&2
  exit 1
fi
echo "== example Goblin Den pack =="
DEN="$("$LINT_BIN" "$ROOT/tests/fixtures/goblin_den")"
echo "$DEN"
if ! grep -q "0 errors" <<<"$DEN"; then
  echo "goblin den pack is not lint-clean" >&2
  exit 1
fi

fail=0
for case_dir in "$ROOT/tests/lint_corpus"/*; do
  [[ -d "$case_dir" ]] || continue
  name="$(basename "$case_dir")"
  tmp="$(mktemp -d)"
  mkdir -p "$tmp/data" "$tmp/examples" "$tmp/tests/fixtures"
  cp -a "$ROOT/data/srd51" "$tmp/data/srd51"
  cp -a "$ROOT/tests/fixtures/briarwatch_manor" "$tmp/tests/fixtures/briarwatch_manor"
  cp -a "$ROOT/examples/rules.yaml" "$tmp/examples/rules.yaml"
  # Manor content now lives in the example pack; merge it so corpus overlays still apply.
  cp -a "$ROOT/tests/fixtures/briarwatch_manor/." "$tmp/data/srd51/"
  rm -f "$tmp/data/srd51/pack.yaml"
  ln -s "$ROOT/schemas" "$tmp/schemas"
  mkdir -p "$tmp/asset-root"
  export HEXCORE_SCHEMA_ROOT="$ROOT/schemas/v1"
  export HEXCORE_DATA_ROOT="$tmp/data"
  export HEXCORE_ASSET_ROOT="$tmp/asset-root"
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
    output="$(cd "$ROOT" && "$LINT_BIN" --save "tests/lint_corpus/nest_save/save.json" 2>&1)"
    status=$?
    set -e
    if ! grep -F -x -q "$expect" <<<"$output"; then
      echo "CASE nest_save failed" >&2
      echo "expected: $expect" >&2
      echo "$output" >&2
      fail=1
    elif [[ "$status" -eq 0 ]]; then
      echo "CASE nest_save expected non-zero exit" >&2
      fail=1
    else
      echo "CASE nest_save ok"
    fi
    rm -rf "$tmp"
    continue
  fi
  matched=1
  while IFS= read -r line || [[ -n "$line" ]]; do
    [[ -z "$line" ]] && continue
    if ! grep -F -x -q "$line" <<<"$output"; then
      matched=0
      break
    fi
  done <<<"$expect"
  if [[ "$matched" -ne 1 ]]; then
    echo "CASE $name failed" >&2
    echo "expected: $expect" >&2
    echo "$output" >&2
    fail=1
  elif [[ "$name" == "zombie_unknown_key" ]]; then
    count="$(grep -F -c "creatures/zombie.yaml:48:1: error: unknown key: not_a_field" <<<"$output" || true)"
    if [[ "$count" -ne 1 ]]; then
      echo "CASE zombie_unknown_key expected one diagnostic, got $count" >&2
      echo "$output" >&2
      fail=1
    else
      echo "CASE $name ok"
    fi
  else
    echo "CASE $name ok"
  fi
  if [[ "$name" != "flag_warning" && "$name" != missing_* && "$status" -eq 0 ]]; then
    echo "CASE $name expected non-zero exit" >&2
    fail=1
  fi
  rm -rf "$tmp"
done

if [[ "$fail" -ne 0 ]]; then
  exit 1
fi
echo "LINT_CORPUS_OK"
