#!/bin/sh
# Build ArctosConsole as a Flatpak app (local repo only, no Flathub submission).
# Requires: flatpak-builder and the org.kde.Platform runtime + SDK
# (flatpak install org.kde.Platform org.kde.Gcc).
set -eu

root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
manifest="$root/packaging/io.arctosweblabs.ArctosConsole.yaml"
builddir="$root/flatpak-build"

if ! command -v flatpak-builder >/dev/null 2>&1; then
  echo "flatpak-builder not found — install it first." >&2
  exit 1
fi

# Use an in-repo build dir: flatpak-builder's state dir lives in the repo
# (.flatpak-builder) and it cannot use a build dir on a different filesystem.
rm -rf "$builddir"
# No --install here: installing would need privileged Flatpak system ops
# (ConfigureRemote), which an unprivileged user cannot do. The redistributable
# is the local OSTree repo, which is all this produces.
flatpak-builder --repo="$root/flatpak-local" "$builddir" "$manifest"
echo "Built io.arctosweblabs.ArctosConsole into local repo '$root/flatpak-local'."
echo "To install and run it:"
echo "  flatpak remote-add --user --no-gpg-verify arctos-local \"$root/flatpak-local\""
echo "  flatpak install --user -y arctos-local io.arctosweblabs.ArctosConsole"
echo "  flatpak run io.arctosweblabs.ArctosConsole"
