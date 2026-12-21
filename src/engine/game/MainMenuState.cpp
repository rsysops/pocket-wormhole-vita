// Port of app/src/main/java/xyz/znix/xftl/game/MainMenuState.kt, ported up
// to the parent's commit in UPSTREAM_PORTED.
#include "engine/game/MainMenuState.h"

#include <stdexcept>

#include "engine/Datafile.h"
#include "engine/sys/GameContainer.h"
#include "engine/sys/Input.h"

namespace xftl::game {

MainMenuState::MainMenuState(MainGame &main, std::shared_ptr<Datafile> datafile)
    : main_(main), datafile_(std::move(datafile)), background_(getImg("img/main_menus/main_base2.png")),
      logo_(getImg("img/main_menus/main_FTL2.png")) {
    int y = firstButtonY;

    // 'Continue' only exists if there's a saved run to go back to.
    if (main_.hasRunSave()) {
        buttons_.push_back(makeButton("continue", y, [this] { main_.continueSavedRun(); }));
        y += buttonSpacing;
    }

    buttons_.push_back(makeButton("start", y, [this] { main_.switchToShipSelect(); }));
    y += buttonSpacing;

    // These screens don't exist yet - draw them like vanilla, but they
    // don't do anything when clicked.
    for (const char *name : {"tutorial", "stats", "options", "credits"}) {
        buttons_.push_back(makeButton(name, y));
        y += buttonSpacing;
    }

    buttons_.push_back(makeButton("quit", y, [this] { main_.exitGame(); }));
}

void MainMenuState::shutdown() { resourceContext_.freeAll(); }

void MainMenuState::update(sys::GameContainer &container, float) {
    mouseX_ = container.input().mouseX();
    mouseY_ = container.input().mouseY();

    // (Not ported yet: the title music, started here and pumped every frame)
}

void MainMenuState::render(sys::GameContainer &, rendering::Graphics &g) {
    background_.draw(0.0f, 0.0f);
    logo_.draw(float(LOGO_X), float(LOGO_Y));

    for (MenuButton &button : buttons_)
        button.draw(g, mouseX_, mouseY_);
}

void MainMenuState::mouseClicked(int button, int x, int y, int) {
    if (button != sys::Input::MOUSE_LEFT_BUTTON)
        return;

    for (MenuButton &b : buttons_) {
        if (b.contains(x, y) && b.action) {
            // A copy: the action may replace this state (see MainGame.h)
            std::function<void()> action = b.action;
            action();
            return;
        }
    }
}

MainMenuState::MenuButton MainMenuState::makeButton(const std::string &name, int y, std::function<void()> action) {
    // The buttons are right-aligned, like vanilla.
    rendering::Image image = getImg("img/main_menus/" + name + "_off.png");
    int x = buttonsRightX - image.width;
    rendering::Image hovered = getImg("img/main_menus/" + name + "_on.png");
    return MenuButton(image, hovered, x, y, std::move(action));
}

rendering::Image MainMenuState::getImg(const std::string &path) {
    auto it = images_.find(path);
    if (it != images_.end())
        return it->second;

    const FTLFile *file = datafile_->getOrNull(path);
    if (!file)
        throw std::runtime_error("Missing main menu image '" + path + "'");
    rendering::Image img = datafile_->readImage(resourceContext_, *file);
    images_.emplace(path, img);
    return img;
}

bool MainMenuState::MenuButton::contains(int px, int py) const {
    return px >= x && px < x + image.width && py >= y && py < y + image.height;
}

void MainMenuState::MenuButton::draw(rendering::Graphics &, int mouseX, int mouseY) {
    // Buttons without an action never light up.
    rendering::Image &img = (action && contains(mouseX, mouseY)) ? hovered : image;
    img.draw(float(x), float(y));
}

} // namespace xftl::game
