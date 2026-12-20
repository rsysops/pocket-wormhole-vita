# Porting the parent project's engine to C++

This repository is a fork of [Pocket Wormhole](https://github.com/adamkulik/pocket-wormhole),
the Android port of [Project Wormhole](https://gitlab.com/znixian/xftl) (xftl).
The Vita has no Java runtime, so the engine is rewritten in C++ under `src/`.
The parent's Kotlin/Java tree stays in the repository, untouched, as the
reference for the port. Its updates therefore keep coming in by a plain
merge, and what they change in the engine is ported by hand.

## Contents

- [The rules](#the-rules)
- [Bringing in the parent's updates](#bringing-in-the-parents-updates)
- [What is never ported](#what-is-never-ported)
- [The map](#the-map)

## The rules

- **Nothing the parent owns is edited here:** not `app/`, not the Gradle
  files, not `LICENSE` or `NOTICE.md`. A merge from the parent then never
  conflicts. The one exception is the "PS Vita port" section at the top of
  `README.md`; the parent's text below it stays as it is.
- **A C++ file says what it ports** in its first comment: the Kotlin/Java
  file and classes, as `src/engine/Datafile.h` does, and what of it isn't
  ported yet. Then it gets a row in [the map](#the-map).
- **The port follows the parent's structure:** a Kotlin file becomes one
  C++ file (`.h` + `.cpp`), in the same folder under `src/engine/` (for
  `xyz/znix/xftl/`). The names stay the parent's, in the same case. A fix
  in the parent is then easy to find in the C++ code, and easy to port.
- **How Kotlin becomes C++** (the conventions so far):
  - the package `xyz.znix.xftl` is the namespace `xftl` (a sub-package, a
    namespace inside it), and files are included as `"engine/Datafile.h"`;
  - what Kotlin throws (`check()`, `error()`, `IllegalArgumentException`)
    is thrown as a C++ exception: `std::invalid_argument` for Kotlin's
    `IllegalArgumentException`, a class of the file's own otherwise
    (`DatafileException`). The port then reads like the Kotlin;
  - `ByteArray` is `std::vector<uint8_t>`, `String` a UTF-8 `std::string`,
    a nullable object a pointer (`getOrNull`, `saveTransfer`), a nullable
    value a `std::optional` (`findRunningInstanceDat`);
  - `java.nio.file.Path` is `std::filesystem::path` (it works on the Vita,
    with `ux0:` paths);
  - a Kotlin property is a getter of the same name (`saveGamePath()`); an
    interface, an abstract class; an `object`, a class with one static
    instance (`VitaPlatform::instance()`), and a companion object's members
    are static (`PlatformSpecific::INSTANCE()`);
  - a lambda parameter is a `std::function`;
  - JDOM's `Document` and `Element` are pugixml's `xml_document` and
    `xml_node` (`third_party/pugixml/`);
  - an `InputStream` over bytes already read isn't ported: callers take the
    bytes (`Datafile.read`).
- **`UPSTREAM_PORTED`** holds the last parent commit the C++ code has
  caught up with: everything up to it is ported, or listed in
  [docs/TODO.md](TODO.md).

## Bringing in the parent's updates

The parent is the `upstream` remote. Pushing to it is turned off:

```bash
git remote add upstream https://github.com/adamkulik/pocket-wormhole.git
git remote set-url --push upstream no-push
```

`main` stays a copy of the parent's `main` (GitHub's "Sync fork" button, or
`git merge --ff-only upstream/main` on it); the Vita work is on `dev`.

1. **See what's new:** `tools/upstream-status.sh` fetches the parent and
   lists its commits since `UPSTREAM_PORTED`, each with its files.
   `tools/upstream-status.sh --files` lists each changed file once, with
   its C++ counterpart from the map ("not ported yet" if it has none,
   "Android only" for the files never ported).
2. **Merge it** on `dev`: `git merge upstream/main`. Since nothing the parent
   owns is edited here, it merges without conflicts.
3. **Port the changes** to the C++ counterparts: read each commit's diff
   (`git show <commit> -- app/`), make the same change in C++, and run the
   tests it touches (the PC tests, and [TESTING.md](TESTING.md)'s "Which tests
   for which change"). A change to a file that isn't ported yet needs
   nothing: the port reads the newer Kotlin when it gets there.
4. **Move the marker:** write the last ported commit's full hash in
   `UPSTREAM_PORTED`, in the same commit as the port's last change.
   `tools/upstream-status.sh` then says "Up to date".

A change that can't be ported yet (it needs code the port doesn't have)
goes in [TODO.md](TODO.md) with its commit, and the marker can still move.

## What is never ported

The Android layer, which the Vita replaces with its own
([ARCHITECTURE.md](ARCHITECTURE.md)):

| Parent | What it is | On the Vita |
|---|---|---|
| `app/src/main/java/com/pocketwormhole/android/` | the activity, the GL view, touch input, the crash catcher, the log tee | `src/vita/` |
| `app/src/main/java/org/lwjgl/` | LWJGL's GL, AL and GLFW calls on Android's GLES 3 and AudioTrack | vitaGL, SceAudio, SceCtrl/SceTouch directly |
| `app/src/main/res/`, `app/libs/`, `app/build.gradle.kts`, the Gradle files | the Android build | `CMakeLists.txt`, `vita/` |

`tools/upstream-status.sh` labels these "Android only". A change to them can
still matter: a fix in `AndroidInput.kt` (how a tap becomes a click) may
need the same in the Vita's input. Read the commit before skipping it.

What *is* ported besides the engine (`xyz/znix/xftl/`):

- `org/newdawn/slick/`: the few Slick2D classes the engine uses (geometry,
  the image decoders' interfaces), as part of the engine's rendering;
- `net/vhati/`: Slipstream's mod patching, only when mods come (late);
- `app/src/main/assets/resources/`: xftl's own data (the four GLSL shaders,
  UI layouts, fonts, language files). It goes into the vpk; the shaders are
  rewritten for vitaGL.

## The map

One row per ported file. The parent's path comes first, in backquotes, and
`tools/upstream-status.sh --files` reads that column.

| Parent | C++ | Ported | Notes |
|---|---|---|---|
| `app/src/main/java/xyz/znix/xftl/Datafile.kt` | `src/engine/Datafile.h`, `.cpp` | all but mods, `readImage`, `open` | reads with `read()`, not `fread()` (see the file); without mods, the vanilla files |
| `app/src/main/java/xyz/znix/xftl/FTLFile.kt` | `src/engine/FTLFile.h` | all | |
| `app/src/main/java/xyz/znix/xftl/game/MainGame.java` | `src/engine/game/MainGame.h`, `.cpp` | `findFtlDat` only | without the Java system property `xftl.datafile-path` (the `XFTL_DATAFILE` variable stays). The Vita's side of `MainActivity` (ftl-path.txt pointed at `ux0:data/pocketwormhole/ftl.dat`) is in `src/vita/main.cpp` |
| `app/src/main/java/xyz/znix/xftl/game/SaveProfile.kt` | `src/engine/game/SaveProfile.h` | `PROFILE_NAME` only | |
| `app/src/main/java/xyz/znix/xftl/sys/PlatformSpecific.kt` | `src/engine/sys/PlatformSpecific.h`, `.cpp` | all | `AndroidPlatform` becomes `VitaPlatform`: base folder `ux0:data/pocketwormhole`, touch UI, no `saveTransfer` (the save folder is reachable as it is) |
