#!/usr/bin/env bash
set -euo pipefail

# ==============================================================================
# MeMiPlayer: Local CI parity test runner
# ==============================================================================

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

BUILD_DIR="${BUILD_DIR:-$ROOT_DIR/build-ci}"
FIX=false
FAST=false

for arg in "$@"; do
    case "$arg" in
        --fix) FIX=true ;;
        --fast) FAST=true ;;
        *) echo "Unknown flag: $arg" >&2; exit 2 ;;
    esac
done

echo "==> [1/5] Validating shell scripts (bash -n)..."
find . -name '*.sh' -not -path './build*' -print0 | xargs -0 -n1 bash -n

echo "==> [2/5] Validating changelog.json and LICENSE/NOTICE..."
python3 scripts/changelog.py validate
bash packaging/verify-licenses.sh

echo "==> [3/5] Checking C++ formatting (clang-format)..."
if command -v clang-format >/dev/null 2>&1; then
    mapfile -t CPP_FILES < <(find src tests -type f \( -name '*.h' -o -name '*.cpp' \) | sort)
    if [[ "$FIX" == "true" ]]; then
        clang-format -i "${CPP_FILES[@]}"
    else
        clang-format --dry-run --Werror "${CPP_FILES[@]}"
    fi
else
    echo "clang-format not found; skipping format check."
fi

if [[ "$FAST" == "true" ]]; then
    echo "==> Fast mode enabled; skipping full CMake build."
    exit 0
fi

echo "==> [4/5] Configuring & building with CMake..."
cmake -B "$BUILD_DIR" -G Ninja -DCMAKE_BUILD_TYPE=Release -DMEMIPLAYER_BUILD_TESTS=ON
cmake --build "$BUILD_DIR" --parallel

echo "==> [5/5] Running CTest unit suite & smoke test..."
ctest --test-dir "$BUILD_DIR" --output-on-failure
bash packaging/smoke-test.sh "$BUILD_DIR/memiplayer"
