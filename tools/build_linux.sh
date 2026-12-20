#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="${HEXCORE_LINUX_BUILD:-$ROOT/build-linux}"
CXX_BIN="${CMAKE_CXX_COMPILER:-g++-16}"
SYSROOT="${HEXCORE_LINUX_SYSROOT:-/tmp/deb-sysroot}"

prepare_debian_sysroot() {
  if [[ -f "$SYSROOT/usr/lib/x86_64-linux-gnu/crt1.o" && -f "$SYSROOT/lib/x86_64-linux-gnu/libc.so.6" ]]; then
    return
  fi
  local tmp
  tmp="$(mktemp -d)"
  curl -fsSL -o "$tmp/libc6-dev.deb" http://deb.debian.org/debian/pool/main/g/glibc/libc6-dev_2.36-9+deb12u14_amd64.deb
  curl -fsSL -o "$tmp/linux-libc-dev.deb" http://deb.debian.org/debian/pool/main/l/linux/linux-libc-dev_6.1.176-1_amd64.deb
  curl -fsSL -o "$tmp/libc6.deb" http://deb.debian.org/debian/pool/main/g/glibc/libc6_2.36-9+deb12u14_amd64.deb
  mkdir -p "$SYSROOT"
  dpkg-deb -x "$tmp/libc6-dev.deb" "$SYSROOT"
  dpkg-deb -x "$tmp/linux-libc-dev.deb" "$SYSROOT"
  dpkg-deb -x "$tmp/libc6.deb" "$SYSROOT"
  mkdir -p "$SYSROOT/lib64"
  ln -sfn ../lib/x86_64-linux-gnu/ld-linux-x86-64.so.2 "$SYSROOT/lib64/ld-linux-x86-64.so.2"
  rm -rf "$tmp"
}

prepare_debian_sysroot

# Link against Debian 12 glibc so the same Linux binaries run on Ubuntu 24.04
# and Debian 12. libstdc++ and libgcc stay statically linked.
SYSROOT_FLAGS="--sysroot=${SYSROOT} -B${SYSROOT}/usr/lib/x86_64-linux-gnu"
INCLUDE_FLAGS="--sysroot=${SYSROOT} -isystem /usr/include/c++/16 -isystem /usr/include/x86_64-linux-gnu/c++/16 -isystem /usr/include/c++/16/backward -isystem /usr/lib/gcc/x86_64-linux-gnu/16/include"

cmake -S "$ROOT" -B "$BUILD" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_COMPILER="$CXX_BIN" \
  -DCMAKE_C_COMPILER="${CMAKE_C_COMPILER:-gcc-16}" \
  -DCMAKE_CXX_FLAGS="$INCLUDE_FLAGS" \
  -DCMAKE_C_FLAGS="--sysroot=${SYSROOT} -isystem /usr/lib/gcc/x86_64-linux-gnu/16/include" \
  -DCMAKE_EXE_LINKER_FLAGS="$SYSROOT_FLAGS -static-libstdc++ -static-libgcc" \
  -DCMAKE_SHARED_LINKER_FLAGS="$SYSROOT_FLAGS -static-libstdc++ -static-libgcc" \
  -DHEXCORE_BUILD_TESTS=OFF \
  -DHEXCORE_GLIBC_COMPAT=ON \
  -DGODOTCPP_TARGET=template_release
cmake --build "$BUILD"
echo "LINUX_BUILD_OK $BUILD"
