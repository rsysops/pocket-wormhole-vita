#!/usr/bin/env bash
# Runs a PC test in the image of tests/Dockerfile (built here the first time,
# then cached): the PC has no OpenGL ES or libpng headers, the image has them.
# Each tests/*/run.sh calls it on itself, so there's no need to call it by
# hand. The repository is mounted at /workspace; an argument naming a file
# outside it (a real ftl.dat) is mounted read-only beside it.
# Usage: tests/docker.sh tests/<name>/run.sh [args]
set -euo pipefail

cd "$(dirname "$0")/.."
REPO="$(pwd)"

IMAGE_TAG="pocketwormhole-tests"
docker build -q -t "$IMAGE_TAG" -f tests/Dockerfile . >/dev/null

MOUNTS=()
ARGS=()
n=0
for arg in "$@"; do
    if [[ -f "$arg" ]]; then
        full="$(cd "$(dirname "$arg")" && pwd)/$(basename "$arg")"
        case "$full" in
            "$REPO"/*) arg="/workspace/${full#"$REPO"/}" ;;
            *)
                n=$((n + 1))
                MOUNTS+=(-v "$full:/mnt/arg$n:ro")
                arg="/mnt/arg$n"
                ;;
        esac
    fi
    ARGS+=("$arg")
done

# SYS_PTRACE: AddressSanitizer's leak check needs it
exec docker run --rm --cap-add SYS_PTRACE -u "$(id -u):$(id -g)" -e HOME=/tmp -e IN_TEST_DOCKER=1 \
    -v "$REPO:/workspace" "${MOUNTS[@]}" -w /workspace "$IMAGE_TAG" "${ARGS[@]}"
