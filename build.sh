#!/usr/bin/env bash
# Builds build/pocketwormhole.vpk (and build/pocketwormhole.self, to copy over
# an installed app's eboot.bin) in the vitasdk Docker image of vita/Dockerfile.
#   ./build.sh         incremental build
#   ./build.sh clean   starts the build folder afresh
set -euo pipefail

cd "$(dirname "$0")"

IMAGE_TAG="pocketwormhole-vita-vitasdk"
BUILD_DIR="build"
VPK_NAME="pocketwormhole"

CLEAN=0
if [[ "${1:-}" == "clean" ]]; then
    CLEAN=1
    shift
fi

# anything else (a misspelling) would otherwise build without a word
if [[ $# -gt 0 ]]; then
    echo "usage: ./build.sh [clean]" >&2
    exit 1
fi

if [[ $CLEAN -eq 1 ]]; then
    rm -rf "$BUILD_DIR"
fi

docker build -q -t "$IMAGE_TAG" -f vita/Dockerfile . >/dev/null

docker run --rm \
    -v "$PWD:/workspace" \
    -w /workspace \
    --user "$(id -u):0" \
    -e BUILD_DIR="$BUILD_DIR" \
    "$IMAGE_TAG" \
    bash -c '
        set -euo pipefail
        # git refuses a repository owned by another user (the container runs
        # as this user, but with no passwd entry): the version needs it
        export HOME=/tmp
        git config --global --add safe.directory /workspace
        cmake -S . -B "$BUILD_DIR" \
            -DCMAKE_TOOLCHAIN_FILE=$VITASDK/share/vita.toolchain.cmake \
            -DCMAKE_BUILD_TYPE=None >/dev/null
        make -C "$BUILD_DIR" -j"$(nproc)" --no-print-directory
    '

echo "Build complete: $BUILD_DIR/$VPK_NAME.vpk"
