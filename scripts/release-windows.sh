#!/usr/bin/env bash
#
# release-windows.sh
#
# Builds the desktop-pokedex app in Release mode (without tests), packages the
# executable and its runtime DLLs into a versioned zip, and prints markdown
# release notes generated from the Conventional Commits between two git tags.
#
# Usage: scripts/release-windows.sh <previous-tag> <new-tag>
#   e.g. scripts/release-windows.sh v0.1.0 v0.2.0
#
# The previous tag may be passed with or without the leading "v" for the
# zip name purposes; the zip is always named desktop-pokedex-vX.Y.Z-win64.zip
# where vX.Y.Z is the second argument.

set -euo pipefail

usage() {
    echo "Usage: $(basename "$0") <previous-tag> <new-tag>" >&2
    echo "  e.g. $(basename "$0") v0.1.0 v0.2.0" >&2
    exit 1
}

[[ $# -eq 2 ]] || usage

PREV_TAG="$1"
NEW_TAG="$2"

# Ensure both tags carry the leading "v".
[[ "$PREV_TAG" == v* ]] || PREV_TAG="v${PREV_TAG}"
[[ "$NEW_TAG"  == v* ]] || NEW_TAG="v${NEW_TAG}"

VERSION="${NEW_TAG#v}"

if [[ ! "$VERSION" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]; then
    echo "error: '$NEW_TAG' does not look like a version tag (expected vX.Y.Z)" >&2
    exit 1
fi

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$REPO_ROOT"

# --- Preconditions -----------------------------------------------------------

if ! git rev-parse -q --verify "refs/tags/${PREV_TAG}^{commit}" >/dev/null; then
    echo "error: git tag '${PREV_TAG}' not found" >&2
    exit 1
fi

if ! git rev-parse -q --verify "refs/tags/${NEW_TAG}^{commit}" >/dev/null; then
    echo "error: git tag '${NEW_TAG}' not found" >&2
    echo "hint: create it after building, e.g. 'git tag ${NEW_TAG} && git push origin ${NEW_TAG}'" >&2
    exit 1
fi

# --- Build -------------------------------------------------------------------

BUILD_DIR="build"
EXE_NAME="desktop-pokedex.exe"

echo "==> Configuring (Release, tests OFF)..."
CONFIG_ARGS=(-B "$BUILD_DIR" -S . -DPOKEDEX_BUILD_TESTS=OFF)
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

echo "==> Building Release..."
cmake --build "$BUILD_DIR" --config Release --target desktop-pokedex

RELEASE_DIR="$BUILD_DIR/Release"
if [[ ! -f "$RELEASE_DIR/$EXE_NAME" ]]; then
    echo "error: $RELEASE_DIR/$EXE_NAME not found after build" >&2
    exit 1
fi

# --- Package -----------------------------------------------------------------

ZIP_NAME="desktop-pokedex-${NEW_TAG}-win64.zip"
ZIP_PATH="${REPO_ROOT}/${BUILD_DIR}/${ZIP_NAME}"

# Collect the app exe plus its runtime DLLs, excluding test binaries and the
# GoogleTest DLLs (gtest, gmock) which are not needed at runtime.
STAGING_DIR="$(mktemp -d "${TMPDIR:-/tmp}/pokedex-release.XXXXXX")"
trap 'rm -rf "$STAGING_DIR"' EXIT

cp "$RELEASE_DIR/$EXE_NAME" "$STAGING_DIR/"
shopt -s nullglob
for dll in "$RELEASE_DIR"/*.dll; do
    base="$(basename "$dll")"
    case "$base" in
        gtest*.dll|gmock*.dll) continue ;;
    esac
    cp "$dll" "$STAGING_DIR/"
done
shopt -u nullglob

echo "==> Creating ${ZIP_NAME}..."
rm -f "$ZIP_PATH"

# Git Bash on Windows usually has no 'zip'; fall back to PowerShell's
# Compress-Archive, which is always present on Windows 10+.
if command -v zip >/dev/null 2>&1; then
    (cd "$STAGING_DIR" && zip -q -r "$ZIP_PATH" .)
elif command -v powershell.exe >/dev/null 2>&1; then
    staging_win="$(cd "$STAGING_DIR" && pwd -W 2>/dev/null || cygpath -w "$STAGING_DIR")"
    zip_win="$(cygpath -w "$ZIP_PATH" 2>/dev/null || echo "$ZIP_PATH")"
    powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass \
        -Command "Compress-Archive -Path '${staging_win}\*' -DestinationPath '${zip_win}' -Force"
else
    echo "error: neither 'zip' nor 'powershell.exe' is available to create the archive" >&2
    exit 1
fi

# --- Release notes -----------------------------------------------------------

echo
echo "==> Release notes (${PREV_TAG}...${NEW_TAG}):"
echo

# Print the commit subjects for a given type prefix as markdown bullets,
# stripping the conventional-commit prefix (e.g. "feat(ui): ").
print_commits() {
    local type="$1"
    git log "${PREV_TAG}..${NEW_TAG}" --no-merges --reverse \
        --pretty=format:'%s' |
        grep -E "^${type}(\([^)]*\))?!?: " |
        sed -E "s/^${type}(\([^)]*\))?!?: //" |
        sed -E 's/^/- /' || true
}

FEAT_NOTES="$(print_commits feat)"
FIX_NOTES="$(print_commits fix)"

echo "## ${NEW_TAG}"
echo

if [[ -n "$FEAT_NOTES" ]]; then
    echo "### Features"
    echo
    echo "$FEAT_NOTES"
    echo
fi

if [[ -n "$FIX_NOTES" ]]; then
    echo "### Bug Fixes"
    echo
    echo "$FIX_NOTES"
    echo
fi

if [[ -z "$FEAT_NOTES" && -z "$FIX_NOTES" ]]; then
    echo "_No feature or fix commits found between ${PREV_TAG} and ${NEW_TAG}._"
    echo
fi

echo "Built artifact: ${ZIP_NAME}" >&2
