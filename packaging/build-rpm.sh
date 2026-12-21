#!/bin/sh
# Build an RPM from packaging/arctosconsole.spec.
# Requires rpmbuild and the build dependencies listed in the spec.
#
# Note: this rpmbuild (Debian/Ubuntu rpm 6.0.1) does not accept
# --builddir, --sourcedir, --rpmpath, or --specdir, so it uses the
# default rpmbuild tree ($HOME/rpmbuild). The spec and tarball are
# placed there and the result is copied into dist/.
set -eu

root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
spec="$root/packaging/arctosconsole.spec"
dist="$root/dist"

if ! command -v rpmbuild >/dev/null 2>&1; then
  echo "rpmbuild not found — install the 'rpm' package first." >&2
  exit 1
fi

SOURCES="$(rpm --eval '%{_sourcedir}')"
SPECS="$(rpm --eval '%{_specdir}')"
RPMS="$(rpm --eval '%{_rpmdir}')"

mkdir -p "$SOURCES" "$SPECS" "$RPMS" "$(rpm --eval '%{_builddir}')"

# Build the source tarball from the git tree (git archive already drops .git
# and any untracked files). Falls back to a plain copy if git is unavailable.
tarball="$SOURCES/arctosconsole-0.1.0.tar.gz"
if command -v git >/dev/null 2>&1; then
  git -C "$root" archive HEAD --format=tar.gz --prefix=arctosconsole-0.1.0/ > "$tarball"
else
  tar -czf "$tarball" -C "$root" \
    --exclude 'build' --exclude 'build-deb' --exclude 'dist' --exclude 'rpm-build'
fi

cp "$spec" "$SPECS/arctosconsole.spec"
# -bb builds the binary package only from the spec (no bare '-b' option exists).
rpmbuild --nodeps -bb "$SPECS/arctosconsole.spec"

mkdir -p "$dist"
rm -f "$dist"/arctosconsole-*.rpm
cp "$RPMS/"*/arctosconsole-*.rpm "$dist/"
ls -l "$dist"/arctosconsole-*.rpm
