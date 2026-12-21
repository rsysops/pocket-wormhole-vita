// The Vita's input (the engine's sys::Input), in the place of the parent's
// app/src/main/java/com/pocketwormhole/android/AndroidInput.kt: the front
// touch screen's first finger becomes the left mouse button, as Android's
// does, with the same timing:
// - a touch first moves the mouse there (mouseMoved), and presses it on the
//   next frame (mousePressed): the engine computes what's under the mouse
//   at the end of each update, so the press sees it;
// - the lift releases the button (mouseReleased), then clicks it
//   (mouseClicked) if the finger stayed within CLICK_SLOP of where it came
//   down, but only once a frame has been drawn since the press (the engine
//   computes click targets while drawing);
// - a finger moving past CLICK_SLOP drags (mouseDragged), and sends a press
//   still held back at once.
// Not done yet (step 6, docs/TODO.md): the long press as a right click, the
// second finger's scrolling, and the buttons and sticks beyond the keys the
// container injects.
//
// Pure C++, without the Vita's headers: VitaGameContainer reads the touch
// screen and gives it to poll(), once a frame; tests/vitainput checks it
// on the PC.
#pragma once

#include <vector>

#include "engine/sys/Input.h"

namespace vita {

class VitaInput : public xftl::sys::Input {
public:
    // The first finger on the front touch screen, in screen pixels (960x544)
    struct Touch {
        bool down = false;
        float x = 0, y = 0;
    };

    // The game's size, and where it sits on the 960x544 screen: scaled by
    // 0.75 to 960x540, 2 rows down (VitaGameContainer draws it there)
    static constexpr int GAME_W = 1280, GAME_H = 720;
    static constexpr int VIEW_Y = 2, VIEW_W = 960, VIEW_H = 540;

    // Tap-vs-drag slop, in game pixels (Android's)
    static constexpr int CLICK_SLOP = 10;

    // A screen position in game pixels (Kotlin's toInt: rounded towards 0)
    static int toGameX(float screenX) { return int(screenX * GAME_W / VIEW_W); }
    static int toGameY(float screenY) { return int((screenY - VIEW_Y) * GAME_H / VIEW_H); }

    /**
     * Once a frame, before the game's update: sends the events held back
     * from the earlier frames, the injected keys, then those of this touch
     * sample.
     */
    void poll(const Touch &touch);

    /** A frame has been drawn: a pending click may now be sent. */
    void markRendered() { pressRendered_ = true; }

    /** A key press and its release (a Vita button), sent at the next poll. */
    void injectKeyPress(int key, char c = 0);

    int mouseX() const override { return mouseX_; }
    int mouseY() const override { return mouseY_; }
    bool isMouseButtonDown(int button) const override;
    bool isKeyPressed(int key) override;
    bool isKeyDown(int) const override { return false; }
    void addListener(slick::InputListener *listener) override;
    void removeAllListeners() override;
    void clearInputPressedRecord() override;

private:
    static constexpr int KEY_LAST = 348; // GLFW_KEY_LAST

    // By index, as Android's iterate: a listener may replace the listeners
    // (a state switch) while they are being called
    template <class F> void eachMouse(F f) {
        for (size_t i = 0; i < mouseListeners_.size(); i++)
            f(*mouseListeners_[i]);
    }
    template <class F> void eachKey(F f) {
        for (size_t i = 0; i < keyListeners_.size(); i++)
            f(*keyListeners_[i]);
    }

    void sendHeldPress();
    void moveTo(int x, int y);

    int mouseX_ = 0, mouseY_ = 0;
    int clickX_ = 0, clickY_ = 0;
    bool buttonsDown_[3] = {};
    bool pendingKeyPresses_[KEY_LAST + 1] = {};

    std::vector<slick::InputListener *> keyListeners_;
    std::vector<slick::InputListener *> mouseListeners_;

    struct KeyPress {
        int key;
        char c;
    };
    std::vector<KeyPress> injectedKeys_;

    bool touching_ = false;
    // The finger moved past CLICK_SLOP since it came down
    bool dragging_ = false;
    // The press of a new touch, sent at the next poll
    bool pressHeld_ = false;
    // The finger lifted: the release (and the click, if releaseIsClick_)
    // wait for a frame drawn since the press
    bool releasePending_ = false;
    bool releaseIsClick_ = false;
    bool pressRendered_ = true;
};

} // namespace vita
