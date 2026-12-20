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
* Choose the image decoding (libpng, in the SDK, is the likely one)
* Reading `ftl.dat` (2026-12-20): `read()` reads the card at 7.4 MB/s, where
  `fread()` gave 2.6 MB/s. The engine's other file reading (saves, the
  profile, the log) must not use `fread()`/`fgets()` on big files either
* `Datafile` takes 137 ms to open `ftl.dat`, 43 of them for its name maps
  (`checkCase` and the files' list): fine for now, a place to look if the
  start gets slow

## Engine, in order

1. Files: `Datafile.kt` and `FTLFile.kt` are ported (2026-12-20), but for
   `Datafile.readImage` (step 2) and mods (later). Next:
   `sys/PlatformSpecific.kt` (the Vita's paths), then `MainGame.findFtlDat`
   for `VanillaDatafile.createWithDefaultPath`
2. Drawing: the renderer under `rendering/` on vitaGL, with the four shaders;
   showing one picture of `ftl.dat` at its size, then scaled to 960×544
3. Text: `SILFontLoader.kt` and the fonts (`FontOverrideData.kt`)
4. Data: `Blueprints.kt`, the animations, the language files (`Translator.kt`)
5. The main menu and the hangar (`game/MainGame.java`, `hangar/`)
6. Input: the touch screen as the parent's `AndroidInput` does, then the
   buttons
7. Sound: the mixer (`SoftAL`'s job) on `sceAudioOut`, music and effects
8. The game itself: `game/`, `systems/`, `crew/`, `weapons/`, `drones/`,
   `sector/`, `ai/`... (about 60,000 lines of Kotlin)
9. Saves: `savegame/`, `vanillasave/`, `game/SaveProfile.kt`

## Later

* Mods (`modding/`, `net/vhati/`)
* The hangar's ship editor (`hangar/`, mouse-centric in the parent too)
* Replace the App start screen background image & button image
