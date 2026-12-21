// Port of app/src/main/java/xyz/znix/xftl/sys/DatafileSelectState.kt, ported
// up to the parent's commit in UPSTREAM_PORTED.
#include "engine/sys/DatafileSelectState.h"

#include <cstdio>
#include <fstream>
#include <stdexcept>

#include "engine/Utils.h"
#include "engine/rendering/Colour.h"
#include "engine/rendering/Graphics.h"
#include "engine/sys/FTLFinder.h"
#include "engine/sys/GameContainer.h"
#include "engine/sys/Input.h"
#include "engine/sys/PlatformSpecific.h"
#include "engine/sys/XftlResources.h"

namespace xftl::sys {

using rendering::Colour;

void DatafileSelectState::init(GameContainer &) {
    // Use a badly-converted copy of the Roboto font, since we can't access
    // FTL fonts until we select ftl.dat.
    // Note the font is 1px too high above the baseline, but that doesn't matter.
    std::optional<std::vector<uint8_t>> fontData = XftlResources::open("baked/roboto.font");
    if (!fontData)
        throw std::runtime_error("Missing resource baked/roboto.font");
    font_ = std::make_unique<SILFontLoader>(context_, nullptr, *fontData);

    translator_ = std::make_unique<Translator>("assets/lang/en.xml");

    baseOptions_ = FTLFinder::findInstallations();
    options_ = baseOptions_;

    std::string description = replaceArg((*translator_)["xftl_select_datafile_desc"],
                                         PlatformSpecific::INSTANCE().ftlDatPathFile().string());
    descriptionLines_ = font_->wrapString(description, 500);
}

void DatafileSelectState::update(GameContainer &, float delta) {
    // Every 3 seconds, check if FTL is running - and if so, grab its path
    // to ftl.dat.
    timeToProcessScan_ -= delta;
    if (timeToProcessScan_ > 0)
        return;
    timeToProcessScan_ = 3.0f;

    std::printf("Scanning for FTL processes, to find their ftl.dat path\n");
    std::optional<std::filesystem::path> scanResult = FTLFinder::findRunningInstance();

    options_ = baseOptions_;
    if (scanResult)
        options_.push_back(*scanResult);
}

void DatafileSelectState::render(GameContainer &container, rendering::Graphics &g) {
    g.clear(Colour::lightGray);
    Input &input = container.input();

    std::string title = (*translator_)["xftl_select_datafile_title"];
    std::string notFound = (*translator_)["xftl_select_datafile_not_found"];

    int y = 30;
    font_->drawString(30.0f, float(y), title, Colour::black);
    y += 50;

    for (const std::string &line : descriptionLines_) {
        font_->drawString(70.0f, float(y), line, Colour::black);
        y += 20;
    }

    y += 30;

    g.colour = Colour::black;
    g.drawLine(50, y, 530, y);
    y += 40;

    if (options_.empty()) {
        font_->drawString(70.0f, float(y), notFound, Colour::black);
        return;
    }

    hoveredOption_ = std::nullopt;
    optionBaseY_ = y;
    optionWidth_ = container.width() - optionX_ - 50;
    for (int index = 0; index < int(options_.size()); index++) {
        int optY = getOptionY(index);

        bool hover = input.mouseX() >= optionX_ && input.mouseX() <= optionX_ + optionWidth_ &&
                     input.mouseY() >= optY && input.mouseY() <= optY + optionHeight_;
        if (hover)
            hoveredOption_ = index;

        g.colour = hover ? Colour::white : Colour::lightGray;
        g.fillRect(optionX_, optY, optionWidth_, optionHeight_);
        g.colour = Colour::black;
        g.drawRect(optionX_, optY, optionWidth_ - 1, optionHeight_ - 1);

        font_->drawString(float(optionX_ + 5), float(optY + 18), options_[size_t(index)].string(), Colour::black);
    }
}

void DatafileSelectState::mouseClicked(int button, int, int, int clickCount) {
    if (button != Input::MOUSE_LEFT_BUTTON)
        return;
    if (clickCount != 1)
        return;

    if (!hoveredOption_)
        return;
    std::string selected = options_[size_t(*hoveredOption_)].string();

    std::ofstream out(PlatformSpecific::INSTANCE().ftlDatPathFile(), std::ios::binary | std::ios::trunc);
    if (!out || !(out << selected))
        throw std::runtime_error("Can't write " + PlatformSpecific::INSTANCE().ftlDatPathFile().string());
    out.close();

    game_.switchToShipSelect();
}

void DatafileSelectState::shutdown() { context_.freeAll(); }

} // namespace xftl::sys
