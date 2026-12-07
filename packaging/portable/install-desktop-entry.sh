#!/usr/bin/env bash
set -euo pipefail

HERE="$(cd "$(dirname "$(readlink -f "$0")")" && pwd)"
APPS_DIR="${XDG_DATA_HOME:-$HOME/.local/share}/applications"
ICON_DIR="${XDG_DATA_HOME:-$HOME/.local/share}/icons/hicolor/scalable/apps"

mkdir -p "$APPS_DIR" "$ICON_DIR"
cp "$HERE/usr/share/icons/hicolor/scalable/apps/memiplayer.svg" "$ICON_DIR/memiplayer.svg"

sed "s|^Exec=.*|Exec=\"$HERE/memiplayer\" %U|" \
    "$HERE/usr/share/applications/memiplayer.desktop" > "$APPS_DIR/memiplayer.desktop"

command -v update-desktop-database >/dev/null 2>&1 && update-desktop-database "$APPS_DIR" || true
echo "✅ Installed MeMiPlayer desktop entry to $APPS_DIR"
