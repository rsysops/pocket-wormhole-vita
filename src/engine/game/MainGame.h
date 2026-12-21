// Port of app/src/main/java/xyz/znix/xftl/game/MainGame.java (MainGame,
// its GameState and CommandLineArgs), ported up to the parent's commit in
// UPSTREAM_PORTED.
//
// Ported: the game's loop of states (init, update, render, setCurrentState),
// the main menu and the datafile selection, hasRunSave, exitGame, and
// findFtlDat. Not ported yet, as the code they need isn't:
// - the profile (SaveProfile.kt: load, save when dirty);
// - the game's content (InGameState.GameContent: blueprints, sounds...);
// - the hangar (switchToShipSelect), runs and their saves
//   (startNewGame, continueSavedRun, loadSavedGame, writeRunSave...): they
//   throw std::logic_error "Not ported yet";
// - Android's letterbox buttons and the debug save-load.
// In findFtlDat, the override by the Java system property
// xftl.datafile-path has no C++ counterpart: XFTL_DATAFILE stays.
//
// A state replaced while one of its own methods runs (a button's action)
// is kept until the next update, where Java's garbage collector would
// free it: the method returns into a live object.
#pragma once

#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "engine/sys/Game.h"
#include "slick/util/InputAdapter.h"

namespace xftl {
class Datafile;
class VanillaDatafile;
} // namespace xftl

namespace xftl::rendering {
class Cursor;
}

namespace xftl::game {

class MainGame : public sys::Game {
public:
    class GameState : public slick::util::InputAdapter {
    public:
        virtual void init(sys::GameContainer &) {}

        virtual void shutdown() = 0;

        virtual void update(sys::GameContainer &container, float delta) = 0;

        virtual void render(sys::GameContainer &container, rendering::Graphics &g) = 0;

        // nullptr: the default cursor
        virtual const rendering::Cursor *getCurrentCursor() const { return nullptr; }
    };

    struct CommandLineArgs {
        // If a new game should be started, this is the name of the ship to use.
        std::optional<std::string> newGameShip;

        // If a save created with the debug 'save' command should be loaded, this is it's name.
        std::optional<std::string> debugLoad;
    };

    explicit MainGame(CommandLineArgs args);
    ~MainGame() override;

    void init(sys::GameContainer &gc) override;
    void shutdown() override;
    void update(sys::GameContainer &gc, float dt) override;
    void render(sys::GameContainer &gc, rendering::Graphics &g) override;
    std::string getTitle() const override { return "Project Wormhole"; }

    // Not ported yet (the hangar): throws std::logic_error
    void switchToShipSelect();

    void switchToMainMenu();

    /**
     * Is there a run saved by Save+Quit that could be continued?
     */
    bool hasRunSave() const;

    /** Path of the vanilla-format save (continue.sav), next to the run save. */
    std::filesystem::path getVanillaSavePath() const;

    /**
     * Continue a run saved by Save+Quit, from the main menu's Continue
     * button. If the save is missing or corrupt, fall back to the hangar.
     */
    // Not ported yet (the saves): throws std::logic_error
    void continueSavedRun();

    /**
     * Quit the game entirely - on Android this closes the app.
     */
    void exitGame();

    void switchToDatafileSelect();

    GameState *getCurrentState() const { return currentState_.get(); }
    void setCurrentState(std::unique_ptr<GameState> currentState);

    // The datafile, once found (nullptr before)
    const std::shared_ptr<Datafile> &datafile() const { return datafile_; }

    /**
     * Where ftl.dat is: XFTL_DATAFILE if it is set, otherwise the path
     * written in PlatformSpecific's ftlDatPathFile (ftl-path.txt), if it
     * names a file. nullopt when there is none: if ftl-path.txt doesn't
     * exist, it is created with a placeholder, so the user can find and edit
     * it (that fails, and is only reported on stderr, when its folder doesn't
     * exist).
     *
     * Throws std::runtime_error if ftl-path.txt exists but can't be read.
     */
    static std::optional<std::filesystem::path> findFtlDat();

private:
    std::filesystem::path getRunSavePath() const;
    bool loadDatafile();

    std::shared_ptr<VanillaDatafile> vanillaDatafile_;
    std::shared_ptr<Datafile> datafile_;
    CommandLineArgs commandLineArgs_;

    sys::GameContainer *gameContainer_ = nullptr;

    std::unique_ptr<GameState> currentState_;
    // Replaced states, freed at the next update (see above)
    std::vector<std::unique_ptr<GameState>> retiredStates_;

    const rendering::Cursor *currentCursor_ = nullptr;
};

} // namespace xftl::game
