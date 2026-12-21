#!/usr/bin/env bash
# Builds the engine's MainGame.findFtlDat (src/engine/game/MainGame.cpp) and
# checks it in a folder of its own: ftl-path.txt missing (the placeholder),
# pointing to a file, to nothing, to a folder, with whitespace around the
# path, unreadable, and the XFTL_DATAFILE override. Runs in Docker
# (tests/common.sh).
# Usage: tests/maingame/run.sh
set -euo pipefail
source "$(dirname "$0")/../common.sh"

build_test "$OUT/maingame_test" tests/maingame/maingame_test.cpp

# findFtlDat's messages go to stderr: keep them out of the way
if (unset XFTL_DATAFILE; "$OUT/maingame_test" "$OUT/work" 2>"$OUT/stderr.txt"); then
    echo "OK"
else
    cat "$OUT/stderr.txt"
    echo "FAILED"
    exit 1
fi
