# Architecture

## Overview

Pocket Wormhole for the Vita is a C++ port of [Pocket Wormhole](https://github.com/adamkulik/pocket-wormhole),
the Android port of [Project Wormhole](https://gitlab.com/znixian/xftl)
(xftl), the clean-room reimplementation of the engine of *FTL: Faster Than
Light*. Like the Android app, it plays the player's own `ftl.dat`, read from
`ux0:data/pocketwormhole/`. No FTL asset is in this repository.

The parent is Kotlin and Java, and the Vita has no Java runtime: the engine
is rewritten in C++, file by file, following the parent's structure, which
stays in the repository as the reference. How the parent's updates are
followed: [PORTING.md](PORTING.md).

## Repository layout

| Path | Purpose |
|---|---|
| `app/` | **The parent's Android app, never edited here**: the reference for the port (`app/src/main/java/xyz/znix/xftl/` is the engine) |
| `CMakeLists.txt` | the Vita build |
| `build.sh` | the Vita build's entry point (Docker): `./build.sh [clean]` |
| `vita/` | Vita packaging: `Dockerfile`, `vita.cmake` (title ID `PWHL00001`), `sce_sys/` (icon, LiveArea) and `make-sce-sys.py`, which draws them |
| `src/vita/` | the Vita's entry point and platform code. For now: the test app |
| `src/engine/` | the engine's C++ port, laid out like `xyz/znix/xftl/`, portable C++. So far: `Datafile` (`ftl.dat` and its files, XML included), `FTLFile`, `sys/PlatformSpecific` (the Vita's paths: `VitaPlatform`), and `game/MainGame`'s `findFtlDat` |
| `third_party/` | libraries kept in the repository, as they come: `pugixml/` (XML, MIT licence); see its `README.md` |
| `tests/` | PC tests, built with the PC's g++: `datafile/` |
| `tools/` | `upstream-status.sh`: what the parent changed since `UPSTREAM_PORTED` |
| `docs/` | this file, [PORTING.md](PORTING.md), [TESTING.md](TESTING.md), [TODO.md](TODO.md) |
| `UPSTREAM_PORTED` | the last parent commit the C++ code has caught up with |
| `build/` | the build's output (git-ignored) |

## The parent's layers, and the Vita's

The engine draws, plays sound and reads input through LWJGL's calls; the
Android app answers them with small shims (`org.lwjgl.*`). The Vita port
answers the same needs directly:

| Need | Android (parent) | Vita (planned) |
|---|---|---|
| Drawing | OpenGL 3.0 core calls → `GLES30`, four GLSL shaders (`app/src/main/assets/resources/shaders/`), each frame drawn into an offscreen framebuffer | vitaGL (GLES 2-like, with framebuffers), the four shaders rewritten for it; the 960×544 screen against FTL's 1280×720 layout, scaled |
| Sound | `SoftAL`: a software OpenAL mixing into an `AudioTrack` | the same mixer in C++ on a `sceAudioOut` thread, Ogg decoded with libvorbis (in the SDK) |
| Input | `AndroidInput`: touch → mouse, long-press → right click | the front touch screen the same way, plus the buttons and sticks (a cursor, shortcuts) |
| Files | the app's private storage | `ux0:data/pocketwormhole/` (`ftl.dat`, and the saves in `ProjectWormhole/`, the same names) |
| XML | JDOM over Android's SAX parser | pugixml 1.16 (`third_party/pugixml/`): FTL's 119 XML files (9.3 MB) parse in 0.53 s on the Vita, 0.08 s on the PC |
| Images | `PNGDecoder` | libpng (in the SDK) |

## The test app

`src/vita/main.cpp`, until the engine replaces it: it logs to
`ux0:data/pocketwormhole/log.txt`, checks `ur0:data/libshacccg.suprx`, logs the platform's paths, finds
`ftl.dat` as the engine does (`ftl-path.txt`, which it points at
`ux0:data/pocketwormhole/ftl.dat` on the first start, as the Android app's
`MainActivity` does once the user picks the file), opens it with the
engine's `Datafile` and parses all its XML (timed), and draws with vitaGL a colour for the data's state and a square
that the stick and the touch screen move. What it should show:
[TESTING.md](TESTING.md), T1 to T4.
