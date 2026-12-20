#!/usr/bin/env bash
# Builds the engine's PlatformSpecific (src/engine/sys/PlatformSpecific.cpp)
# with the PC's g++ and checks it: VitaPlatform's paths on the Vita and after
# setBaseDir, and its settings (touch UI, no save transfer, no running FTL).
# Usage: tests/platformspecific/run.sh
set -euo pipefail

cd "$(dirname "$0")/../.."

OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT

g++ -std=c++17 -O2 -g -Wall -Wextra -Werror -fsanitize=address,undefined -Isrc \
    tests/platformspecific/platformspecific_test.cpp src/engine/sys/PlatformSpecific.cpp \
    -o "$OUT/platformspecific_test"

if "$OUT/platformspecific_test"; then
    echo "OK"
else
    echo "FAILED"
    exit 1
fi
