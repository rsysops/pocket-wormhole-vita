#include "engine/sys/PlatformSpecific.h"

#include "engine/game/SaveProfile.h"

namespace xftl::sys {

std::filesystem::path PlatformSpecific::saveProfilePath() const {
    return saveGamePath() / game::SaveProfile::PROFILE_NAME;
}

PlatformSpecific &PlatformSpecific::INSTANCE() { return VitaPlatform::instance(); }

void PlatformSpecific::setBaseDir(const std::filesystem::path &path) { VitaPlatform::instance().baseDir = path; }

VitaPlatform &VitaPlatform::instance() {
    static VitaPlatform platform;
    return platform;
}

} // namespace xftl::sys
