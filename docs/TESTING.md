# Testing on the Vita

What to check on a real Vita, by hand or by Claude with `vitactl` (the
`vita-testing` skill: buttons, touch, shots, and the files the app writes).
The app runs the engine's game (`MainGame`) as far as it is ported: for
now its main menu (`src/vita/main.cpp`, `VitaGameContainer`, `VitaInput`).
The tests grow with the engine.

The PC tests in `tests/` check the code that runs on a PC; see
[Not covered here](#not-covered-here).

## Contents

- [Last passes](#last-passes)
- [How to use it](#how-to-use-it)
- [Before you start](#before-you-start)
- [T: the main menu](#t-the-main-menu)
- [Normal, not failures](#normal-not-failures)
- [Which tests for which change](#which-tests-for-which-change)
- [Not covered here](#not-covered-here)

## Last passes

The last run each test passed in, filled in after each run (see
[How to use it](#how-to-use-it)). "—": no pass recorded yet.

| test | last pass | commit | build |
|---|---|---|---|
| T1 | 2026-12-21 | 166834c-dirty | app |
| T2 | 2026-12-21 | 166834c-dirty | app |
| T3 | 2026-12-21 | 166834c-dirty | app |
| T4 | 2026-12-21 | 166834c-dirty | app |

## How to use it

- After a change, run the tests [Which tests for which change](#which-tests-for-which-change)
  names; before a release, all of them.
- Each test says what to do and what passing looks like. Anything else is a
  failure, unless [Normal, not failures](#normal-not-failures) lists it.
- After a run, write each passed test's date, the short commit from the log's
  first line (with `-dirty` if it has it) and the build (`app`) in
  [Last passes](#last-passes).

## Before you start

- The app is installed (`ux0:app/PWHL00001/`): from `build/pocketwormhole.vpk`
  the first time (VitaShell, × on it in `ux0:downloads/`), then by copying
  `build/pocketwormhole.self` over `ux0:app/PWHL00001/eboot.bin`. The
  engine's resources (`resources/`: shaders, fonts, strings) come with the vpk:
  when they change, install the vpk again, or copy them into
  `ux0:app/PWHL00001/resources/` (as `unzip -l build/pocketwormhole.vpk`
  lists them).
- `ur0:data/libshacccg.suprx` is on the Vita: the shader compiler vitaGL
  needs, the one many ports ask for (System Shock's GPU renderer uses it
  too).
- For T2: `ftl.dat` from your copy of FTL (1.6 or later: Steam, GOG or
  Humble; about 280 MB) copied to `ux0:data/pocketwormhole/ftl.dat`. It is
  yours: no test copies over it or deletes it.
- The results: `ux0:data/pocketwormhole/log.txt`, written anew each run.
  Each line starts with the seconds since the app started.

## T: the main menu

### T1 start-up

1. Start Pocket Wormhole from LiveArea.
2. Pass: FTL's main menu, scaled to the screen (960×540, with a black row
   above and below): its picture, the "FTL" logo top right, and on the
   right the buttons, right-aligned: NEW GAME, TUTORIAL, STATS, OPTIONS,
   CREDITS, QUIT (CONTINUE first when there's a saved run). The log's first
   lines:

   ```
   [   0.3xx] Pocket Wormhole 00.01 (<commit>)
   [   0.3xx] libshacccg: found (ur0:data/libshacccg.suprx)
   [   0.3xx] platform: save folder ux0:data/pocketwormhole/ProjectWormhole
   [   0.3xx] platform: profile ux0:data/pocketwormhole/ProjectWormhole/save-profile.xml
   [   0.3xx] platform: mods ux0:data/pocketwormhole/ProjectWormhole/mods, ftl.dat path file ux0:data/pocketwormhole/ProjectWormhole/ftl-path.txt, XML cache ux0:data/pocketwormhole/ProjectWormhole/mod-xml-cache
   [   0.3xx] platform: touch UI yes, save transfer no, running FTL none
   [   0.4xx] std::filesystem: ftl.dat found, save folder found
   [   0.4xx] ftl.dat: ux0:data/pocketwormhole/ftl.dat, from ux0:data/pocketwormhole/ProjectWormhole/ftl-path.txt
   [   0.4xx] memory free: user 230400 KB, cdram 113664 KB, phycont 26624 KB
   [   1.8xx] vitaGL: ready in 13xx ms
   [   1.7xx] scaling: texture (1280x720, drawn at 0.75, linear)
   [   2.7xx] game: init in 97x ms
   [   2.7xx] state: main menu
   [   4.3xx] first frame (150x ms, shaders compiled)
   ```

   `<commit>` is the one the build was made from (`git log -1`). The
   `std::filesystem` line checks that it works on the Vita: `ftl.dat` is
   `found` when it's there (`missing` in T2's case without it). On the
   app's first start, the save folder is `missing`, and the next line is
   `ftl.dat: ux0:data/pocketwormhole/ftl.dat, now written in
   ux0:data/pocketwormhole/ProjectWormhole/ftl-path.txt`: the app creates
   the folder and that file.

### T2 the game's data

1. With `ftl.dat` in place, start the app: T1's menu. `game: init` opens
   `ftl.dat` and loads the menu's pictures from it.
2. Without it (rename it on the Vita to `ftl.dat.off`, asked first, and back
   afterwards, asked too): the datafile selection, on light grey, in
   Roboto (the engine's own font): "Select an FTL datafile", the
   explanation (it names
   `ux0:data/pocketwormhole/ProjectWormhole/ftl-path.txt`), a line, then
   "No auto-detected FTL installations". The log says `ftl.dat: missing
   (ux0:data/pocketwormhole/ftl.dat, and none in
   ux0:data/pocketwormhole/ProjectWormhole/ftl-path.txt)`, then
   `state: datafile select` (on 2026-12-21: `game: init in 565 ms`).
   No Quit there: close the app from LiveArea. Then rename `ftl.dat` back:
   `ftl-path.txt` is left as it was.
3. `game: init failed: <why>` means the game couldn't start (a broken
   `ftl.dat`, a picture missing from it): the app leaves after 5 s.
4. A black screen then the system's error (C2-12828-1, a core file in
   `ux0:data/`) is a crash: the log's last line says how far it got.

### T3 input

1. Hold a finger on NEW GAME (`touch` only taps: a press without a lift
   needs a `swipe` that ends there, or a shot during the touch): it lights
   up. TUTORIAL, STATS, OPTIONS and CREDITS never light up (they do nothing
   yet, as in the parent).
2. Tap NEW GAME: the log says `touch <x> <y>: game <gx> <gy>` (the
   screen's place, then the game's: x × 4/3, (y − 2) × 4/3), then
   `exception in input: Not ported yet: the hangar (SelectShipState)`. The
   menu stays. A tap on TUTORIAL logs only its `touch` line. On
   2026-12-21: NEW GAME at `touch 820 230: game 1093 304`, QUIT at
   `touch 868 462: game 1157 613`.
3. A shot: the menu is the right way up, even and a little soft (the
   game's 1280×720 drawn at 0.75, filtered). A black screen, or the logo's
   letters with dark inner edges, is a failure (see TODO.md, step 5).
4. Press ×, ○, □, △, then the D-pad's four arrows, L, R and SELECT: each is a log
   line, `press CROSS`, `press CIRCLE`... in the order pressed, once per
   press (○ is the game's ESCAPE, which the menu ignores).

### T4 quit

1. Tap QUIT.
2. Pass: back on LiveArea within a second, and the log ends with
   `game: exit` then `quit`.
3. Leave it running 20 s first: the log has an `fps` line every 10 s,
   near 60.

## Normal, not failures

- The log's times start at a few milliseconds, not 0: they count from the
  process's start.
- `fps` below 60 in the first line after a resume from the system's sleep.
- `vitaGL: ready in` about 1330 ms (2026-12-20; 4.7 s before vitaGL's pools
  were cached). Meanwhile the screen is black.
- vitaGL's splash screen (its logo, with its commit `#cd3791e`) between
  `vitaGL: ready` and `first frame`: about 1 s, while it fades out. It's in
  the SDK's vitaGL (see TODO.md).
- The first `fps` line lower than the rest (51 to 54): its 10 s count the
  splash's second, before the first frame.
- `first frame` about 1.5 s after `state:`: vitaGL's splash (1 s), and
  the colour shader programme, linked on the first draw (0.44 s, see
  TODO.md); the image one is linked by the menu's first picture, in
  `game: init` (970 ms, with `ftl.dat`'s index and the pictures).
- The first `fps` line about 51 (2026-12-21): its 10 s count the first
  frame's wait. The next ones: 59.9.
- `exception in input: Not ported yet: ...` after a tap on NEW GAME or
  CONTINUE: the hangar and the saves aren't ported yet. `(the last
  exception again, <n> times)` counts the same message repeated.
- The first `fps` line (51.5 on 2026-12-21) counts the first frame's wait:
  the next ones say 59.9.

## Which tests for which change

| change | tests |
|---|---|
| `src/engine/Datafile.*`, `third_party/pugixml/` | `tests/datafile/run.sh` (with `ftl.dat` too), then T2 |
| `src/engine/sys/PlatformSpecific.*`, `src/engine/game/SaveProfile.h` | `tests/platformspecific/run.sh`, then T1 |
| `src/engine/game/MainGame.*` | `tests/maingame/run.sh`, `tests/mainmenu/run.sh`, `tests/datafile/run.sh`, then T1 and T2 (without `ftl.dat` too) |
| `src/engine/game/MainMenuState.*`, `src/engine/sys/Game.h`, `GameContainer.h`, `Input.h`, `src/slick/InputListener.h`, `src/slick/util/` | `tests/mainmenu/run.sh`, then T1, T3 and T4 |
| `src/engine/sys/DatafileSelectState.*`, `FTLFinder.*`, `app/src/main/assets/resources/baked/` | `tests/mainmenu/run.sh`, then T2 without `ftl.dat` |
| `src/engine/math/`, `src/engine/Kotlin.h` | `tests/math/run.sh`, `tests/rendering/run.sh`, `tests/font/run.sh`, `tests/mainmenu/run.sh`, then T1 and T3 |
| `src/engine/Translator.*`, `Animations.*`, `AnimationSpec.h`, `JDOM.h`, `Utils.*`, `app/src/main/assets/resources/assets/lang/` | `tests/data/run.sh` (with `ftl.dat` too), then T2 without `ftl.dat` (its text is `Translator`'s) with the resources on the Vita. The game's own text and animations wait for the hangar |
| `src/engine/SILFontLoader.*`, `FontOverrideData.*`, `Utils.*`, `app/src/main/assets/resources/assets/font-data-override.xml` | `tests/font/run.sh`, then T2 without `ftl.dat` (Roboto) with the resources on the Vita. FTL's fonts wait for the hangar |
| `src/engine/rendering/`, `src/engine/math/Matrix3f.h`, `src/slick/`, `src/engine/sys/ResourceContext.*`, `XftlResources.*` | `tests/rendering/run.sh`, `tests/mainmenu/run.sh`, then T1 and T3 |
| `app/src/main/assets/resources/` (the shaders) | `tests/rendering/run.sh`, then T2 with the new resources on the Vita (see [Before you start](#before-you-start)) |
| `src/vita/VitaInput.*` | `tests/mainmenu/run.sh`, then T3 and T4 |
| `src/vita/` (the rest), `CMakeLists.txt`, `vita/` | T1 to T4 |
| `vita/sce_sys/` (pictures, LiveArea) | install the vpk again, and look at the bubble and the LiveArea: T1 |

## Not covered here

The PC tests, run with no Vita. Each runs in a Docker image with g++,
libpng and Mesa's OpenGL ES 3 (`tests/Dockerfile`), which `tests/docker.sh`
builds the first time (a minute, from Ubuntu's packages); each builds the
whole engine with AddressSanitizer and UBSan.

- `tests/datafile/run.sh [ftl.dat]`: the engine's `Datafile`.
  `VanillaDatafile` on small archives, good and broken; `Datafile` over an
  archive held in memory (lookups, `readString`, case-only duplicates,
  `parseXML` and its errors); `createWithDefaultPath`. Given a real `ftl.dat`, it reads every file in
  it and parses its XML (3219 files, 119 XML, about 80 ms to parse).
- `tests/maingame/run.sh`: the engine's `MainGame::findFtlDat`, in a folder
  of its own: `ftl-path.txt` missing (the placeholder), pointing to a file,
  to nothing, to a folder, with whitespace around the path (as Java's
  `String.strip()` removes it), unreadable, and the `XFTL_DATAFILE`
  override.
- `tests/mainmenu/run.sh`: the game's loop of states (`MainGame`), its
  main menu and its datafile selection, driven by the Vita's `VitaInput`
  as on the Vita. `VitaInput`'s events and their order (a tap, a small
  move, a drag, a touch before the last release, keys, a listener that
  switches the listeners); the menu on a small `ftl.dat` made here (its
  pictures and buttons where the parent puts them, a finger lighting
  START, START and CONTINUE not ported yet, TUTORIAL doing nothing, QUIT
  exiting); without `ftl.dat`, the datafile selection drawn in Roboto.
- `tests/platformspecific/run.sh`: the engine's `PlatformSpecific`.
  `VitaPlatform`'s paths on the Vita and after `setBaseDir`, and its
  settings (touch UI, no save transfer, no running FTL).
- `tests/math/run.sh`: the engine's points, against what the parent's
  Kotlin gives: `Kotlin.h`'s conversions (rounding, truncation, NaN,
  saturation, division by zero, `floorDiv`), `IPoint`'s arithmetic,
  equality and hashes across the point types (and in `unordered_set` and
  `unordered_map`), `Point`'s changes, the float points' `x`, `y` and
  identity equality, `Direction`'s lookups (`fromAngle` at the edges,
  `bestFit`, which gives `DOWN` for 0,0 as Kotlin does) and `Rectangle`.
- `tests/data/run.sh [ftl.dat]`: the engine's game data, on small files
  made here: Kotlin's number parsing (`parseInt`, `parseFloat` as Java's),
  `Utils.parsePosElem`; `Translator` (every English file, the other
  languages' files, the embedded strings, `\n`, missing keys, `GameText`);
  `Animations` (sheets, rows counted from the bottom, lengths capped at the
  sheet, zero-length animations, broken and unknown sheets, a sheet
  replaced by a later file, boost animations bound across files,
  `explosion_random`, `fireIndex`, `getSprite`, and each kind of broken
  file). Given a real `ftl.dat`, it loads its English text and its
  animations.
- `tests/font/run.sh`: the engine's fonts, on a small font file the test
  makes (`FONT` and its `TEX` texture): the header, the overrides (the
  parent's font-data-override.xml, and Utils.kt's attribute helpers),
  broken files (each `check`, cut files, no `?`), widths and kerning
  rounding, UTF-8 text walked as Kotlin's UTF-16 (é is one `?`, an emoji
  two), `wrapString`'s lines (the kept trailing space too), clones and
  their scale; then drawing on Mesa's OpenGL ES 3 with both shader
  dialects, checking pixels: plain, tinted, unknown characters, scale 2,
  centred, left-aligned, truncated (and the early return's late draw),
  paired with a background font, centred vertically.
- `tests/rendering/run.sh`: the engine's renderer. `PNGImageData` on each
  kind of PNG (RGBA, RGB, palette with transparency, grey, 16-bit,
  interlaced) and on broken files; `prepareTextureData` (premultiplied
  alpha, the padding); then drawing on Mesa's OpenGL ES 3, offscreen, with
  the shaders as GLSL ES 3.00 and again as 1.00 (the Vita's), checking the
  pixels: rectangles, lines, ovals, batching, transforms, images (1:1, with
  alpha, tinted, sub-images, sections, scaled with linear filtering, pie
  slices), `Datafile.readImage`, and freeing textures.
