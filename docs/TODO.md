# To do

The port's road map, in order: each step can be tried on the Vita before the
next. The parent's changes not ported yet are listed by
`tools/upstream-status.sh` (see [PORTING.md](PORTING.md)).

## Set-up

* vitaGL's start (2026-12-20): `vglInit` took 4.7 s, 3.4 s of it the kernel
  clearing its 200 MB uncached RAM pool (a probe: 200 MB uncached 3356 ms,
  cached 319 ms). With `vglUseCachedMem` it's 1.33 s. Left:
  * about 1 s of `vglInit` not measured apart (the CDRAM and phycont pools,
    loading libshacccg): time it if the start matters again
  * vitaGL's splash adds 1 s before the first frame; without it, vitaGL
    would have to be built here with `NO_SPLASHSCREEN=1` (its README)
  * the engine must choose the pools' sizes: vitaGL takes all free memory
    but 16 MB (`vglInitExtended`'s threshold), which leaves the C++ heap only
    what newlib reserved
* Reading `ftl.dat` (2026-12-20): `read()` reads the card at 7.4 MB/s, where
  `fread()` gave 2.6 MB/s. The engine's other file reading (saves, the
  profile, the log) must not use `fread()`/`fgets()` on big files either
* `Datafile` takes 137 ms to open `ftl.dat`, 43 of them for its name maps
  (`checkCase` and the files' list): fine for now, a place to look if the
  start gets slow
* Loading an image (2026-12-21): FTL's main menu picture (1280×720, a
  2048×1024 texture) takes 0.7 s from `ftl.dat` to the texture. Not yet
  split between reading it, libpng, `prepareTextureData` (a byte loop over
  the 8 MB padded buffer) and the upload. FTL draws hundreds of images:
  measure each part, then speed it up. Textures of the image's own size
  (vitaGL takes any size) would cut the memory and the work by up to 4×;
  the parent's `Texture` has a TODO about that padding
* The first frame (2026-12-21) takes 1.9 s: 1 s of vitaGL's splash, and
  about 0.44 s to link each of the two shader programmes (vitaGL translates
  them to Cg and compiles them in `glLinkProgram`). vitaGL can keep compiled
  shaders (its `HAVE_SHADER_CACHE` build option), or they could ship
  compiled
* vitaGL's GLSL translator crashes in `glLinkProgram` on GLSL ES 3.00
  (`#version 300 es`, `in`/`out`): `ShaderProgramme` gives it GLSL ES 1.00
  (2026-12-21). A new shader from the parent must convert with
  `toGlsl100Shader` (the PC test draws with both)
* The link (2026-12-21): `vita-elf-create` failed with "segment 1 overlaps"
  when the code ended within 3 KB of a 64 KB boundary; `CMakeLists.txt`
  sets `__sce_headroom`, which the SDK's linker script reads

## Engine, in order

1. Files: `Datafile.kt`, `FTLFile.kt`, `sys/PlatformSpecific.kt` and
   `MainGame.findFtlDat` are ported (2026-12-20), but for mods (later)
2. Drawing: the renderer under `rendering/` is ported (2026-12-21) and draws
   FTL's main menu picture at its size and scaled to 960×544. Left for
   later steps:
   * `WindowRenderer`, `Cursor`, `ITooltipProvider`: they need the fonts and
     the UI (steps 3 and 5)
   * the stencil (`Utils.drawStenciled`, used by `WindowRenderer`): check
     that vitaGL's screen has a stencil buffer
   * how the game's 1280×720 meets the 960×544 screen: see step 5
   * the math package's points: ported (`src/engine/math/`), but for
     `RoomPoint`, which needs `layout/Room` (step 8)
3. Text: `SILFontLoader.kt`, `FontOverrideData.kt` and Utils.kt's XML
   helpers are ported (2026-12-21); the test app drew with HL1, HL2 and
   JustinFont12Bold from `ftl.dat` (passed on the Vita on 2026-12-21: 11 to
   24 ms a font, the first one 0.5 s as it links the image shader). Left
   for later:
   * `devutil/FontPalette.kt` (a developer's tool), and `Translator.kt`'s
     text (step 4)
   * the parent's `drawStringTruncated` returns before its flush when the
     text runs past the width: what it pushed is drawn by the font's next
     draw, wherever that is. Ported as it is (the PC test checks it); worth
     telling the parent
4. Data: `Translator.kt` (the language files) and the animations' data
   (`Animations.kt`, `AnimationSpec.kt`) are ported (2026-12-21); on the
   Vita, 5193 strings in 0.2 s and 315 animations in 36 ms. Left for
   later:
   * `Blueprints.kt`: it builds every blueprint class (weapons, drones,
     crew, systems, augments, ships: about 2,500 lines using sounds,
     projectiles and `InGameState`). It comes with the hangar (step 5),
     which is the first to need it
   * `FTLAnimation.kt` and the parts of the animations that take an
     `InGameState` (its image cache, `getImg`)
5. The main menu and the hangar (`game/MainGame.java`, `hangar/`), with
   `Blueprints.kt` for the hangar. The main menu is ported
   (`MainMenuState.kt`, MainGame's loop of states, `sys/Game.java`,
   `GameContainer.kt`, `Input.kt`, `DatafileSelectState.kt`,
   `FTLFinder.kt`, Slick's input listeners), and the app runs MainGame in
   `src/vita/VitaGameContainer` (2026-12-21). Its Start and Continue
   buttons throw "Not ported yet" (logged). On the Vita (2026-12-21):
   * the game draws at 1280×720 into a texture drawn at 0.75 (linear), as
     Android draws at its screen's size. Drawing straight through a
     960×540 viewport (nearest), compared, dropped a pixel in four
     (uneven letters, jagged lines); both ran at 59.9 fps. vitaGL's
     `glClear` ignores `glColorMask` (it cleared the colours too), so the
     texture keeps its alpha at 1 with `glBlendFuncSeparate`
   * `game: init` takes 970 ms (`ftl.dat`'s index, the menu's pictures, the
     image shader's link), then 1.5 s to the first frame (vitaGL's splash,
     the colour shader's link)

   Left:
   * the hangar (`hangar/SelectShipState.kt` and what it draws), with
     `Blueprints.kt`, then `GameContent` (`InGameState`'s blueprints and
     sounds)
   * the profile (`SaveProfile.kt`), which MainGame loads at its start
6. Input: the touch screen as the parent's `AndroidInput` does, then the
   buttons. So far (`src/vita/VitaInput`, step 5): a finger is the left
   mouse button, with Android's timing (the press a frame after the move,
   the click after a drawn frame, `CLICK_SLOP`), and CIRCLE is ESCAPE (the
   back button). Left: the long press as a right click, the second
   finger's scroll, the sticks and the other buttons
7. Sound: the mixer (`SoftAL`'s job) on `sceAudioOut`, music and effects
8. The game itself: `game/`, `systems/`, `crew/`, `weapons/`, `drones/`,
   `sector/`, `ai/`... (about 60,000 lines of Kotlin)
9. Saves: `savegame/`, `vanillasave/`, `game/SaveProfile.kt`

## Later

* Mods (`modding/`, `net/vhati/`)
* The hangar's ship editor (`hangar/`, mouse-centric in the parent too)
* Replace the App start screen background image & button image
