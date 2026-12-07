#!/usr/bin/env bash
set -euo pipefail

# ==============================================================================
# MeMiPlayer: macOS .app bundle & DMG packager
# ==============================================================================

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "$ROOT_DIR"

BUILD_DIR="${1:-build-macos}"
VERSION="$(tr -d '[:space:]' < VERSION)"
APP_BUNDLE="${BUILD_DIR}/memiplayer.app"

if [[ ! -d "$APP_BUNDLE" ]]; then
    echo "ERROR: Built macOS app bundle not found at '$APP_BUNDLE'." >&2
    exit 1
fi

mkdir -p dist
STAGED_APP="dist/MeMiPlayer.app"
rm -rf "$STAGED_APP"
cp -R "$APP_BUNDLE" "$STAGED_APP"

if command -v macdeployqt >/dev/null 2>&1; then
    macdeployqt "$STAGED_APP" -verbose=1
fi

DMG_OUT="dist/MeMiPlayer_${VERSION}_macos.dmg"
rm -f "$DMG_OUT"

if command -v hdiutil >/dev/null 2>&1; then
    TMP_DMG_SRC="dist/dmg-stage"
    rm -rf "$TMP_DMG_SRC"
    mkdir -p "$TMP_DMG_SRC"
    cp -R "$STAGED_APP" "$TMP_DMG_SRC/"
    ln -s /Applications "$TMP_DMG_SRC/Applications"
    cp LICENSE NOTICE "$TMP_DMG_SRC/"
    hdiutil create -volname "MeMiPlayer ${VERSION}" -srcfolder "$TMP_DMG_SRC" -ov -format UDZO "$DMG_OUT"
    rm -rf "$TMP_DMG_SRC"
fi

ls -lh dist/
