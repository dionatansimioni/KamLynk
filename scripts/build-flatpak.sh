#!/usr/bin/env bash
# Builds dist/KamLynk-<version>-x86_64.flatpak for local / GitHub Releases distribution.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
VERSION="$(sed -n 's/^project(KamLynk VERSION \([0-9.]*\).*/\1/p' "$ROOT/CMakeLists.txt")"
MANIFEST="$ROOT/packaging/flatpak/io.github.dionatansimioni.KamLynk.yml"
BUILD_DIR="$ROOT/build-flatpak"
REPO_DIR="$ROOT/build-flatpak-repo"
OUT_DIR="$ROOT/dist"
BUNDLE="$OUT_DIR/KamLynk-${VERSION}-x86_64.flatpak"

if ! command -v flatpak-builder >/dev/null 2>&1; then
    echo "flatpak-builder not found." >&2
    exit 1
fi

mkdir -p "$OUT_DIR"
flatpak-builder --user --force-clean --repo="$REPO_DIR" --install-deps-from=flathub "$BUILD_DIR" "$MANIFEST"
flatpak build-bundle "$REPO_DIR" "$BUNDLE" io.github.dionatansimioni.KamLynk
echo "Built $BUNDLE"
