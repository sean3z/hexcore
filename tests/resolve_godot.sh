#!/usr/bin/env bash
# Resolve a Godot binary from GODOT, GODOT_BIN, or PATH.
# Prints the path and returns 0. Returns 1 when none is available.

resolve_godot() {
  local candidate=""
  if [[ -n "${GODOT:-}" ]]; then
    candidate="$GODOT"
  elif [[ -n "${GODOT_BIN:-}" ]]; then
    candidate="$GODOT_BIN"
  elif command -v godot >/dev/null 2>&1; then
    candidate="$(command -v godot)"
  elif command -v godot4 >/dev/null 2>&1; then
    candidate="$(command -v godot4)"
  fi
  if [[ -z "$candidate" ]]; then
    return 1
  fi
  if [[ -x "$candidate" ]] || command -v "$candidate" >/dev/null 2>&1; then
    printf '%s\n' "$candidate"
    return 0
  fi
  return 1
}
