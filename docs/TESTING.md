# Testing on the Vita

What to check on a real Vita, by hand or by Claude with `vitactl` (the
`vita-testing` skill: buttons, touch, shots, and the files the app writes).
For now the app is the test app of `src/vita/main.cpp`, which checks the
build and copy chain and the parts the engine will use. The engine's tests
come with the engine.

The PC tests in `tests/` check the code that runs on a PC; see
[Not covered here](#not-covered-here).

## Contents

- [Last passes](#last-passes)
- [How to use it](#how-to-use-it)
- [Before you start](#before-you-start)
- [T: the test app](#t-the-test-app)
- [Normal, not failures](#normal-not-failures)
- [Which tests for which change](#which-tests-for-which-change)
- [Not covered here](#not-covered-here)

## Last passes

The last run each test passed in, filled in after each run (see
[How to use it](#how-to-use-it)). "—": no pass recorded yet.

| test | last pass | commit | build |
|---|---|---|---|
| T1 | 2026-12-21 | d161dc7-dirty | app |
| T2 | 2026-12-21 | d161dc7-dirty | app |
| T3 | 2026-12-21 | 0ef37c1-dirty | app |
| T4 | 2026-12-21 | d161dc7-dirty | app |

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
  engine's resources (`resources/`, the shaders for now) come with the vpk:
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

## T: the test app

### T1 start-up

1. Start Pocket Wormhole from LiveArea.
2. Pass: FTL's main menu picture (T2), or one colour without `ftl.dat`,
   with a white square in the middle. The log's first lines:

   ```
   [   0.3xx] Pocket Wormhole 00.01 (<commit>)
   [   0.3xx] libshacccg: found (ur0:data/libshacccg.suprx)
   [   0.3xx] platform: save folder ux0:data/pocketwormhole/ProjectWormhole
   [   0.3xx] platform: profile ux0:data/pocketwormhole/ProjectWormhole/save-profile.xml
   [   0.3xx] platform: mods ux0:data/pocketwormhole/ProjectWormhole/mods, ftl.dat path file ux0:data/pocketwormhole/ProjectWormhole/ftl-path.txt, XML cache ux0:data/pocketwormhole/ProjectWormhole/mod-xml-cache
   [   0.3xx] platform: touch UI yes, save transfer no, running FTL none
   [   0.4xx] std::filesystem: ftl.dat found, save folder found
   [   0.4xx] ftl.dat: ux0:data/pocketwormhole/ftl.dat, from ux0:data/pocketwormhole/ProjectWormhole/ftl-path.txt
   ...
   [   2.4xx] memory free: user 231424 KB, cdram 113664 KB, phycont 26624 KB
   [   3.8xx] vitaGL: ready in 13xx ms
   [   4.6xx] image: img/main_menus/main_base2.png, 1280x720 (texture 2048x1024), loaded in 7xx ms
   [   5.1xx] font: fonts/HL1.font, line spacing 11, top 6, loaded in 5xx ms
   ...
   [   6.6xx] first frame (drawn in 14xx ms, shaders compiled)
   ```

   `<commit>` is the one the build was made from (`git log -1`). The
   `std::filesystem` line checks that it works on the Vita: `ftl.dat` is
   `found` when it's there (`missing` in T2's amber case). On the app's
   first start, the save folder is `missing`, and the next line is
   `ftl.dat: ux0:data/pocketwormhole/ftl.dat, now written in
   ux0:data/pocketwormhole/ProjectWormhole/ftl-path.txt`: the app creates
   the folder and that file (240 ms on 2026-12-20, 18 ms on later starts).

### T2 the game's data

1. With `ftl.dat` in place, start the app.
2. Pass: the screen shows the top-left 960×544 of FTL's main menu
   picture, drawn by the engine's renderer: the planet, the orange ships
   and the "F" of "FTL" on the right edge. The log says:

   ```
   ftl.dat: <N> files, indexed in <ms> ms
   ftl.dat: data/blueprints.xml parsed in <ms> ms: <FTL> with <E> elements
   ftl.dat: <X> XML files (<KB> KB): read in <ms> ms, parsed in <ms> ms
   ...
   image: img/main_menus/main_base2.png, 1280x720 (texture 2048x1024), loaded in <ms> ms
   font: fonts/HL1.font, line spacing 11, top 6, loaded in <ms> ms
   font: fonts/HL2.font, line spacing 12, top 7, loaded in <ms> ms
   font: fonts/JustinFont12Bold.font, line spacing 19, top 12, loaded in <ms> ms
   text: 5193 English strings in <ms> ms; continue is "Continue..."
   animations: 315 animations, 47 weapon animations in <ms> ms
   animation: explosion_big2, 9 frames of 64x64, 0.08 s each, img/effects/explosion_big2.png loaded in <ms> ms
   ```

   (`top` is font-data-override.xml's `lineTop`: another number means the
   overrides weren't read. On 2026-12-21: HL1 in 512 ms, as the first font
   makes the first image renderer, which links its shader programme; HL2
   in 11 ms, JustinFont12Bold in 24 ms; the text in 198 ms, the
   animations in 36 ms and the explosion's sheet in 23 ms. The numbers are
   the Steam copy's, build 4710954.) Top-left, on a dark box, in FTL's fonts:
   "POCKET WORMHOLE" large (HL2 at twice its size), "MISS RESIST -12" in
   white on dark red outlines (HL2 over HL1, as the game's damage text),
   the version line, and a paragraph wrapped on its words and centred, its
   last character a `?` (a ✓ the font lacks). Under the square, its place
   (`480, 272` at the start), which follows it. Under the box, a line of
   the game's own text in amber, from ftl.dat's English files: `Continue...
   / Intruders on board / JUMP / More System Power` (a `could not find:`
   there is a key missing). On the right, at the top, an explosion from
   ftl.dat's animations (64×64), playing in a loop.

   Press △: the whole picture, scaled to 960×540 and smooth (linear
   filtering): "FTL" whole at the top right, "© 2012 Subset Games" at the
   bottom, and a green line under it (the background, 4 rows). The log says
   `view: scaled`; △ again goes back, `view: 1:1`.

   With the Steam copy of FTL (build 4710954): N is 3219 (the same as
   `tests/datafile/run.sh` gives for that file on the PC), E is 142, and X
   is 119 (9566 KB). On 2026-12-20: indexed in 137 ms, `blueprints.xml` in
   22 ms, the XML read in 1288 ms and parsed in 530 ms; on 2026-12-21, the
   picture loaded in 700 ms. Note the times in the run's report: several
   times these is a failure.
3. Without it (rename it on the Vita to `ftl.dat.off`, asked first, and back
   afterwards, asked too): the screen is **amber** and the log says
   `ftl.dat: missing (ux0:data/pocketwormhole/ftl.dat, and none in
   ux0:data/pocketwormhole/ProjectWormhole/ftl-path.txt)`.
4. **Red** means the file is there but can't be read; the log says why.
5. A black screen then the system's error (C2-12828-1, a core file in
   `ux0:data/`) is a crash: the log's last line says how far it got. A
   `draw:` line instead means the renderer failed (a shader's error comes
   with its log), and the app left after 5 s.

### T3 input

1. Push the left stick each way: the square moves that way, and stops at
   the screen's edges (a shot at each edge).
2. Touch the front screen at a point (`touch 200 150`): the square jumps
   there, and the log says `touch 200 150`.
3. Press ×, ○, □, △, then the D-pad's four arrows, L and R: each is a log
   line, `press CROSS`, `press CIRCLE`, `press SQUARE`, `press TRIANGLE`,
   `press UP`... in the order pressed, once per press.

### T4 quit

1. Press START.
2. Pass: back on LiveArea within a second, and the log ends with
   `press START` then `quit`.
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
- With `vitactl stick`, the square drifts a little on the other axis: about
  45 px down while pushed right for 1.5 s, 26 px left while pushed down for
  1 s. The Vita's own left stick rests at about 121,136 (`vitactl status`),
  and the round dead zone lets that through once the stick is pushed.
- The `fps` lines after the first: 59.9 (2026-12-20), with the picture
  1:1 or scaled too (2026-12-21).
- `first frame` about 1.4 s after the fonts (2026-12-21): vitaGL's splash
  (1 s), and the colour shader programme, linked on the first draw
  (0.44 s, see TODO.md); the image one is linked by the first font. Before
  the fonts (or without `ftl.dat`), both are linked on the first draw:
  1.9 s.
- The first `fps` line (51.5 on 2026-12-21) counts the first frame's wait:
  the next ones say 59.9.

## Which tests for which change

| change | tests |
|---|---|
| `src/engine/Datafile.*`, `third_party/pugixml/` | `tests/datafile/run.sh` (with `ftl.dat` too), then T2 |
| `src/engine/sys/PlatformSpecific.*`, `src/engine/game/SaveProfile.h` | `tests/platformspecific/run.sh`, then T1 |
| `src/engine/game/MainGame.*` | `tests/maingame/run.sh`, `tests/datafile/run.sh`, then T1 and T2 (the amber case too) |
| `src/engine/math/`, `src/engine/Kotlin.h` | `tests/math/run.sh`, `tests/rendering/run.sh`, `tests/font/run.sh`, then T2 (both views) |
| `src/engine/Translator.*`, `Animations.*`, `AnimationSpec.h`, `JDOM.h`, `Utils.*`, `app/src/main/assets/resources/assets/lang/` | `tests/data/run.sh` (with `ftl.dat` too), then T2 (the text and the explosion) with the resources on the Vita |
| `src/engine/SILFontLoader.*`, `FontOverrideData.*`, `Utils.*`, `app/src/main/assets/resources/assets/font-data-override.xml` | `tests/font/run.sh`, then T2 (the text) with the resources on the Vita |
| `src/engine/rendering/`, `src/engine/math/Matrix3f.h`, `src/slick/`, `src/engine/sys/ResourceContext.*`, `XftlResources.*` | `tests/rendering/run.sh`, then T2 (both views) and T3 |
| `app/src/main/assets/resources/` (the shaders) | `tests/rendering/run.sh`, then T2 with the new resources on the Vita (see [Before you start](#before-you-start)) |
| `src/vita/main.cpp`, `CMakeLists.txt`, `vita/` | T1 to T4 |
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
