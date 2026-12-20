// Port of app/src/main/java/xyz/znix/xftl/game/SaveProfile.kt (SaveProfile),
// ported up to the parent's commit in UPSTREAM_PORTED.
//
// Not ported yet: all but the companion object's PROFILE_NAME, which
// sys/PlatformSpecific needs.
#pragma once

namespace xftl::game {

class SaveProfile {
public:
    static constexpr const char *PROFILE_NAME = "save-profile.xml";
};

} // namespace xftl::game
