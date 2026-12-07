#!/usr/bin/env bash
set -euo pipefail

BIN="${1:-./build/memiplayer}"
if [[ ! -x "$BIN" ]]; then
    echo "❌ Binary not found or not executable: $BIN" >&2
    exit 1
fi

export QT_QPA_PLATFORM="${QT_QPA_PLATFORM:-offscreen}"
"$BIN" --version
"$BIN" --help >/dev/null
echo "✅ Smoke test passed for $BIN"
