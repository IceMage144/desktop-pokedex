#!/usr/bin/env bash
#
# test-windows.sh
#
# Configures and builds the desktop-pokedex app in Debug mode with tests
# enabled, then runs the GoogleTest suite through CTest. Any flags passed to
# this script are forwarded to ctest, e.g.:
#
#   scripts/test-windows.sh                                  # all tests
#   scripts/test-windows.sh -R ParsePokemonMoves             # matching tests
#   scripts/test-windows.sh -V                               # verbose output
#   scripts/test-windows.sh --output-on-failure              # show failing output

set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$REPO_ROOT"

BUILD_DIR="build"

# --- Configure / Build ---------------------------------------------------------

echo "==> Configuring (multi-config, tests ON)..."
CONFIG_ARGS=(-B "$BUILD_DIR" -S . -DPOKEDEX_BUILD_TESTS=ON)
if [[ ! -f "$BUILD_DIR/CMakeCache.txt" ]]; then
    if [[ -n "${VCPKG_ROOT:-}" ]]; then
        CONFIG_ARGS+=("-DCMAKE_TOOLCHAIN_FILE=${VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake")
    else
        echo "error: no existing CMake cache and VCPKG_ROOT is not set;" >&2
        echo "       cannot locate the vcpkg toolchain file." >&2
        exit 1
    fi
fi
cmake "${CONFIG_ARGS[@]}"

echo "==> Building Debug (app + tests)..."
cmake --build "$BUILD_DIR" --config Debug

# --- Run tests -----------------------------------------------------------------

echo "==> Running ctest $*..."
ctest --test-dir "$BUILD_DIR" -C Debug "$@"
