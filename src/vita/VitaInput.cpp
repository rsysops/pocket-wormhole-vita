#include "VitaInput.h"

namespace vita {

void VitaInput::poll(const Touch &touch) {
    using slick::InputListener;

    // The release (and click) of a lifted finger, once a frame has been
    // drawn since its press
    if (releasePending_ && buttonsDown_[MOUSE_LEFT_BUTTON] && pressRendered_) {
        releasePending_ = false;
        buttonsDown_[MOUSE_LEFT_BUTTON] = false;
        bool click = releaseIsClick_;
        eachMouse([&](InputListener &l) { l.mouseReleased(MOUSE_LEFT_BUTTON, mouseX_, mouseY_); });
        if (click)
            eachMouse([&](InputListener &l) { l.mouseClicked(MOUSE_LEFT_BUTTON, mouseX_, mouseY_, 1); });
    }

    // Keys, as Android's injectKeyPress: pressed then released
    std::vector<KeyPress> keys;
    keys.swap(injectedKeys_);
    for (const KeyPress &k : keys) {
        pendingKeyPresses_[k.key] = true;
        eachKey([&](InputListener &l) { l.keyPressed(k.key, k.c); });
        eachKey([&](InputListener &l) { l.keyReleased(k.key, 0); });
    }

    // The press held back from the previous frame
    if (pressHeld_)
        sendHeldPress();

    int x = toGameX(touch.x), y = toGameY(touch.y);
    if (touch.down && !touching_) {
        // A new touch. A previous gesture whose release wasn't sent yet is
        // dropped, as Android does (a stuck button would let later clicks
        // fire against stale hover).
        releasePending_ = false;
        buttonsDown_[MOUSE_LEFT_BUTTON] = false;

        // A move first, then the press at the next poll
        clickX_ = x;
        clickY_ = y;
        dragging_ = false;
        moveTo(x, y);
        pressHeld_ = true;
    } else if (touch.down) {
        if (!dragging_) {
            int dx = x - clickX_, dy = y - clickY_;
            if (dx * dx + dy * dy > CLICK_SLOP * CLICK_SLOP) {
                // A drag starts: a press still held is sent at once
                // (hover doesn't matter for drags, latency does)
                dragging_ = true;
                if (pressHeld_)
                    sendHeldPress();
            }
        }
        moveTo(x, y);
    } else if (touching_) {
        // The finger lifted, where it last was (the Vita reports no place
        // for a lift)
        int dx = mouseX_ - clickX_, dy = mouseY_ - clickY_;
        releasePending_ = true;
        releaseIsClick_ = dx * dx + dy * dy <= CLICK_SLOP * CLICK_SLOP;
    }
    touching_ = touch.down;
}

void VitaInput::sendHeldPress() {
    pressHeld_ = false;
    buttonsDown_[MOUSE_LEFT_BUTTON] = true;
    pressRendered_ = false;
    eachMouse([&](slick::InputListener &l) { l.mousePressed(MOUSE_LEFT_BUTTON, mouseX_, mouseY_); });
}

void VitaInput::moveTo(int x, int y) {
    if (x == mouseX_ && y == mouseY_)
        return;
    int lastX = mouseX_, lastY = mouseY_;
    mouseX_ = x;
    mouseY_ = y;
    bool dragging = buttonsDown_[MOUSE_LEFT_BUTTON];
    eachMouse([&](slick::InputListener &l) {
        if (dragging)
            l.mouseDragged(lastX, lastY, x, y);
        else
            l.mouseMoved(lastX, lastY, x, y);
    });
}

void VitaInput::injectKeyPress(int key, char c) {
    if (key < 0 || key > KEY_LAST)
        return;
    injectedKeys_.push_back({key, c});
}

bool VitaInput::isMouseButtonDown(int button) const { return button >= 0 && button < 3 && buttonsDown_[button]; }

bool VitaInput::isKeyPressed(int key) {
    if (key < 0 || key > KEY_LAST)
        return false;
    bool old = pendingKeyPresses_[key];
    pendingKeyPresses_[key] = false;
    return old;
}

void VitaInput::addListener(slick::InputListener *listener) {
    if (listener->wantsKeys())
        keyListeners_.push_back(listener);
    if (listener->wantsMouse())
        mouseListeners_.push_back(listener);
}

void VitaInput::removeAllListeners() {
    keyListeners_.clear();
    mouseListeners_.clear();
}

void VitaInput::clearInputPressedRecord() {
    for (bool &pressed : pendingKeyPresses_)
        pressed = false;
}

} // namespace vita
