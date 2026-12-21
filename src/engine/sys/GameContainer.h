// Port of app/src/main/java/xyz/znix/xftl/sys/GameContainer.kt
// (GameContainer), ported up to the parent's commit in UPSTREAM_PORTED.
// The Vita's is src/vita/VitaGameContainer (Android's: AndroidGameContainer).
#pragma once

namespace xftl::rendering {
class Cursor; // not ported yet
}

namespace xftl::sys {

class Input;

class GameContainer {
public:
    virtual ~GameContainer() = default;

    virtual Input &input() = 0;
    virtual int width() const = 0;
    virtual int height() const = 0;

    virtual void exit() = 0;

    /**
     * Switch to the given cursor image, or the default image if [cursor]
     * is null.
     */
    virtual void setCursor(const rendering::Cursor *cursor) = 0;
};

} // namespace xftl::sys
