#!/usr/bin/env bash
# Builds the game's loop of states (src/engine/game/MainGame.cpp), its main
# menu (MainMenuState) and its datafile selection (sys/DatafileSelectState)
# with the Vita's touch input (src/vita/VitaInput.cpp), and checks them:
# VitaInput's events and their order (tap, drag, a state switch while they
# are sent, keys), then the menu on a small ftl.dat made here (its pictures,
# a finger lighting a button, Start and Continue not ported yet, Quit), and
# the datafile selection without ftl.dat. Runs in Docker (tests/common.sh).
# Usage: tests/mainmenu/run.sh
set -euo pipefail
source "$(dirname "$0")/../common.sh"

build_test "$OUT/mainmenu_test" tests/mainmenu/mainmenu_test.cpp src/vita/VitaInput.cpp

# The engine's messages (the datafile selection's scan) go to stdout and
# stderr: keep them out of the way
if EGL_PLATFORM=surfaceless "$OUT/mainmenu_test" app/src/main/assets/resources >"$OUT/out.txt" 2>&1; then
    echo "OK"
else
    grep -v "^Scanning\|^Warning" "$OUT/out.txt" || true
    echo "FAILED"
    exit 1
fi
