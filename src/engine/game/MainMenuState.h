// Port of app/src/main/java/xyz/znix/xftl/game/MainMenuState.kt
// (MainMenuState), ported up to the parent's commit in UPSTREAM_PORTED.
//
// Not ported yet: the title music (the sound, step 7). Continue and Start
// call MainGame's continueSavedRun and switchToShipSelect, not ported yet
// either: they throw std::logic_error.
#pragma once

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "engine/game/MainGame.h"
#include "engine/rendering/Image.h"
#include "engine/sys/ResourceContext.h"

namespace xftl {
class Datafile;
}

namespace xftl::game {

/**
 * The game's title screen, shown when the game opens (issue #2).
 *
 * Vanilla-look layout: the logo in the top-right and a column of menu
 * buttons under it, right-aligned. 'Continue' only appears when there's a
 * saved run to resume; the screens we don't implement yet (tutorial, stats,
 * options, credits) are drawn like vanilla but do nothing.
 */
class MainMenuState : public MainGame::GameState {
public:
    // Throws std::runtime_error if one of its images isn't in the datafile
    MainMenuState(MainGame &main, std::shared_ptr<Datafile> datafile);

    void shutdown() override;
    void update(sys::GameContainer &container, float delta) override;
    void render(sys::GameContainer &container, rendering::Graphics &g) override;
    void mouseClicked(int button, int x, int y, int clickCount) override;

private:
    class MenuButton {
    public:
        MenuButton(rendering::Image image, rendering::Image hovered, int x, int y, std::function<void()> action)
            : image(std::move(image)), hovered(std::move(hovered)), x(x), y(y), action(std::move(action)) {}

        rendering::Image image;
        rendering::Image hovered;
        int x;
        int y;
        // Empty: the button does nothing (Kotlin's null)
        std::function<void()> action;

        bool contains(int px, int py) const;
        void draw(rendering::Graphics &g, int mouseX, int mouseY);
    };

    MenuButton makeButton(const std::string &name, int y, std::function<void()> action = nullptr);
    rendering::Image getImg(const std::string &path);

    MainGame &main_;
    std::shared_ptr<Datafile> datafile_;

    sys::ResourceContext resourceContext_;
    std::unordered_map<std::string, rendering::Image> images_;

    rendering::Image background_;
    rendering::Image logo_;

    std::vector<MenuButton> buttons_;

    // All the buttons share a right edge (under the logo), and are stacked
    // one image-height apart - the images include their own visual padding.
    static constexpr int buttonsRightX = 1216;
    static constexpr int firstButtonY = 274;
    static constexpr int buttonSpacing = 62;

    int mouseX_ = 0;
    int mouseY_ = 0;

    static constexpr int LOGO_X = 805;
    static constexpr int LOGO_Y = 62;
};

} // namespace xftl::game
