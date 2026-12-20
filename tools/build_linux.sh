#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="${HEXCORE_LINUX_BUILD:-$ROOT/build-linux}"
CXX_BIN="${CMAKE_CXX_COMPILER:-g++-16}"

cmake -S "$ROOT" -B "$BUILD" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_COMPILER="$CXX_BIN" \
  -DGODOTCPP_TARGET=template_release
cmake --build "$BUILD"
echo "LINUX_BUILD_OK $BUILD"
