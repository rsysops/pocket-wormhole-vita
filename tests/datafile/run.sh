#!/usr/bin/env bash
# Builds the engine's Datafile (src/engine/Datafile.cpp) with the PC's g++ and
# checks it: VanillaDatafile on small archives, good and broken, and Datafile
# (lookups, text, XML) over an archive held in memory, and
# VanillaDatafile.createWithDefaultPath. With a real ftl.dat,
# it also reads every file of it and parses its XML.
# Usage: tests/datafile/run.sh [path/to/ftl.dat]
set -euo pipefail

cd "$(dirname "$0")/../.."

OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT

g++ -std=c++17 -O2 -g -Wall -Wextra -Werror -fsanitize=address,undefined -Isrc -Ithird_party/pugixml \
    tests/datafile/datafile_test.cpp src/engine/Datafile.cpp src/engine/game/MainGame.cpp \
    src/engine/sys/PlatformSpecific.cpp third_party/pugixml/pugixml.cpp \
    -o "$OUT/datafile_test"

if "$OUT/datafile_test" "$OUT" "$@"; then
    echo "OK"
else
    echo "FAILED"
    exit 1
fi
