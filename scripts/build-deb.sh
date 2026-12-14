#!/usr/bin/env bash
# Builds dist/kamlynk_<version>_amd64.deb from the native build/ tree.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="${1:-$ROOT/build}"
VERSION="$(sed -n 's/^project(KamLynk VERSION \([0-9.]*\).*/\1/p' "$ROOT/CMakeLists.txt")"
PKG_NAME="kamlynk"
ARCH="amd64"
STAGE="$ROOT/build-deb"
OUT_DIR="$ROOT/dist"
DEB_FILE="$OUT_DIR/${PKG_NAME}_${VERSION}_${ARCH}.deb"

if [[ ! -x "$BUILD/kamlynk" ]]; then
    echo "Missing $BUILD/kamlynk. Run cmake --build build first." >&2
    exit 1
fi

rm -rf "$STAGE"
mkdir -p "$STAGE/DEBIAN" "$OUT_DIR"

DESTDIR="$STAGE" cmake --install "$BUILD" --prefix /opt/kamlynk

mkdir -p "$STAGE/usr/bin" \
         "$STAGE/usr/share/applications" \
         "$STAGE/usr/share/icons/hicolor/scalable/apps" \
         "$STAGE/etc/udev/rules.d"

ln -sf /opt/kamlynk/bin/kamlynk "$STAGE/usr/bin/kamlynk"
cp "$ROOT/packaging/kamlynk.desktop" "$STAGE/usr/share/applications/kamlynk.desktop"
cp "$ROOT/packaging/kamlynk.svg" "$STAGE/usr/share/icons/hicolor/scalable/apps/kamlynk.svg"
cp "$ROOT/packaging/99-kamlynk-sony-camera.rules" "$STAGE/etc/udev/rules.d/99-kamlynk-sony-camera.rules"

cat > "$STAGE/DEBIAN/control" <<EOF
Package: ${PKG_NAME}
Version: ${VERSION}
Section: video
Priority: optional
Architecture: ${ARCH}
Maintainer: KamLynk Contributors
Depends: libc6 (>= 2.34), libstdc++6, libgphoto2-6t64 | libgphoto2-6, libgphoto2-port12t64 | libgphoto2-port12, libqt6core6t64 | libqt6core6, libqt6gui6t64 | libqt6gui6, libqt6quick6, libqt6qml6, libqt6quickcontrols2-6, libqt6svg6, libqt6keychain1, qml6-module-qtquick-controls, qml6-module-qtquick-templates, qml6-module-qtquick-layouts, qml6-module-qtquick-window, qml6-module-qtquick-dialogs
Description: Remote control for Sony cameras on Linux (ZV-E10, ZV-E10 II, Alpha)
 Live preview, recording, exposure, focus, zoom and photo transfer over USB or Wi-Fi.
 Includes Sony Camera Remote SDK and libgphoto2/PTP-IP support.
EOF

cat > "$STAGE/DEBIAN/postinst" <<'EOF'
#!/bin/sh
set -e
if command -v udevadm >/dev/null 2>&1; then
    udevadm control --reload-rules || true
    udevadm trigger --subsystem-match=usb || true
fi
EOF
chmod 0755 "$STAGE/DEBIAN/postinst"

dpkg-deb --build --root-owner-group "$STAGE" "$DEB_FILE"
rm -rf "$STAGE"
echo "Built $DEB_FILE"
