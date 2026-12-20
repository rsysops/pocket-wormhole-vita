#!/usr/bin/env bash
# Builds the engine's MainGame.findFtlDat (src/engine/game/MainGame.cpp) with
# the PC's g++ and checks it in a folder of its own: ftl-path.txt missing (the
# placeholder), pointing to a file, to nothing, to a folder, with whitespace
# around the path, unreadable, and the XFTL_DATAFILE override.
# Usage: tests/maingame/run.sh
set -euo pipefail

cd "$(dirname "$0")/../.."

OUT="$(mktemp -d)"
trap 'chmod -R u+rwx "$OUT"; rm -rf "$OUT"' EXIT

g++ -std=c++17 -O2 -g -Wall -Wextra -Werror -fsanitize=address,undefined -Isrc \
    tests/maingame/maingame_test.cpp src/engine/game/MainGame.cpp src/engine/sys/PlatformSpecific.cpp \
    -o "$OUT/maingame_test"

# findFtlDat's messages go to stderr: keep them out of the way
if (unset XFTL_DATAFILE; "$OUT/maingame_test" "$OUT/work" 2>"$OUT/stderr.txt"); then
    echo "OK"
else
    cat "$OUT/stderr.txt"
    echo "FAILED"
    exit 1
fi
