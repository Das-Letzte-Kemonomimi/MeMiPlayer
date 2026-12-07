#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$SCRIPT_DIR/.."

VERSION="${1:-}"
FIELD="${2:-}"
if [[ -z "$VERSION" || -z "$FIELD" ]]; then
    echo "Usage: $0 <X.Y.Z> <codename|date|notes>" >&2
    exit 2
fi

python3 "$ROOT_DIR/scripts/changelog.py" notes "$VERSION" "$FIELD"
