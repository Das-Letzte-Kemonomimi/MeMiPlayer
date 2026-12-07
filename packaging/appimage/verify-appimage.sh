#!/usr/bin/env bash
set -euo pipefail

# Verifies that a built .AppImage is a valid MeMiPlayer ELF AppImage bundle.
APPIMAGE_ARG="${1:-}"
if [[ -z "$APPIMAGE_ARG" ]]; then
    echo "Usage: $0 <path-to-AppImage>" >&2
    exit 1
fi

APPIMAGE="$(readlink -f "$APPIMAGE_ARG")"
if [[ ! -f "$APPIMAGE" ]]; then
    echo "::error::AppImage file not found: $APPIMAGE_ARG" >&2
    exit 1
fi

MAGIC="$(od -An -tx1 -N4 "$APPIMAGE" | tr -d ' \n')"
if [[ "$MAGIC" != "7f454c46" ]]; then
    echo "::error::Not a valid ELF AppImage (magic=$MAGIC): $APPIMAGE" >&2
    exit 1
fi

WORKDIR="$(mktemp -d)"
trap 'rm -rf "$WORKDIR"' EXIT

TARGET_BIN="$APPIMAGE"
if [[ ! -x "$TARGET_BIN" ]]; then
    TARGET_BIN="$WORKDIR/check.AppImage"
    cp "$APPIMAGE" "$TARGET_BIN"
    chmod +x "$TARGET_BIN"
fi

(cd "$WORKDIR" && "$TARGET_BIN" --appimage-extract >/dev/null)
ROOT="$WORKDIR/squashfs-root"

for req in AppRun usr/bin/memiplayer usr/share/applications/memiplayer.desktop; do
    if [[ ! -e "$ROOT/$req" ]]; then
        echo "::error::AppImage missing required path: $req" >&2
        exit 1
    fi
done

echo "✅ Verified MeMiPlayer AppImage: $(basename "$APPIMAGE")"
