// Checks the game's loop of states (MainGame), its main menu
// (MainMenuState) and its datafile selection (DatafileSelectState), driven
// by the Vita's touch input (src/vita/VitaInput) as on the Vita: see run.sh.
#include "engine/game/MainGame.h"
#include "engine/game/MainMenuState.h"
#include "engine/rendering/Colour.h"
#include "engine/rendering/Graphics.h"
#include "engine/sys/DatafileSelectState.h"
#include "engine/sys/GameContainer.h"
#include "engine/sys/PlatformSpecific.h"
#include "engine/sys/XftlResources.h"
#include "slick/util/InputAdapter.h"
#include "vita/VitaInput.h"

#include "common/gltest.h"
#include "common/pkg.h"
#include "common/png.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <unistd.h>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using vita::VitaInput;
using xftl::game::MainGame;
using xftl::game::MainMenuState;
using xftl::rendering::Colour;
using xftl::rendering::Graphics;
using xftl::sys::Input;
using xftl::sys::PlatformSpecific;

namespace {

int failures = 0;

void check(bool ok, const std::string &what) {
    if (!ok) {
        std::printf("FAIL: %s\n", what.c_str());
        failures++;
    }
}

void checkStr(const std::string &got, const std::string &want, const std::string &what) {
    if (got != want) {
        std::printf("FAIL: %s: got \"%s\", want \"%s\"\n", what.c_str(), got.c_str(), want.c_str());
        failures++;
    }
}

std::string str(const std::vector<int> &v) {
    std::string s = "(";
    for (size_t i = 0; i < v.size(); i++)
        s += (i ? "," : "") + std::to_string(v[i]);
    return s + ")";
}

const int W = 1280, H = 720;

// The framebuffer's pixel x,y is [want] (RGB, within 1)
void checkPixel(int x, int y, std::vector<int> want, const std::string &what) {
    std::vector<int> got = gltest::pixel(x, y, H);
    bool ok = true;
    for (int i = 0; i < 3; i++)
        ok = ok && std::abs(got[i] - want[i]) <= 1;
    if (!ok) {
        want.push_back(255);
        std::printf("FAIL: %s: pixel %d,%d is %s, want %s\n", what.c_str(), x, y, str(got).c_str(),
                    str(want).c_str());
        failures++;
    }
}

// ---- VitaInput on its own: the events, in order

// A finger at a game position, given in screen pixels. Multiples of 4 map
// back exactly.
VitaInput::Touch touchAt(int gameX, int gameY) {
    return {true, gameX * 0.75f, gameY * 0.75f + VitaInput::VIEW_Y};
}
const VitaInput::Touch NO_TOUCH{};

class Recorder : public slick::util::InputAdapter {
public:
    std::vector<std::string> events;

    std::string take() {
        std::string s;
        for (const std::string &e : events)
            s += (s.empty() ? "" : " ") + e;
        events.clear();
        return s;
    }

    void keyPressed(int key, char) override { events.push_back("keyPressed " + std::to_string(key)); }
    void keyReleased(int key, char) override { events.push_back("keyReleased " + std::to_string(key)); }
    void mouseMoved(int ox, int oy, int x, int y) override { events.push_back("moved" + pos(ox, oy, x, y)); }
    void mouseDragged(int ox, int oy, int x, int y) override { events.push_back("dragged" + pos(ox, oy, x, y)); }
    void mousePressed(int b, int x, int y) override { events.push_back("pressed" + button(b, x, y)); }
    void mouseReleased(int b, int x, int y) override { events.push_back("released" + button(b, x, y)); }
    void mouseClicked(int b, int x, int y, int n) override {
        events.push_back("clicked" + button(b, x, y) + " x" + std::to_string(n));
    }

private:
    static std::string pos(int ox, int oy, int x, int y) {
        return " " + std::to_string(ox) + "," + std::to_string(oy) + ">" + std::to_string(x) + "," +
               std::to_string(y);
    }
    static std::string button(int b, int x, int y) {
        return " " + std::to_string(b) + " " + std::to_string(x) + "," + std::to_string(y);
    }
};

void vitaInput() {
    check(VitaInput::toGameX(0) == 0 && VitaInput::toGameX(960) == 1280, "toGameX at the edges");
    check(VitaInput::toGameY(2) == 0 && VitaInput::toGameY(542) == 720, "toGameY at the edges");
    check(VitaInput::toGameY(0) == -2, "toGameY above the game: rounded towards 0");

    VitaInput in;
    Recorder r;
    in.addListener(&r);

    // A tap: a move, the press on the next poll, then the release and the
    // click once a frame was drawn since the press
    in.poll(touchAt(100, 200));
    checkStr(r.take(), "moved 0,0>100,200", "tap: first poll");
    check(!in.isMouseButtonDown(Input::MOUSE_LEFT_BUTTON), "tap: not down before the press");
    in.poll(touchAt(100, 200));
    checkStr(r.take(), "pressed 0 100,200", "tap: second poll");
    check(in.isMouseButtonDown(Input::MOUSE_LEFT_BUTTON), "tap: down after the press");
    in.poll(NO_TOUCH);
    checkStr(r.take(), "", "tap: the lift, nothing drawn since the press");
    in.poll(NO_TOUCH);
    checkStr(r.take(), "", "tap: still nothing drawn");
    in.markRendered();
    in.poll(NO_TOUCH);
    checkStr(r.take(), "released 0 100,200 clicked 0 100,200 x1", "tap: after a frame");
    check(!in.isMouseButtonDown(Input::MOUSE_LEFT_BUTTON), "tap: up after the release");
    check(in.mouseX() == 100 && in.mouseY() == 200, "tap: the mouse stays where it was");

    // A move within CLICK_SLOP still clicks
    in.poll(touchAt(400, 400));
    in.poll(touchAt(400, 400));
    in.poll(touchAt(404, 404));
    checkStr(r.take(), "moved 100,200>400,400 pressed 0 400,400 dragged 400,400>404,404", "small move");
    in.markRendered();
    in.poll(NO_TOUCH);
    in.poll(NO_TOUCH);
    checkStr(r.take(), "released 0 404,404 clicked 0 404,404 x1", "small move: a click");

    // Past CLICK_SLOP, a drag: the held press goes at once, no click
    in.poll(touchAt(100, 100));
    in.poll(touchAt(120, 100));
    checkStr(r.take(), "moved 404,404>100,100 pressed 0 100,100 dragged 100,100>120,100", "drag: starts");
    in.poll(touchAt(160, 100));
    checkStr(r.take(), "dragged 120,100>160,100", "drag: goes on");
    in.markRendered();
    in.poll(NO_TOUCH);
    in.poll(NO_TOUCH);
    checkStr(r.take(), "released 0 160,100", "drag: released, no click");

    // A finger down again before the last release was sent: that release
    // is dropped (as Android does)
    in.poll(touchAt(200, 200));
    in.poll(touchAt(200, 200));
    in.poll(NO_TOUCH);
    in.poll(touchAt(300, 300));
    checkStr(r.take(), "moved 160,100>200,200 pressed 0 200,200 moved 200,200>300,300", "touch again");
    check(!in.isMouseButtonDown(Input::MOUSE_LEFT_BUTTON), "touch again: the old press is dropped");
    in.poll(touchAt(300, 300));
    in.markRendered();
    in.poll(NO_TOUCH);
    in.poll(NO_TOUCH);
    checkStr(r.take(), "pressed 0 300,300 released 0 300,300 clicked 0 300,300 x1", "touch again: its tap");

    // Keys: pressed and released at the next poll
    in.injectKeyPress(Input::KEY_ESCAPE);
    checkStr(r.take(), "", "key: not before the poll");
    in.poll(NO_TOUCH);
    checkStr(r.take(), "keyPressed 256 keyReleased 256", "key: at the poll");
    check(in.isKeyPressed(Input::KEY_ESCAPE), "isKeyPressed after a press");
    check(!in.isKeyPressed(Input::KEY_ESCAPE), "isKeyPressed only once");
    in.injectKeyPress(Input::KEY_ENTER);
    in.poll(NO_TOUCH);
    in.clearInputPressedRecord();
    check(!in.isKeyPressed(Input::KEY_ENTER), "clearInputPressedRecord");
    in.injectKeyPress(-1);
    in.injectKeyPress(10000);
    in.poll(NO_TOUCH);
    checkStr(r.take(), "keyPressed 257 keyReleased 257", "keys out of range are ignored");

    // A listener that replaces the listeners while it is called (a state
    // switch): the new one doesn't get that event, but gets the next
    class Switcher : public Recorder {
    public:
        VitaInput *input = nullptr;
        Recorder *next = nullptr;
        void mouseClicked(int b, int x, int y, int n) override {
            Recorder::mouseClicked(b, x, y, n);
            input->removeAllListeners();
            input->addListener(next);
        }
    };
    Switcher first;
    Recorder second;
    first.input = &in;
    first.next = &second;
    in.removeAllListeners();
    in.addListener(&first);
    in.poll(touchAt(500, 500));
    in.poll(touchAt(500, 500));
    in.markRendered();
    in.poll(NO_TOUCH);
    in.poll(NO_TOUCH);
    checkStr(first.take(), "moved 300,300>500,500 pressed 0 500,500 released 0 500,500 clicked 0 500,500 x1",
             "switch: the first listener");
    checkStr(second.take(), "", "switch: the new listener doesn't get the click");
    in.poll(touchAt(504, 500));
    checkStr(second.take(), "moved 500,500>504,500", "switch: the new listener gets the next event");
    checkStr(first.take(), "", "switch: the old listener gets no more");
}

// ---- MainGame with the main menu, on a small ftl.dat

// The game's container on the PC: VitaInput, 1280x720, exit() as the Vita's
class Container : public xftl::sys::GameContainer {
public:
    explicit Container(MainGame &game) : game(game) {}

    MainGame &game;
    VitaInput in;
    int exits = 0;

    Input &input() override { return in; }
    int width() const override { return W; }
    int height() const override { return H; }
    void exit() override {
        exits++;
        game.shutdown();
        in.removeAllListeners();
    }
    void setCursor(const xftl::rendering::Cursor *) override {}

    // One frame, as VitaGameContainer's: the touch, the game's update and
    // render. What the input threw, or "".
    std::string frame(Graphics &g, const VitaInput::Touch &touch) {
        std::string thrown;
        try {
            in.poll(touch);
        } catch (const std::exception &e) {
            thrown = e.what();
        }
        if (exits)
            return thrown;
        game.update(*this, 1.0f / 60);
        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT);
        game.render(*this, g);
        in.markRendered();
        return thrown;
    }

    // A tap at a game position: the frames it takes. What it threw, or "".
    std::string tap(Graphics &g, int x, int y) {
        std::string thrown;
        for (const VitaInput::Touch &t : {touchAt(x, y), touchAt(x, y), NO_TOUCH, NO_TOUCH}) {
            std::string e = frame(g, t);
            if (thrown.empty())
                thrown = e;
        }
        return thrown;
    }
};

const std::vector<int> BACKGROUND = {0, 0, 128}, LOGO = {0, 160, 0}, OFF = {100, 100, 100}, ON = {250, 250, 250};
const int BUTTON_W = 100, BUTTON_H = 40;
// MainMenuState's layout
const int BUTTON_X = 1216 - BUTTON_W, FIRST_Y = 274, SPACING = 62;

void writeFtlDat(const fs::path &path) {
    auto png = [](const std::vector<int> &c, int w, int h) {
        std::vector<uint8_t> bytes = testpng::solidPng(w, h, c[0], c[1], c[2]);
        return std::string(bytes.begin(), bytes.end());
    };
    std::vector<testpkg::File> files = {
        {"img/main_menus/main_base2.png", png(BACKGROUND, 64, 64)},
        {"img/main_menus/main_FTL2.png", png(LOGO, 32, 16)},
    };
    for (const char *name : {"continue", "start", "tutorial", "stats", "options", "credits", "quit"}) {
        files.push_back({std::string("img/main_menus/") + name + "_off.png", png(OFF, BUTTON_W, BUTTON_H)});
        files.push_back({std::string("img/main_menus/") + name + "_on.png", png(ON, BUTTON_W, BUTTON_H)});
    }
    std::vector<uint8_t> bytes = testpkg::archive(files);
    std::ofstream(path, std::ios::binary).write(reinterpret_cast<const char *>(bytes.data()), bytes.size());
}

// A button's centre (multiples of 4: touchAt maps them back exactly)
int buttonY(int index) { return FIRST_Y + index * SPACING; }
const int CENTRE_X = BUTTON_X + 48;
int centreY(int index) { return buttonY(index) + 20; }

void mainMenu(const fs::path &dir) {
    PlatformSpecific::setBaseDir(dir);
    fs::path dat = dir / "ftl.dat";
    writeFtlDat(dat);
    setenv("XFTL_DATAFILE", dat.c_str(), 1);

    MainGame game({});
    Container c(game);
    Graphics g;
    g.markCurrentImageTransformSource();
    try {
        game.init(c);
    } catch (const std::exception &e) {
        std::printf("FAIL: init: %s\n", e.what());
        failures++;
        return;
    }
    const MainGame::GameState *menu = game.getCurrentState();
    check(dynamic_cast<const MainMenuState *>(menu) != nullptr, "init opens the main menu");
    check(game.datafile() != nullptr, "init loads the datafile");

    // Drawn: the background, the logo, the buttons (start first: no save)
    c.frame(g, NO_TOUCH);
    checkPixel(10, 10, BACKGROUND, "background");
    checkPixel(70, 10, {0, 0, 0}, "past the background");
    checkPixel(805 + 2, 62 + 2, LOGO, "logo");
    for (int i = 0; i < 6; i++)
        checkPixel(BUTTON_X + 2, buttonY(i) + 2, OFF, "button " + std::to_string(i));
    checkPixel(BUTTON_X - 2, buttonY(0) + 2, {0, 0, 0}, "left of the buttons");
    checkPixel(BUTTON_X + 2, buttonY(6) + 2, {0, 0, 0}, "no 7th button");

    // A finger on Start lights it up; Tutorial (no action) never does
    c.frame(g, touchAt(CENTRE_X, centreY(0)));
    checkPixel(BUTTON_X + 2, buttonY(0) + 2, ON, "start under the finger");
    c.frame(g, touchAt(CENTRE_X, centreY(1)));
    checkPixel(BUTTON_X + 2, buttonY(1) + 2, OFF, "tutorial under the finger");
    checkPixel(BUTTON_X + 2, buttonY(0) + 2, OFF, "start without the finger");
    c.frame(g, NO_TOUCH);
    c.frame(g, NO_TOUCH);

    // Start opens the hangar: not ported yet; the menu stays
    checkStr(c.tap(g, CENTRE_X, centreY(0)), "Not ported yet: the hangar (SelectShipState)", "tap start");
    check(game.getCurrentState() == menu, "after start: still the menu");
    checkStr(c.tap(g, CENTRE_X, centreY(1)), "", "tap tutorial: nothing");
    checkStr(c.tap(g, 600, 600), "", "tap elsewhere: nothing");
    check(c.exits == 0, "no exit yet");

    // With a saved run, Continue comes first: not ported yet either
    fs::create_directories(PlatformSpecific::INSTANCE().saveGamePath());
    fs::path save = PlatformSpecific::INSTANCE().saveGamePath() / "run-save.xml";
    std::ofstream(save) << "<run/>";
    check(game.hasRunSave(), "hasRunSave with run-save.xml");
    game.switchToMainMenu();
    check(game.getCurrentState() != menu, "switchToMainMenu: a new menu");
    menu = game.getCurrentState();
    c.frame(g, NO_TOUCH);
    checkPixel(BUTTON_X + 2, buttonY(6) + 2, OFF, "a 7th button with a save");
    checkStr(c.tap(g, CENTRE_X, centreY(0)), "Not ported yet: continuing a saved run", "tap continue");
    fs::remove(save);
    check(!game.hasRunSave(), "hasRunSave without a save");

    // Quit (the last button) exits
    checkStr(c.tap(g, CENTRE_X, centreY(6)), "", "tap quit");
    check(c.exits == 1, "quit exits the game");

    unsetenv("XFTL_DATAFILE");
}

// ---- Without ftl.dat: the datafile selection

void datafileSelect(const fs::path &dir) {
    PlatformSpecific::setBaseDir(dir);
    fs::create_directories(PlatformSpecific::INSTANCE().saveGamePath());

    MainGame game({});
    Container c(game);
    Graphics g;
    g.markCurrentImageTransformSource();
    try {
        game.init(c);
    } catch (const std::exception &e) {
        std::printf("FAIL: init without ftl.dat: %s\n", e.what());
        failures++;
        return;
    }
    check(dynamic_cast<const xftl::sys::DatafileSelectState *>(game.getCurrentState()) != nullptr,
          "init without ftl.dat opens the datafile selection");
    check(game.datafile() == nullptr, "no datafile");
    check(fs::exists(PlatformSpecific::INSTANCE().ftlDatPathFile()), "ftl-path.txt created");

    c.frame(g, NO_TOUCH);
    checkPixel(5, 5, {178, 178, 178}, "the selection's background");
    // Its text, in Roboto: something darker in the title's line
    bool text = false;
    for (int x = 30; x < 300 && !text; x++) {
        for (int y = 15; y < 35 && !text; y++)
            text = gltest::pixel(x, y, H)[0] < 100;
    }
    check(text, "the selection's title is drawn");
    checkStr(c.tap(g, 600, 600), "", "tap: nothing there");
    game.shutdown();
}

} // namespace

int main(int argc, char **argv) {
    if (argc < 2) {
        std::printf("usage: %s <resources folder>\n", argv[0]);
        return 2;
    }
    xftl::sys::XftlResources::opener = xftl::sys::XftlResources::directoryOpener(argv[1]);
    if (!gltest::initGL(W, H)) {
        std::printf("FAIL: no OpenGL ES context\n");
        return 1;
    }
    fs::path dir = fs::temp_directory_path() / ("mainmenu-test-" + std::to_string(getpid()));
    fs::remove_all(dir);
    fs::create_directories(dir / "menu");
    fs::create_directories(dir / "select");

    vitaInput();
    mainMenu(dir / "menu");
    datafileSelect(dir / "select");

    fs::remove_all(dir);
    return failures == 0 ? 0 : 1;
}
