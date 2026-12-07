#!/usr/bin/env bash
set -euo pipefail

# ==============================================================================
# MeMiPlayer: License, NOTICE & FFmpeg nonfree compliance verifier
# ==============================================================================

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

for req in LICENSE NOTICE; do
    if [[ ! -s "$req" ]]; then
        echo "ERROR: Required license file '$req' is missing or empty." >&2
        exit 1
    fi
done

for dep in "Qt 6" "libmpv" "FFmpeg" "yt-dlp"; do
    if ! grep -qi "$dep" NOTICE; then
        echo "ERROR: NOTICE must document third-party dependency '$dep'." >&2
        exit 1
    fi
done

# Ensure no script or workflow configures or requires --enable-nonfree FFmpeg builds
if grep -rn --exclude="verify-licenses.sh" --exclude="NOTICE" --exclude="*.md" \
    -- "--enable-nonfree" .github packaging scripts CMakeLists.txt src >/dev/null 2>&1; then
    echo "ERROR: Forbidden '--enable-nonfree' reference found in build/packaging scripts." >&2
    exit 1
fi

echo "License, NOTICE, and nonfree-free build checks passed."
