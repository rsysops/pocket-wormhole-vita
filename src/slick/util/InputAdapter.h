// Port of app/src/main/java/org/newdawn/slick/util/InputAdapter.java
// (InputAdapter), ported up to the parent's commit in UPSTREAM_PORTED.
#pragma once

#include "slick/InputListener.h"

namespace slick::util {

// Every event ignored: a listener overrides the ones it wants
class InputAdapter : public KeyListener, public MouseListener {
public:
    void setInput(Input *) override {}
    bool isAcceptingInput() override { return true; }
    void inputStarted() override {}
    void inputEnded() override {}
    void keyPressed(int, char) override {}
    void keyReleased(int, char) override {}
    void mouseMoved(int, int, int, int) override {}
    void mouseDragged(int, int, int, int) override {}
    void mouseClicked(int, int, int, int) override {}
    void mousePressed(int, int, int) override {}
    void mouseReleased(int, int, int) override {}
    void mouseWheelMoved(int) override {}
    void controllerLeftPressed(int) override {}
    void controllerLeftReleased(int) override {}
    void controllerRightPressed(int) override {}
    void controllerRightReleased(int) override {}
    void controllerUpPressed(int) override {}
    void controllerUpReleased(int) override {}
    void controllerDownPressed(int) override {}
    void controllerDownReleased(int) override {}
    void controllerButtonPressed(int, int) override {}
    void controllerButtonReleased(int, int) override {}
};

} // namespace slick::util
