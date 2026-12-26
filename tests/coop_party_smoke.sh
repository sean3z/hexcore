#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
# shellcheck source=resolve_godot.sh
source "$ROOT/tests/resolve_godot.sh"
PORT="${HEXCORE_COOP_PORT:-17781}"

if ! GODOT_BIN="$(resolve_godot)"; then
  echo "COOP_PARTY_SKIP no Godot binary"
  exit 0
fi

HOST_LOG="$(mktemp)"
cleanup() {
  if [[ -n "${HOST_PID:-}" ]] && kill -0 "$HOST_PID" 2>/dev/null; then
    kill "$HOST_PID" 2>/dev/null || true
    wait "$HOST_PID" 2>/dev/null || true
  fi
  rm -f "$HOST_LOG"
}
trap cleanup EXIT

HEXCORE_PACK_CACHE="/tmp/hexcore-pack-cache-party-host" "$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --coop-party-smoke host --port "$PORT" >"$HOST_LOG" 2>&1 &
HOST_PID=$!

for _ in $(seq 1 40); do
  if grep -q "COOP_HOST_LISTENING" "$HOST_LOG"; then
    break
  fi
  sleep 0.25
done

pids=()
for i in 1 2 3 4 5; do
  log="$(mktemp)"
  HEXCORE_PACK_CACHE="/tmp/hexcore-pack-cache-party-$i" "$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --coop-party-smoke client --port "$PORT" --join "127.0.0.1:${PORT}" >"$log" 2>&1 &
  pids+=("$!")
  echo "$log" >>"$HOST_LOG.clients"
done

for pid in "${pids[@]}"; do
  wait "$pid" || true
done
for _ in $(seq 1 40); do
  if grep -q "COOP_PARTY_OK" "$HOST_LOG"; then
    break
  fi
  sleep 0.25
done
kill "$HOST_PID" 2>/dev/null || true
wait "$HOST_PID" 2>/dev/null || true
HOST_PID=""

if grep -q "COOP_PARTY_OK" "$HOST_LOG"; then
  echo "COOP_PARTY_OK"
  exit 0
fi
echo "coop party smoke failed" >&2
exit 1
