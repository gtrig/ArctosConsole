#!/bin/sh
# Build all distributables: Debian (.deb), RPM (.rpm), and Flatpak.
# Generates files only — nothing is installed.
#
# Usage:
#   ./build-all.sh            # build all three
#   ./build-all.sh deb        # build just the .deb
#   ./build-all.sh rpm        # build just the .rpm
#   ./build-all.sh flatpak    # build just the Flatpak app
set -eu

root=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
dist="$root/dist"

check() {
  # $1 = human-readable label, $2.. = glob patterns that must match
  label=$1; shift
  ok=1
  for pattern in "$@"; do
    for f in $pattern; do
      [ -e "$f" ] && ok=0
    done
  done
  if [ "$ok" -ne 0 ]; then
    echo "  ERROR: $label artifact not produced (no file matching $*)" >&2
    return 1
  fi
}

build_deb() {
  echo "=== Building Debian package ==="
  sh "$root/packaging/build-deb.sh"
  check "deb" "$dist"/arctosconsole_*.deb
}

build_rpm() {
  echo "=== Building RPM package ==="
  sh "$root/packaging/build-rpm.sh"
  check "rpm" "$dist"/arctosconsole-*.rpm
}

build_flatpak() {
  echo "=== Building Flatpak package ==="
  sh "$root/packaging/build-flatpak.sh"
  # The Flatpak redistributable is the OSTree repo at flatpak-local/, whose
  # artifact is the app ref (not a .rpm file).
  check "flatpak" "$root/flatpak-local/refs/heads/app/io.arctosweblabs.ArctosConsole/x86_64/master"
}

case "${1:-all}" in
  deb)     build_deb ;;
  rpm)     build_rpm ;;
  flatpak) build_flatpak ;;
  all)
    build_deb
    build_rpm
    build_flatpak
    ;;
  *)
    echo "Usage: $0 [deb|rpm|flatpak|all]" >&2
    exit 1
    ;;
esac

echo "=== All artifacts generated in $dist ==="
ls -l "$dist"/* 2>/dev/null || true
