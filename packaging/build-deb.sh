#!/bin/sh
set -eu

root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
build="$root/build-deb"
dist="$root/dist"

cmake -S "$root" -B "$build" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr
cmake --build "$build" -j"$(nproc)"
cmake --build "$build" --target package

mkdir -p "$dist"
rm -f "$dist"/arctosconsole_*.deb
cp "$build"/arctosconsole_*.deb "$dist/"
ls -l "$dist"/arctosconsole_*.deb
