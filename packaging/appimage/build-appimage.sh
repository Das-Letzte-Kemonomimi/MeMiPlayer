#!/usr/bin/env bash
set -euo pipefail

# Builds an AppImage / AppDir bundle for MeMiPlayer.
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD_DIR="${BUILD_DIR:-$ROOT_DIR/build-release}"
APPDIR="${ROOT_DIR}/build-appimage/AppDir"
OUT_DIR="${ROOT_DIR}/dist"
VERSION="$(tr -d '[:space:]' < "$ROOT_DIR/VERSION")"

echo "=== [MeMiPlayer] Building AppImage (version $VERSION) ==="

rm -rf "$APPDIR"
mkdir -p "$APPDIR/usr/bin" "$APPDIR/usr/share/applications" \
    "$APPDIR/usr/share/icons/hicolor/scalable/apps" "$OUT_DIR"

cmake -B "$BUILD_DIR" -S "$ROOT_DIR" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr \
    -DMEMIPLAYER_BUILD_TESTS=OFF
cmake --build "$BUILD_DIR" --parallel
DESTDIR="$APPDIR" cmake --install "$BUILD_DIR"

cp "$ROOT_DIR/packaging/memiplayer.desktop" "$APPDIR/memiplayer.desktop"
cp "$ROOT_DIR/resources/icons/memiplayer.svg" "$APPDIR/memiplayer.svg"

if command -v linuxdeploy >/dev/null 2>&1; then
    export QMAKE="$(command -v qmake6 || command -v /usr/lib/qt6/bin/qmake || command -v qmake || true)"
    OUTPUT_APPIMAGE="${OUT_DIR}/MeMiPlayer_${VERSION}_amd64.AppImage"
    LINUXDEPLOY_OUTPUT_VERSION="$VERSION" linuxdeploy \
        --appdir "$APPDIR" \
        --desktop-file "$APPDIR/memiplayer.desktop" \
        --icon-file "$APPDIR/memiplayer.svg" \
        --plugin qt \
        --output appimage
    GENERATED="$(ls -1 MeMiPlayer*.AppImage 2>/dev/null | head -n1 || true)"
    if [[ -n "$GENERATED" ]]; then
        mv "$GENERATED" "$OUTPUT_APPIMAGE"
        echo "Generated: $OUTPUT_APPIMAGE"
    fi
elif command -v appimagetool >/dev/null 2>&1; then
    cp "$ROOT_DIR/packaging/appimage/AppRun" "$APPDIR/AppRun"
    chmod +x "$APPDIR/AppRun"
    ARCH=x86_64 appimagetool "$APPDIR" "${OUT_DIR}/MeMiPlayer_${VERSION}_amd64.AppImage"
else
    cp "$ROOT_DIR/packaging/appimage/AppRun" "$APPDIR/AppRun"
    chmod +x "$APPDIR/AppRun"
    echo "AppDir prepared at $APPDIR (install linuxdeploy or appimagetool to pack .AppImage)."
fi
