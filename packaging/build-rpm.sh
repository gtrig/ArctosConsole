#!/bin/sh
# Build an RPM from packaging/arctosconsole.spec.
# Requires rpmbuild and the build dependencies listed in the spec.
set -eu

root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
spec="$root/packaging/arctosconsole.spec"
build="$root/rpm-build"
dist="$root/dist"

if ! command -v rpmbuild >/dev/null 2>&1; then
  echo "rpmbuild not found — install the 'rpm' package first." >&2
  exit 1
fi

mkdir -p "$build/SOURCES" "$build/BUILD" "$build/RPMBUILD" "$build/RPMS"
# Build the source tarball from the git tree (git archive already drops .git
# and any untracked files). Falls back to a plain copy if git is unavailable.
tarball="$build/SOURCES/arctosconsole-0.1.0.tar.gz"
if command -v git >/dev/null 2>&1; then
  git -C "$root" archive HEAD --prefix=arctosconsole-0.1.0 > "$tarball"
else
  tar -czf "$tarball" -C "$root" \
    --exclude 'build' --exclude 'build-deb' --exclude 'dist' --exclude 'rpm-build'
fi

cp "$spec" "$build/SOURCES/arctosconsole.spec"
rpmbuild --nodeps -b --buildroot="$build/BUILDROOT" \
         --builddir="$build/BUILD" \
         --sourcedir="$build/SOURCES" \
         --rpmpath="$build/RPMS" "$build/SOURCES/arctosconsole.spec"

mkdir -p "$dist"
rm -f "$dist"/arctosconsole-*.rpm
cp "$build/RPMS/"*/arctosconsole-*.rpm "$dist/"
ls -l "$dist"/arctosconsole-*.rpm
