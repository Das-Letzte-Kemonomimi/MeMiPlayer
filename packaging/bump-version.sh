#!/usr/bin/env bash
set -euo pipefail

# ==============================================================================
# MeMiPlayer: bump-version.sh <X.Y.Z | X.Y.Z-dev>
# ==============================================================================

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR/.."

NEW="${1:-}"
if [[ ! "$NEW" =~ ^[0-9]+\.[0-9]+\.[0-9]+(-dev)?$ ]]; then
    echo "Usage: $0 <X.Y.Z | X.Y.Z-dev>" >&2
    exit 2
fi

OLD_APP="$(tr -d '[:space:]' < VERSION)"
echo "🔢 App version: $OLD_APP -> $NEW"
printf '%s\n' "$NEW" > VERSION

if [[ "$NEW" == *-dev ]]; then
    python3 scripts/changelog.py start-dev "$NEW"
    echo "✅ Dev version updated to $NEW."
    exit 0
fi

# Stable version: update install.sh & Arch PKGBUILDs
sed -i -E 's/^VERSION="[^"]*"/VERSION="'"$NEW"'"/' install.sh
sed -i -E 's/^pkgver=.*/pkgver='"$NEW"'/' packaging/archlinux/PKGBUILD packaging/archlinux/PKGBUILD-bin

echo "✅ Stable version files updated to $NEW."
