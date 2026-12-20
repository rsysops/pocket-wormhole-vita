#!/usr/bin/env bash
# Builds the ftl.dat reader (src/ftldat) with the PC's g++ and checks it on
# small archives, good and broken; with a real ftl.dat, also reads every file
# of it.
# Usage: tests/ftldat/run.sh [path/to/ftl.dat]
set -euo pipefail

cd "$(dirname "$0")/../.."

OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT

g++ -std=c++17 -O2 -g -Wall -Wextra -Werror -fsanitize=address,undefined -Isrc \
    tests/ftldat/ftldat_test.cpp src/ftldat/ftldat.cpp -o "$OUT/ftldat_test"

if "$OUT/ftldat_test" "$OUT" "$@"; then
    echo "OK"
else
    echo "FAILED"
    exit 1
fi
