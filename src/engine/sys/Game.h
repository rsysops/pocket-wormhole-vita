// Port of app/src/main/java/xyz/znix/xftl/sys/Game.java (Game), ported up
// to the parent's commit in UPSTREAM_PORTED.
//
// Slick's SlickException is slick::SlickException; any exception may come
// out of these, as Kotlin's unchecked ones do.
#pragma once

#include <string>

namespace xftl::rendering {
class Graphics;
}

namespace xftl::sys {

class GameContainer;

// Modified for XFTL, came from Slick

/**
 * The main game interface that should be implemented by any game being developed
 * using the container system. There will be some utility type sub-classes as development
 * continues.
 */
class Game {
public:
    virtual ~Game() = default;

    /**
     * Initialise the game. This can be used to load static resources. It's called
     * before the game loop starts
     */
    virtual void init(GameContainer &container) = 0;

    /**
     * Called when the game is being shut down, after the last render.
     *
     * This is when native resources should be deallocated.
     */
    virtual void shutdown() = 0;

    /**
     * Update the game logic here. No rendering should take place in this method
     * though it won't do any harm.
     *
     * @param delta The amount of time that's passed since last update in seconds
     */
    virtual void update(GameContainer &container, float delta) = 0;

    /**
     * Render the game's screen here.
     */
    virtual void render(GameContainer &container, rendering::Graphics &g) = 0;

    /**
     * Get the title of this game
     */
    virtual std::string getTitle() const = 0;
};

} // namespace xftl::sys
