#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="${HEXCORE_WINDOWS_BUILD:-$ROOT/build-windows}"

if [[ -x /opt/llvm-mingw/bin/x86_64-w64-mingw32-clang++ ]]; then
  CXX_BIN=/opt/llvm-mingw/bin/x86_64-w64-mingw32-clang++
  CC_BIN=/opt/llvm-mingw/bin/x86_64-w64-mingw32-clang
  SYSTEM=Windows
elif command -v x86_64-w64-mingw32-g++ >/dev/null 2>&1; then
  CXX_BIN=x86_64-w64-mingw32-g++
  CC_BIN=x86_64-w64-mingw32-gcc
  SYSTEM=Windows
else
  echo "no mingw C++ compiler found" >&2
  exit 1
fi

cmake -S "$ROOT" -B "$BUILD" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_SYSTEM_NAME="$SYSTEM" \
  -DCMAKE_C_COMPILER="$CC_BIN" \
  -DCMAKE_CXX_COMPILER="$CXX_BIN" \
  -DCMAKE_CXX_STANDARD=26 \
  -DHEXCORE_BUILD_TESTS=OFF \
  -DGODOTCPP_TARGET=template_release \
  -DCMAKE_FIND_ROOT_PATH_MODE_PROGRAM=NEVER
cmake --build "$BUILD"
echo "WINDOWS_BUILD_OK $BUILD"
