#!/usr/bin/env bash
set -euo pipefail

# ==============================================================================
# MeMiPlayer: build-portable.sh <AppImage> <out-dir> <version>
# ==============================================================================

[[ $# -eq 3 ]] || { echo "Usage: $0 <path-to-AppImage> <out-dir> <version>" >&2; exit 2; }

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
APPIMAGE="$(readlink -f "$1")"
OUT_DIR="$2"
VERSION="$3"

NAME="memiplayer-${VERSION}-x86_64"
mkdir -p "$OUT_DIR"
TARBALL="$(cd "$OUT_DIR" && pwd)/${NAME}.tar.gz"

WORKDIR="$(mktemp -d)"
trap 'rm -rf "$WORKDIR"' EXIT

cp "$APPIMAGE" "$WORKDIR/source.AppImage"
chmod +x "$WORKDIR/source.AppImage"
(cd "$WORKDIR" && ./source.AppImage --appimage-extract >/dev/null)
rm -f "$WORKDIR/source.AppImage"

ROOT="$WORKDIR/$NAME"
mv "$WORKDIR/squashfs-root" "$ROOT"

install -m755 "$SCRIPT_DIR/memiplayer" "$ROOT/memiplayer"
install -m755 "$SCRIPT_DIR/install-desktop-entry.sh" "$ROOT/install-desktop-entry.sh"
install -m644 "$SCRIPT_DIR/README.txt" "$ROOT/README.txt"
chmod -R u+rwX,go+rX,go-w "$ROOT"

tar --owner=0 --group=0 --numeric-owner --sort=name -C "$WORKDIR" -czf "$TARBALL" "$NAME"
echo "Built portable tarball: $TARBALL"
