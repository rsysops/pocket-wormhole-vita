#!/usr/bin/env bash
# Builds the engine's fonts (src/engine/SILFontLoader.cpp,
# FontOverrideData.cpp, Utils.cpp) and checks them on a small font file
# made here: reading it and its errors, font-data-override.xml, the widths
# and line wrapping (UTF-8 text as Kotlin's UTF-16 Chars), then drawing on
# OpenGL ES 3 (Mesa's software renderer, offscreen), with the shaders as
# GLSL ES 3.00 and 1.00. Runs in Docker (tests/common.sh).
# Usage: tests/font/run.sh
set -euo pipefail
source "$(dirname "$0")/../common.sh"

build_test "$OUT/font_test" tests/font/font_test.cpp

if EGL_PLATFORM=surfaceless "$OUT/font_test" app/src/main/assets/resources; then
    echo "OK"
else
    echo "FAILED"
    exit 1
fi
