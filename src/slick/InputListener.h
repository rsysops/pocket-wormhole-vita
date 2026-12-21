// Port of app/src/main/java/org/newdawn/slick/InputListener.java,
// ControlledInputReciever.java, KeyListener.java, MouseListener.java,
// Input.java and SlickException.java, ported up to the parent's commit in
// UPSTREAM_PORTED.
//
// KeyListener and MouseListener only mark what a listener wants: the
// parent's Input sends key events to the KeyListeners and mouse events to
// the MouseListeners. In C++, a listener says so with wantsKeys() and
// wantsMouse() (Kotlin's "is KeyListener", "is MouseListener").
#pragma once

#include <stdexcept>

namespace slick {

// Stub of Slick's Input class. On Android, input is managed by the engine's
// own xyz.znix.xftl.sys.Input; this exists only for API compatibility.
class Input {};

class SlickException : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class ControlledInputReciever {
public:
    virtual ~ControlledInputReciever() = default;

    virtual void setInput(Input *input) = 0;
    virtual bool isAcceptingInput() = 0;
    virtual void inputStarted() = 0;
    virtual void inputEnded() = 0;
};

class InputListener : public ControlledInputReciever {
public:
    virtual void keyPressed(int key, char c) = 0;
    virtual void keyReleased(int key, char c) = 0;
    virtual void mouseMoved(int oldx, int oldy, int newx, int newy) = 0;
    virtual void mouseDragged(int oldx, int oldy, int newx, int newy) = 0;
    virtual void mouseClicked(int button, int x, int y, int clickCount) = 0;
    virtual void mousePressed(int button, int x, int y) = 0;
    virtual void mouseReleased(int button, int x, int y) = 0;
    virtual void mouseWheelMoved(int change) = 0;
    virtual void controllerLeftPressed(int controller) = 0;
    virtual void controllerLeftReleased(int controller) = 0;
    virtual void controllerRightPressed(int controller) = 0;
    virtual void controllerRightReleased(int controller) = 0;
    virtual void controllerUpPressed(int controller) = 0;
    virtual void controllerUpReleased(int controller) = 0;
    virtual void controllerDownPressed(int controller) = 0;
    virtual void controllerDownReleased(int controller) = 0;
    virtual void controllerButtonPressed(int controller, int button) = 0;
    virtual void controllerButtonReleased(int controller, int button) = 0;

    // Kotlin's "is KeyListener" and "is MouseListener"
    virtual bool wantsKeys() const { return false; }
    virtual bool wantsMouse() const { return false; }
};

class KeyListener : public virtual InputListener {
public:
    bool wantsKeys() const override { return true; }
};

class MouseListener : public virtual InputListener {
public:
    bool wantsMouse() const override { return true; }
};

} // namespace slick
