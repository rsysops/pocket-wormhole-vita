// The Vita's game container (the engine's sys::GameContainer), in the place
// of the parent's app/src/main/java/com/pocketwormhole/android/
// AndroidGameContainer.kt: it runs the game (MainGame) frame by frame, in
// the game's 1280x720, scaled to the 960x544 screen.
//
// Each frame, as Android's: the input (VitaInput), the game's update, then
// its render; an exception in one of them is logged and the game goes on
// (an exception in the game's init ends the app). The buttons, for now:
// CIRCLE is ESCAPE (Android's back button).
//
// The game draws into a 1280x720 texture, which is then drawn at 0.75,
// filtered (linear), 2 rows down: every pixel of the game's art counts,
// like Android's drawing at its screen's size. (Drawing straight to the
// screen through a 960x540 viewport, compared on 2026-12-21, drops a pixel
// in four: uneven letters, jagged lines. It stays only for a framebuffer
// that can't be made.) VitaInput maps the touch screen to that place.
//
// Not ported (Android only): the letterbox buttons, the auto-pause on focus
// loss, and the EGL context's loss.
#pragma once

#include <memory>
#include <optional>
#include <string>

#include "VitaInput.h"
#include "engine/rendering/Graphics.h"
#include "engine/rendering/Image.h"
#include "engine/sys/GameContainer.h"

namespace xftl::game {
class MainGame;
}

namespace vita {

class VitaGameContainer : public xftl::sys::GameContainer {
public:
    // vitaGL must be ready, with its base state set (main.cpp)
    explicit VitaGameContainer(xftl::game::MainGame &game);
    ~VitaGameContainer() override;

    /**
     * The game's init, then its frames until it exits. False if its init
     * threw (logged).
     */
    bool run();

    xftl::sys::Input &input() override { return input_; }
    int width() const override { return VitaInput::GAME_W; }
    int height() const override { return VitaInput::GAME_H; }

    // Shuts the game down; run() returns before the next update
    void exit() override;

    // No cursor on the Vita
    void setCursor(const xftl::rendering::Cursor *) override {}

private:
    static constexpr int SCREEN_W = 960, SCREEN_H = 544;

    void frame(float delta);
    void readButtons();
    void render();
    bool createTexture();
    void logStateChange();

    // An exception's message, logged unless it is the same as the last one
    // and came less than a second after it (then counted: a frame's
    // exception comes back every frame)
    void logException(const char *where, const std::exception &e);
    void flushRepeats();

    xftl::game::MainGame &game_;
    VitaInput input_;
    xftl::rendering::Graphics g_;
    bool running_ = true;

    // The texture the game draws into, and its framebuffer (none: the game
    // draws to the screen)
    unsigned framebuffer_ = 0, depthStencil_ = 0;
    std::optional<xftl::rendering::Image> target_;

    unsigned previousButtons_ = 0;
    bool touching_ = false; // a finger was down last frame (for the log)
    const void *loggedState_ = nullptr;

    std::string lastException_;
    double lastExceptionTime_ = 0;
    unsigned repeats_ = 0;
};

} // namespace vita
