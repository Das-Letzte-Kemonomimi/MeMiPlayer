#!/usr/bin/env bash
set -euo pipefail

# MeMiPlayer Linux one-liner installer (mirrors Auralune's install.sh workflow)
REPO="Das-Letzte-Kemonomimi/MeMiPlayer"
VERSION="1.0.0"
CHANNEL="stable"

for arg in "$@"; do
    case "$arg" in
        --dev) CHANNEL="dev" ;;
        --stable) CHANNEL="stable" ;;
        *) echo "Unknown option: $arg" >&2; exit 2 ;;
    esac
done

INSTALL_DIR="${HOME}/.local/share/memiplayer"
BIN_DIR="${HOME}/.local/bin"
mkdir -p "$INSTALL_DIR" "$BIN_DIR"

if [[ "$CHANNEL" == "dev" ]]; then
    URL="https://github.com/${REPO}/releases/download/dev-build/MeMiPlayer-dev-x86_64.AppImage"
    TARGET="$INSTALL_DIR/MeMiPlayer-dev.AppImage"
    BIN_NAME="memiplayer-dev"
else
    URL="https://github.com/${REPO}/releases/download/v${VERSION}/MeMiPlayer_${VERSION}_amd64.AppImage"
    TARGET="$INSTALL_DIR/MeMiPlayer.AppImage"
    BIN_NAME="memiplayer"
fi

echo "==> Downloading MeMiPlayer ($CHANNEL) from $URL..."
curl -fSL "$URL" -o "$TARGET"
chmod +x "$TARGET"
ln -sf "$TARGET" "$BIN_DIR/$BIN_NAME"

echo "✅ Installed $BIN_NAME -> $TARGET"
echo "Make sure $BIN_DIR is in your PATH."
