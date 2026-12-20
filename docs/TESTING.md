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
| T1 | 2026-12-20 | ca25451-dirty | app |
| T2 | 2026-12-20 | ca25451-dirty | app |
| T3 | 2026-12-20 | a177a60 | app |
| T4 | 2026-12-20 | a177a60 | app |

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
  `build/pocketwormhole.self` over `ux0:app/PWHL00001/eboot.bin`.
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
2. Pass: the screen fills with one colour, with a white square in the
   middle. The log's first lines:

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
   [   4.9xx] first frame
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
2. Pass: the screen is **green**, and the log says:

   ```
   ftl.dat: <N> files, indexed in <ms> ms
   ftl.dat: data/blueprints.xml parsed in <ms> ms: <FTL> with <E> elements
   ftl.dat: <X> XML files (<KB> KB): read in <ms> ms, parsed in <ms> ms
   ```

   With the Steam copy of FTL (build 4710954): N is 3219 (the same as
   `tests/datafile/run.sh` gives for that file on the PC), E is 142, and X
   is 119 (9566 KB). On 2026-12-20: indexed in 137 ms, `blueprints.xml` in
   22 ms, the XML read in 1288 ms and parsed in 530 ms. Note the times in the
   run's report: several times these is a failure.
3. Without it (rename it on the Vita to `ftl.dat.off`, asked first, and back
   afterwards, asked too): the screen is **amber** and the log says
   `ftl.dat: missing (ux0:data/pocketwormhole/ftl.dat, and none in
   ux0:data/pocketwormhole/ProjectWormhole/ftl-path.txt)`.
4. **Red** means the file is there but can't be read; the log says why.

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
- The `fps` lines after the first: 59.9 (2026-12-20).

## Which tests for which change

| change | tests |
|---|---|
| `src/engine/Datafile.*`, `third_party/pugixml/` | `tests/datafile/run.sh` (with `ftl.dat` too), then T2 |
| `src/engine/sys/PlatformSpecific.*`, `src/engine/game/SaveProfile.h` | `tests/platformspecific/run.sh`, then T1 |
| `src/engine/game/MainGame.*` | `tests/maingame/run.sh`, `tests/datafile/run.sh`, then T1 and T2 (the amber case too) |
| `src/vita/main.cpp`, `CMakeLists.txt`, `vita/` | T1 to T4 |
| `vita/sce_sys/` (pictures, LiveArea) | install the vpk again, and look at the bubble and the LiveArea: T1 |

## Not covered here

The PC tests, run with no Vita:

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
