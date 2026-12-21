#!/bin/sh
# Build ArctosConsole as a Flatpak app (local repo only, no Flathub submission).
# Requires: flatpak-builder and the org.kde.Platform runtime + SDK
# (flatpak install org.kde.Platform org.kde.Gcc).
set -eu

root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
manifest="$root/packaging/io.arctosweblabs.ArctosConsole.json"
builddir="/tmp/flatpak-build"

if ! command -v flatpak-builder >/dev/null 2>&1; then
  echo "flatpak-builder not found — install it first." >&2
  exit 1
fi

rm -rf "$builddir"
flatpak-builder --install /tmp/flatpak-local \
                --repo="$root/flatpak-local" \
                "$manifest" "$builddir"
echo "Built io.arctosweblabs.ArctosConsole into local repo '$root/flatpak-local'."
echo "Run it with: flatpak --installation /tmp/flatpak-local run io.arctosweblabs.ArctosConsole"
