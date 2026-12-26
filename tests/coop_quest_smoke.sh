#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PORT="${HEXCORE_COOP_QUEST_PORT:-17772}"
GODOT_BIN="${GODOT_BIN:-godot}"
HOST_LOG="$(mktemp)"
CLIENT_LOG="$(mktemp)"

cleanup() {
  if [[ -n "${HOST_PID:-}" ]] && kill -0 "$HOST_PID" 2>/dev/null; then
    kill "$HOST_PID" 2>/dev/null || true
    wait "$HOST_PID" 2>/dev/null || true
  fi
  rm -f "$HOST_LOG" "$CLIENT_LOG"
}
trap cleanup EXIT

"$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --coop-quest-smoke host --port "$PORT" >"$HOST_LOG" 2>&1 &
HOST_PID=$!

for _ in $(seq 1 40); do
  if grep -q "COOP_HOST_LISTENING" "$HOST_LOG"; then
    break
  fi
  sleep 0.25
done

"$GODOT_BIN" --headless --path "${HEXCORE_GAME_ROOT:?set HEXCORE_GAME_ROOT}" -- --coop-quest-smoke client --port "$PORT" --join "127.0.0.1:${PORT}" >"$CLIENT_LOG" 2>&1

wait "$HOST_PID"
HOST_PID=""

echo "----- host -----"
cat "$HOST_LOG"
echo "----- client -----"
cat "$CLIENT_LOG"

if grep -q "ERROR:" "$HOST_LOG" || grep -q "ERROR:" "$CLIENT_LOG"; then
  echo "coop quest smoke failed" >&2
  exit 1
fi

if grep -q "COOP_QUEST_SMOKE_OK" "$HOST_LOG" && grep -q "COOP_QUEST_SMOKE_OK" "$CLIENT_LOG"; then
  echo "COOP_QUEST_SMOKE_OK"
  exit 0
fi

echo "coop quest smoke failed" >&2
exit 1
