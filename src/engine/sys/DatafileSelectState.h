// Port of app/src/main/java/xyz/znix/xftl/sys/DatafileSelectState.kt
// (DatafileSelectState), ported up to the parent's commit in
// UPSTREAM_PORTED.
//
// The scan for a running FTL, on a thread every 3 s in Kotlin, runs on the
// game's thread: PlatformSpecific's findRunningInstanceDat answers at once
// on the Vita (there's no FTL running beside it).
#pragma once

#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "engine/SILFontLoader.h"
#include "engine/Translator.h"
#include "engine/game/MainGame.h"
#include "engine/sys/ResourceContext.h"

namespace xftl::sys {

class DatafileSelectState : public game::MainGame::GameState {
public:
    explicit DatafileSelectState(game::MainGame &game) : game_(game) {}

    // Throws std::runtime_error if the engine's font or strings are missing
    void init(GameContainer &container) override;
    void update(GameContainer &container, float delta) override;
    void render(GameContainer &container, rendering::Graphics &g) override;
    void mouseClicked(int button, int x, int y, int clickCount) override;
    void shutdown() override;

private:
    int getOptionY(int index) const { return optionBaseY_ + 30 * index; }

    game::MainGame &game_;
    ResourceContext context_;

    std::unique_ptr<SILFontLoader> font_;
    std::unique_ptr<Translator> translator_;

    std::vector<std::filesystem::path> baseOptions_;
    std::vector<std::filesystem::path> options_;

    static constexpr int optionX_ = 60;
    int optionBaseY_ = 0;
    int optionWidth_ = 0;
    static constexpr int optionHeight_ = 25;

    std::optional<int> hoveredOption_;

    std::vector<std::string> descriptionLines_;

    float timeToProcessScan_ = 0.0f;
};

} // namespace xftl::sys
