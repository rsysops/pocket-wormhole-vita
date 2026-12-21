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
  - a lambda parameter is a `std::function` (or a template, where Kotlin
    inlines it: `Graphics.drawBatched`);
  - an object several others share (a `Texture`, under many `Image`s) is a
    `std::shared_ptr`; a small class of values (`Colour`) is a C++ value,
    copied, and code that relies on sharing a mutable one must say so;
  - `AutoCloseable.close()` stays a `close()`, not run by the destructor:
    GL objects may outlive the GL context;
  - a name that is a C++ keyword gets a longer one (`register` is
    `registerResource`);
  - the parent's copy of Slick (`org.newdawn.slick`) is the namespace
    `slick` in `src/slick/`, and its Java classes keep their getters'
    names (`getWidth()`);
  - JDOM's `Document` and `Element` are pugixml's `xml_document` and
    `xml_node` (`third_party/pugixml/`);
  - an `InputStream` over bytes already read isn't ported: callers take the
    bytes (`Datafile.read`);
  - where Kotlin and C++ differ on numbers, `src/engine/Kotlin.h` does it
    Kotlin's way: `kt::toInt` (`Float.toInt()`: toward zero, NaN is 0,
    saturating), `kt::roundToInt`, `kt::divide` (by zero throws
    `std::domain_error`, Kotlin's `ArithmeticException`), `kt::floorDiv`,
    `kt::PI`, `kt::min` (`kotlin.math.min` on floats: NaN and -0 as
    Java's), `kt::toIntOrNull`, `kt::parseInt` and `kt::parseFloat`
    (`String.toInt()`, `toFloat()`: `std::invalid_argument` for Java's
    `NumberFormatException`), `kt::trim` (Java's `String.trim()`);
  - JDOM's `Element` methods are `src/engine/JDOM.h`'s, on pugixml's nodes
    (`jdom::getChildren`, `getTextTrim`, `getChildTextTrim`,
    `getAttributeValue` giving an `std::optional`...); where Kotlin uses
    a missing element or attribute anyway (a `NullPointerException`),
    `jdom::require` throws `std::runtime_error`;
  - a `String` stays a UTF-8 `std::string`, but code that walks its `Char`s
    (`for (ch in text)`) walks `kt::utf16(text)`, Kotlin's UTF-16 units
    (`kt::Char`): a character past U+FFFF is two of them, as in Kotlin;
  - Kotlin's `check()` throws a class of the file's own (`SILFontException`),
    and so do the reads past the end of its bytes (`EOFException`);
  - the points (`src/engine/math/IPoint.h` says it all): `x` and `y` are
    fields, so `p.x += 2` stays as it is; an `IPoint` parameter is a
    `const IPoint &`, an `IPoint` result a `ConstPoint` by value, and a
    stored `IPoint` a `ConstPoint` copy unless the Kotlin code needs to see
    the point change; `==` calls the left side's `equals()`, as Kotlin;
    `const` (a keyword) is `constPoint()`; an `FPoint`'s floats are read
    with `xf()`, `yf()` and set with `MutFPoint`'s `setXf()`, `setYf()`
    (Kotlin's `p.xf += d` is `p.setXf(p.xf() + d)`); a Kotlin `enum`
    (`Direction`) is a class of static objects, compared by address, and a
    nullable one a pointer (`Direction::fromPoint`).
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
| `app/src/main/java/com/pocketwormhole/android/` | the activity, the GL view, touch input, the crash catcher, the log tee | `src/vita/`: `main.cpp` (the activity), `VitaGameContainer` (`AndroidGameContainer`), `VitaInput` (`AndroidInput`), `Log` |
| `app/src/main/java/org/lwjgl/` | LWJGL's GL, AL and GLFW calls on Android's GLES 3 and AudioTrack | vitaGL, SceAudio, SceCtrl/SceTouch directly |
| `app/src/main/res/`, `app/libs/`, `app/build.gradle.kts`, the Gradle files | the Android build | `CMakeLists.txt`, `vita/` |

`tools/upstream-status.sh` labels these "Android only". A change to them can
still matter: a fix in `AndroidInput.kt` (how a tap becomes a click) may
need the same in the Vita's input. Read the commit before skipping it.

What *is* ported besides the engine (`xyz/znix/xftl/`):

- `org/newdawn/slick/`: the few Slick2D classes the engine uses (geometry,
  the image decoders' interfaces), in `src/slick/`;
- `net/vhati/`: Slipstream's mod patching, only when mods come (late);
- `app/src/main/assets/resources/`: xftl's own data (the four GLSL shaders,
  UI layouts, fonts, language files). It goes into the vpk as it is
  (`vita/vita.cmake`: the files the port uses so far), and `ShaderProgramme`
  converts the shaders when it loads them.

## The map

One row per ported file. The parent's path comes first, in backquotes, and
`tools/upstream-status.sh --files` reads that column.

| Parent | C++ | Ported | Notes |
|---|---|---|---|
| `app/src/main/java/xyz/znix/xftl/AnimationSpec.kt` | `src/engine/AnimationSpec.h` | all but `startSingle`, `startLooping`, `spriteAt(game, i)` | those need `InGameState` and `FTLAnimation` |
| `app/src/main/java/xyz/znix/xftl/Animations.kt` | `src/engine/Animations.h`, `.cpp` | all but `WeaponAnimationSpec.spriteAt(game, i)`, `getChargedImage` | those need `InGameState`; the specs are `shared_ptr`s; `SpriteSheetSpec` is outside `Animations` (and `Animations::SpriteSheetSpec` names it) |
| `app/src/main/java/xyz/znix/xftl/Datafile.kt` | `src/engine/Datafile.h`, `.cpp` | all but mods, `open` | reads with `read()`, not `fread()` (see the file); without mods, the vanilla files |
| `app/src/main/java/xyz/znix/xftl/FTLFile.kt` | `src/engine/FTLFile.h` | all | |
| `app/src/main/java/xyz/znix/xftl/FontOverrideData.kt` | `src/engine/FontOverrideData.h`, `.cpp` | all | `fonts()` loads the file when first called |
| `app/src/main/java/xyz/znix/xftl/SILFontLoader.kt` | `src/engine/SILFontLoader.h`, `.cpp` | all | UTF-8 text, walked as UTF-16 `Char`s; the properties are getters (`lineSpacing()`); a pixel buffer smaller than its texture throws (Kotlin would read past it) |
| `app/src/main/java/xyz/znix/xftl/Translator.kt` | `src/engine/Translator.h`, `.cpp` | all | a `<text>` without a name is left out (Kotlin keeps it under `null`, which no lookup reaches) |
| `app/src/main/java/xyz/znix/xftl/Utils.kt` | `src/engine/Utils.h`, `.cpp` | `requireAttributeValue`, `requireAttributeValueInt`, `Utils.parsePosElem`, `replaceArg` | on pugixml's nodes |
| `app/src/main/java/xyz/znix/xftl/game/MainGame.java` | `src/engine/game/MainGame.h`, `.cpp` | the loop of states, `GameState`, `CommandLineArgs`, the main menu and datafile selection, `hasRunSave`, `exitGame`, `findFtlDat` | not yet: the profile, the game's content, the hangar, runs and their saves (`switchToShipSelect`, `continueSavedRun` throw `std::logic_error` "Not ported yet"), the letterbox buttons. A state replaced inside its own method is kept until the next update. Without the Java system property `xftl.datafile-path` (the `XFTL_DATAFILE` variable stays). The Vita's side of `MainActivity` (ftl-path.txt pointed at `ux0:data/pocketwormhole/ftl.dat`) is in `src/vita/main.cpp` |
| `app/src/main/java/xyz/znix/xftl/game/MainMenuState.kt` | `src/engine/game/MainMenuState.h`, `.cpp` | all but the title music | the sound comes later |
| `app/src/main/java/xyz/znix/xftl/game/SaveProfile.kt` | `src/engine/game/SaveProfile.h` | `PROFILE_NAME` only | |
| `app/src/main/java/xyz/znix/xftl/math/ConstFPoint.kt` | `src/engine/math/ConstFPoint.h`, `FPoint.cpp` | all | |
| `app/src/main/java/xyz/znix/xftl/math/ConstPoint.kt` | `src/engine/math/ConstPoint.h` | all | `std::hash` for `unordered_set` and `unordered_map` |
| `app/src/main/java/xyz/znix/xftl/math/Direction.kt` | `src/engine/math/Direction.h`, `.cpp` | all | static objects, compared by address; `fromPoint` gives a pointer (`nullptr` for none) |
| `app/src/main/java/xyz/znix/xftl/math/FPoint.kt` | `src/engine/math/FPoint.h`, `.cpp` | all | the floats are read with `xf()`, `yf()`; `x`, `y` follow them |
| `app/src/main/java/xyz/znix/xftl/math/IPoint.kt` | `src/engine/math/IPoint.h`, `.cpp` | all | `const` is `constPoint()`; `divideTruncate` gives a `ConstPoint` |
| `app/src/main/java/xyz/znix/xftl/math/Matrix3f.kt` | `src/engine/math/Matrix3f.h` | all | |
| `app/src/main/java/xyz/znix/xftl/math/MutFPoint.kt` | `src/engine/math/MutFPoint.h` | all | `xf =` and `yf =` are `setXf()`, `setYf()` |
| `app/src/main/java/xyz/znix/xftl/math/Point.kt` | `src/engine/math/Point.h` | all | |
| `app/src/main/java/xyz/znix/xftl/math/Rectangle.kt` | `src/engine/math/Rectangle.h` | all | keeps copies of its points |
| `app/src/main/java/xyz/znix/xftl/rendering/BulkColourRenderer.kt` | `src/engine/rendering/BulkColourRenderer.h`, `.cpp` | all | |
| `app/src/main/java/xyz/znix/xftl/rendering/BulkImageRenderer.kt` | `src/engine/rendering/BulkImageRenderer.h`, `.cpp` | all | |
| `app/src/main/java/xyz/znix/xftl/rendering/BulkRenderer.kt` | `src/engine/rendering/BulkRenderer.h`, `.cpp` | all | `std::vector`s for the vertices and indices (no `checkSize`) |
| `app/src/main/java/xyz/znix/xftl/rendering/Colour.kt` | `src/engine/rendering/Colour.h`, `.cpp` | all | a value: copied where Kotlin shares the object |
| `app/src/main/java/xyz/znix/xftl/rendering/Graphics.kt` | `src/engine/rendering/Graphics.h`, `.cpp` | all | `tooltip` is a pointer to a declared, not yet ported, `ITooltipProvider` |
| `app/src/main/java/xyz/znix/xftl/rendering/Image.kt` | `src/engine/rendering/Image.h`, `.cpp` | all | |
| `app/src/main/java/xyz/znix/xftl/rendering/Renderable.kt` | `src/engine/rendering/Renderable.h` | all | |
| `app/src/main/java/xyz/znix/xftl/rendering/ShaderProgramme.kt` | `src/engine/rendering/ShaderProgramme.h`, `.cpp` | all | on the Vita, the shaders become GLSL ES 1.00 (`toGlsl100Shader`): vitaGL crashes linking the ES 3.00 ones; compile and link errors carry the shader's log |
| `app/src/main/java/xyz/znix/xftl/rendering/Texture.kt` | `src/engine/rendering/Texture.h`, `.cpp` | all | |
| `app/src/main/java/xyz/znix/xftl/rendering/TextureLoader.kt` | `src/engine/rendering/TextureLoader.h`, `.cpp` | all | the work on the pixels is in `prepareTextureData`, for the PC test |
| `app/src/main/java/xyz/znix/xftl/sys/DatafileSelectState.kt` | `src/engine/sys/DatafileSelectState.h`, `.cpp` | all | the scan for a running FTL runs on the game's thread (Kotlin: a thread of its own), as it answers at once |
| `app/src/main/java/xyz/znix/xftl/sys/FTLFinder.kt` | `src/engine/sys/FTLFinder.h`, `.cpp` | all | the VDF's `"path"` lines are matched by hand, not with `std::regex` |
| `app/src/main/java/xyz/znix/xftl/sys/Game.java` | `src/engine/sys/Game.h` | all | |
| `app/src/main/java/xyz/znix/xftl/sys/GameContainer.kt` | `src/engine/sys/GameContainer.h` | all | the Vita's is `src/vita/VitaGameContainer` |
| `app/src/main/java/xyz/znix/xftl/sys/Input.kt` | `src/engine/sys/Input.h` | all | the Vita's is `src/vita/VitaInput`; the key codes are GLFW's numbers; listeners aren't owned |
| `app/src/main/java/xyz/znix/xftl/sys/PlatformSpecific.kt` | `src/engine/sys/PlatformSpecific.h`, `.cpp` | all | `AndroidPlatform` becomes `VitaPlatform`: base folder `ux0:data/pocketwormhole`, touch UI, no `saveTransfer` (the save folder is reachable as it is) |
| `app/src/main/java/xyz/znix/xftl/sys/ResourceContext.kt` | `src/engine/sys/ResourceContext.h`, `.cpp` | all | `register` (a C++ keyword) is `registerResource`; holds `shared_ptr`s |
| `app/src/main/java/xyz/znix/xftl/sys/XftlResources.kt` | `src/engine/sys/XftlResources.h`, `.cpp` | all | returns the bytes; `directoryOpener` reads a folder (the Vita: `app0:resources`) |
| `app/src/main/java/org/newdawn/slick/ControlledInputReciever.java` | `src/slick/InputListener.h` | all | |
| `app/src/main/java/org/newdawn/slick/Input.java` | `src/slick/InputListener.h` | all | a stub, as in the parent |
| `app/src/main/java/org/newdawn/slick/InputListener.java` | `src/slick/InputListener.h` | all | `wantsKeys()`, `wantsMouse()` say what Kotlin's `is KeyListener`, `is MouseListener` test |
| `app/src/main/java/org/newdawn/slick/KeyListener.java` | `src/slick/InputListener.h` | all | |
| `app/src/main/java/org/newdawn/slick/MouseListener.java` | `src/slick/InputListener.h` | all | |
| `app/src/main/java/org/newdawn/slick/SlickException.java` | `src/slick/InputListener.h` | all | a `std::runtime_error` |
| `app/src/main/java/org/newdawn/slick/util/InputAdapter.java` | `src/slick/util/InputAdapter.h` | all | |
| `app/src/main/java/org/newdawn/slick/opengl/ImageData.java` | `src/slick/opengl/ImageData.h` | all | |
| `app/src/main/java/org/newdawn/slick/opengl/LoadableImageData.java` | `src/slick/opengl/ImageData.h` | all | takes the file's bytes |
| `app/src/main/java/org/newdawn/slick/opengl/InternalTextureLoader.java` | `src/slick/opengl/ImageData.h`, `.cpp` | all | |
| `app/src/main/java/org/newdawn/slick/opengl/ImageDataFactory.java` | `src/slick/opengl/ImageData.h`, `.cpp` | all | makes a `PNGImageData` |
| `app/src/main/java/org/newdawn/slick/opengl/AndroidImageData.java` | `src/slick/opengl/PNGImageData.h`, `.cpp` | the PNG path | libpng decodes; no other format (Android's `BitmapFactory`) |
| `app/src/main/java/org/newdawn/slick/opengl/PNGDecoder.java` | libpng, in `src/slick/opengl/PNGImageData.cpp` | replaced | libpng reads every PNG kind, the indexed ones of FTL and Multiverse too; no gamma, as `PNGDecoder` |
| `app/src/main/assets/resources/assets/font-data-override.xml` | the vpk, `resources/assets/` | as it is | read by `FontOverrideData` |
| `app/src/main/assets/resources/assets/lang/en.xml` | the vpk, `resources/assets/lang/` | as it is | read by `Translator` |
| `app/src/main/assets/resources/baked/roboto.font` | the vpk, `resources/baked/` | as it is | the datafile selection's font |
| `app/src/main/assets/resources/shaders/colour_frag.glsl` | the vpk, `resources/shaders/` | as it is | converted when loaded (`ShaderProgramme`) |
| `app/src/main/assets/resources/shaders/colour_vert.glsl` | the vpk, `resources/shaders/` | as it is | converted when loaded (`ShaderProgramme`) |
| `app/src/main/assets/resources/shaders/image_rect_frag.glsl` | the vpk, `resources/shaders/` | as it is | converted when loaded (`ShaderProgramme`) |
| `app/src/main/assets/resources/shaders/image_rect_vert.glsl` | the vpk, `resources/shaders/` | as it is | converted when loaded (`ShaderProgramme`) |
