// Port of app/src/main/java/xyz/znix/xftl/AnimationSpec.kt (AnimationSpec),
// ported up to the parent's commit in UPSTREAM_PORTED.
//
// Not ported yet: startSingle, startLooping and spriteAt(game, i), which
// need InGameState (game/) and FTLAnimation.
#pragma once

#include <memory>
#include <string>

#include "engine/Animations.h"

namespace xftl {

class AnimationSpec {
public:
    AnimationSpec(std::shared_ptr<SpriteSheetSpec> sheet, std::string name, int x, int y, int length, float time)
        : sheet(std::move(sheet)), name(std::move(name)), x(x), y(y), length(length), time(time) {}

    // Read-only in Kotlin (val)
    std::shared_ptr<SpriteSheetSpec> sheet;
    std::string name;
    int x, y;
    int length;
    // Per frame, in seconds
    float time;

    float totalTime() const { return time * float(length); }
};

} // namespace xftl
