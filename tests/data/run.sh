#!/usr/bin/env bash
# Builds the engine's game data (src/engine/Translator.cpp, Animations.cpp)
# and checks it on small files made here: the language files and their
# lookups, GameText, the animation sheets, animations and weapon
# animations, and their errors. Given a real ftl.dat, it also loads its
# English text and its animations. Runs in Docker (tests/common.sh).
# Usage: tests/data/run.sh [ftl.dat]
set -euo pipefail
source "$(dirname "$0")/../common.sh"

build_test "$OUT/data_test" tests/data/data_test.cpp

if "$OUT/data_test" app/src/main/assets/resources "$@"; then
    echo "OK"
else
    echo "FAILED"
    exit 1
fi
