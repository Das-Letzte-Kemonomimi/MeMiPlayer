#!/usr/bin/env bash
set -euo pipefail

# ==============================================================================
# MeMiPlayer: check-release-content.sh <X.Y.Z> [--strict-versions]
# ==============================================================================

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR/.."

VERSION="${1:-}"
STRICT="${2:-}"
if [[ ! "$VERSION" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]; then
    echo "Usage: $0 <X.Y.Z> [--strict-versions]" >&2
    exit 2
fi

fail=0
bad() { echo "❌ $*" >&2; fail=1; }

if ! python3 scripts/changelog.py validate >/dev/null 2>&1; then
    python3 scripts/changelog.py validate >&2 || true
    bad "data/changelog.json failed validation."
elif ! jq -e --arg v "$VERSION" '.[0].version == $v and .[0].isLatest == true and ((.[0].isDev // false) == false)' data/changelog.json >/dev/null 2>&1; then
    bad "data/changelog.json: entry 0 is not promoted to stable version $VERSION with isLatest=true."
else
    notes=$(packaging/release-notes.sh "$VERSION" notes || true)
    [[ -n "${notes//[[:space:]]/}" ]] || bad "data/changelog.json: release notes for $VERSION are empty."
fi

for f in README.md README.pl.md; do
    grep -qF "releases/tag/v$VERSION" "$f" || bad "$f: version badge does not point at v$VERSION."
done

if [[ "$STRICT" == "--strict-versions" ]]; then
    APP_VER="$(tr -d '[:space:]' < VERSION)"
    [[ "$APP_VER" == "$VERSION" ]] || bad "VERSION ($APP_VER) != $VERSION"
    grep -qF "VERSION=\"$VERSION\"" install.sh || bad "install.sh does not pin VERSION=\"$VERSION\""
fi

if (( fail )); then
    exit 1
fi
echo "✅ Release content for $VERSION is complete."
