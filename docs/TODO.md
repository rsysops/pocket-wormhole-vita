# To do

The port's road map, in order: each step can be tried on the Vita before the
next. The parent's changes not ported yet are listed by
`tools/upstream-status.sh` (see [PORTING.md](PORTING.md)).

## Set-up

* Run T1 to T4 on the Vita ([TESTING.md](TESTING.md)), and fill in "Last passes"
* Choose the XML library (pugixml, tinyxml2) and the image decoding (libpng)

## Engine, in order

1. Files: the rest of `Datafile.kt` (`Datafile`: reading text, XML and images
   out of `ftl.dat`), `FTLFile.kt`, `sys/PlatformSpecific.kt` (the Vita's paths)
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
