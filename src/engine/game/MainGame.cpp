#include "engine/game/MainGame.h"

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <string>

#include "engine/Datafile.h"
#include "engine/game/MainMenuState.h"
#include "engine/rendering/Graphics.h"
#include "engine/rendering/ShaderProgramme.h"
#include "engine/sys/DatafileSelectState.h"
#include "engine/sys/GameContainer.h"
#include "engine/sys/Input.h"
#include "engine/sys/PlatformSpecific.h"

namespace xftl::game {

namespace {

// The whitespace Java's String.strip() removes (Character.isWhitespace), as
// UTF-8: the ASCII controls, then Unicode's space separators but the
// no-break ones (U+00A0, U+2007, U+202F) and the line and paragraph
// separators
const char *const WHITESPACE[] = {
    "\t", "\n", "\v", "\f", "\r", "\x1c", "\x1d", "\x1e", "\x1f", " ",
    "\xe1\x9a\x80",                                                 // U+1680
    "\xe2\x80\x80", "\xe2\x80\x81", "\xe2\x80\x82", "\xe2\x80\x83", // U+2000-2003
    "\xe2\x80\x84", "\xe2\x80\x85", "\xe2\x80\x86",                 // U+2004-2006
    "\xe2\x80\x88", "\xe2\x80\x89", "\xe2\x80\x8a",                 // U+2008-200A
    "\xe2\x80\xa8", "\xe2\x80\xa9",                                 // U+2028, U+2029
    "\xe2\x81\x9f", "\xe3\x80\x80",                                 // U+205F, U+3000
};

// The length of the whitespace s has at [pos] (start) or ending at [pos]
// (!start), 0 if none
size_t whitespaceAt(const std::string &s, size_t pos, bool start) {
    for (const char *w : WHITESPACE) {
        size_t n = std::strlen(w);
        if (start ? pos + n <= s.size() && s.compare(pos, n, w) == 0 : n <= pos && s.compare(pos - n, n, w) == 0)
            return n;
    }
    return 0;
}

// Java's String.strip()
std::string strip(const std::string &s) {
    size_t begin = 0, end = s.size();
    while (size_t n = whitespaceAt(s, begin, true))
        begin += n;
    while (end > begin) {
        size_t n = whitespaceAt(s, end, false);
        if (!n)
            break;
        end -= n;
    }
    return s.substr(begin, end - begin);
}

bool isRegularFile(const std::filesystem::path &path) {
    std::error_code ec;
    return std::filesystem::is_regular_file(path, ec);
}

} // namespace

std::optional<std::filesystem::path> MainGame::findFtlDat() {
    // Let the user override the path with an environment variable (the Java
    // version's system property xftl.datafile-path isn't ported)
    if (const char *override = std::getenv("XFTL_DATAFILE"))
        return std::filesystem::path(override);

    // There's a text file which contains the path to the ftl.dat file
    std::filesystem::path ftlPathFile = sys::PlatformSpecific::INSTANCE().ftlDatPathFile();
    if (!isRegularFile(ftlPathFile)) {
        // Create the file, so the user can find and edit it
        static const char PLACEHOLDER[] = "Put the path to ftl.dat here";
        std::FILE *f = std::fopen(ftlPathFile.c_str(), "wb");
        bool written = f && std::fwrite(PLACEHOLDER, 1, sizeof PLACEHOLDER - 1, f) == sizeof PLACEHOLDER - 1;
        int error = errno;
        if (f && std::fclose(f) != 0 && written) {
            written = false;
            error = errno;
        }
        if (!written)
            std::fprintf(stderr, "Failed to write placeholder to: %s (%s)\n", ftlPathFile.c_str(),
                         std::strerror(error));

        return std::nullopt;
    }

    std::string rawPath;
    {
        // Abort if it can't be read, since there's probably something valid
        // there
        std::FILE *f = std::fopen(ftlPathFile.c_str(), "rb");
        if (!f)
            throw std::runtime_error("can't open " + ftlPathFile.string() + ": " + std::strerror(errno));
        char buffer[4096];
        size_t n;
        while ((n = std::fread(buffer, 1, sizeof buffer, f)) > 0)
            rawPath.append(buffer, n);
        bool failed = std::ferror(f);
        std::fclose(f);
        if (failed)
            throw std::runtime_error("can't read " + ftlPathFile.string());
        rawPath = strip(rawPath);
    }

    // What Java's Paths.get refuses on Unix (InvalidPathException): a NUL
    if (rawPath.find('\0') != std::string::npos) {
        std::fprintf(stderr, "Invalid ftl.dat path (could not parse): '%s'\n", rawPath.c_str());
        return std::nullopt;
    }
    std::filesystem::path path(rawPath);

    if (!isRegularFile(path)) {
        std::fprintf(stderr, "Invalid ftl.dat path: '%s'\n", rawPath.c_str());
        return std::nullopt;
    }

    return path;
}

MainGame::MainGame(CommandLineArgs args) : commandLineArgs_(std::move(args)) {}

MainGame::~MainGame() = default;

void MainGame::init(sys::GameContainer &gc) {
    gameContainer_ = &gc;

    // (Not ported yet: profile = loadProfile())

    // If we don't have a valid ftl.dat file to use, open the selection screen
    if (!loadDatafile()) {
        switchToDatafileSelect();
        return;
    }

    if (commandLineArgs_.newGameShip) {
        // Switch right into a new game
        throw std::logic_error("Not ported yet: starting a new game (InGameState)");
    } else if (commandLineArgs_.debugLoad) {
        throw std::logic_error("Not ported yet: loading a debug save (InGameState)");
    } else {
        // Otherwise, open the main menu (issue #2) - which offers to
        // continue a saved run or start a new one in the hangar.
        switchToMainMenu();
    }
}

void MainGame::shutdown() {
    // The state and content might be null if there was an exception during
    // initialisation, as this will be run in a finally block.
    // If we throw an exception here, it'll hide the original one that
    // caused the crash in the first place.
    if (currentState_)
        currentState_->shutdown();

    // (Not ported yet: content.freeResources())
}

void MainGame::switchToShipSelect() {
    // This may have been called by DatafileSelectState
    if (!vanillaDatafile_)
        loadDatafile();

    throw std::logic_error("Not ported yet: the hangar (SelectShipState)");
}

void MainGame::switchToMainMenu() { setCurrentState(std::make_unique<MainMenuState>(*this, datafile_)); }

bool MainGame::hasRunSave() const {
    std::error_code error;
    return std::filesystem::exists(getRunSavePath(), error) || std::filesystem::exists(getVanillaSavePath(), error);
}

std::filesystem::path MainGame::getVanillaSavePath() const {
    return sys::PlatformSpecific::INSTANCE().saveGamePath() / "continue.sav";
}

void MainGame::continueSavedRun() { throw std::logic_error("Not ported yet: continuing a saved run"); }

void MainGame::exitGame() { gameContainer_->exit(); }

void MainGame::switchToDatafileSelect() { setCurrentState(std::make_unique<sys::DatafileSelectState>(*this)); }

void MainGame::update(sys::GameContainer &gc, float dt) {
    retiredStates_.clear();

    currentState_->update(gc, dt);

    // (Not ported yet: saving the profile when it's dirty)
}

void MainGame::render(sys::GameContainer &gc, rendering::Graphics &g) {
    // When we use shaders, we have to transform from pixels to NDC
    // If this is set wrong, all the text etc will be transformed wrong.
    rendering::ShaderProgramme::SHADER_SCREEN_SIZE.set(gameContainer_->width(), gameContainer_->height());

    // Reset the transform from last frame, in case there was a transform
    // call that wasn't inside a pushTransform block.
    g.loadIdentityMatrix();

    currentState_->render(gc, g);

    // Check there aren't any mismatched pushTransform/popTransform calls.
    g.checkNoPushedTransforms();

    // Update the mouse cursor, if required.
    const rendering::Cursor *newCursor = currentState_->getCurrentCursor();
    if (newCursor != currentCursor_) {
        gc.setCursor(newCursor);
        currentCursor_ = newCursor;
    }
}

void MainGame::setCurrentState(std::unique_ptr<GameState> currentState) {
    if (currentState_) {
        currentState_->shutdown();
        retiredStates_.push_back(std::move(currentState_));
    }

    currentState_ = std::move(currentState);

    gameContainer_->input().removeAllListeners();
    gameContainer_->input().addListener(currentState_.get());

    currentState_->init(*gameContainer_);
}

std::filesystem::path MainGame::getRunSavePath() const {
    return sys::PlatformSpecific::INSTANCE().saveGamePath() / "run-save.xml";
}

bool MainGame::loadDatafile() {
    std::optional<std::filesystem::path> ftlDat = findFtlDat();
    if (!ftlDat) {
        switchToDatafileSelect();
        return false;
    }
    vanillaDatafile_ = std::make_shared<VanillaDatafile>(ftlDat->string());

    // TODO make mods adjustable in the ship select screen
    // (Mods aren't ported yet: Datafile.loadWithMods is the vanilla files)
    datafile_ = std::make_shared<Datafile>(vanillaDatafile_);

    // (Not ported yet: content = new InGameState.GameContent(datafile, true))

    return true;
}

} // namespace xftl::game
