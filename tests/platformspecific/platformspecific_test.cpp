// Checks src/engine/sys/PlatformSpecific: see run.sh.
#include "engine/sys/PlatformSpecific.h"

#include <cstdio>
#include <string>

using xftl::sys::PlatformSpecific;
using xftl::sys::VitaPlatform;

namespace {

int failures = 0;

void check(bool ok, const char *what) {
    if (!ok) {
        std::printf("FAIL: %s\n", what);
        failures++;
    }
}

void checkPath(const std::filesystem::path &got, const std::string &want, const char *what) {
    if (got.generic_string() != want) {
        std::printf("FAIL: %s: got \"%s\", want \"%s\"\n", what, got.generic_string().c_str(), want.c_str());
        failures++;
    }
}

} // namespace

int main() {
    PlatformSpecific &platform = PlatformSpecific::INSTANCE();
    check(&platform == &VitaPlatform::instance(), "INSTANCE is VitaPlatform");
    check(&PlatformSpecific::INSTANCE() == &platform, "INSTANCE is always the same");

    // The Vita's defaults
    checkPath(VitaPlatform::instance().baseDir, "ux0:data/pocketwormhole", "baseDir");
    checkPath(platform.saveGamePath(), "ux0:data/pocketwormhole/ProjectWormhole", "saveGamePath");
    checkPath(platform.saveProfilePath(), "ux0:data/pocketwormhole/ProjectWormhole/save-profile.xml",
              "saveProfilePath");
    checkPath(platform.modsDirectory(), "ux0:data/pocketwormhole/ProjectWormhole/mods", "modsDirectory");
    checkPath(platform.ftlDatPathFile(), "ux0:data/pocketwormhole/ProjectWormhole/ftl-path.txt", "ftlDatPathFile");
    checkPath(platform.xmlCacheDirectory(), "ux0:data/pocketwormhole/ProjectWormhole/mod-xml-cache",
              "xmlCacheDirectory");

    check(platform.isTouchUi(), "isTouchUi");
    check(platform.saveTransfer() == nullptr, "no saveTransfer");
    check(!platform.findRunningInstanceDat().has_value(), "no findRunningInstanceDat");

    // setBaseDir moves every path
    PlatformSpecific::setBaseDir("/tmp/pw-test");
    checkPath(VitaPlatform::instance().baseDir, "/tmp/pw-test", "baseDir after setBaseDir");
    checkPath(platform.saveGamePath(), "/tmp/pw-test/ProjectWormhole", "saveGamePath after setBaseDir");
    checkPath(platform.saveProfilePath(), "/tmp/pw-test/ProjectWormhole/save-profile.xml",
              "saveProfilePath after setBaseDir");
    checkPath(platform.modsDirectory(), "/tmp/pw-test/ProjectWormhole/mods", "modsDirectory after setBaseDir");

    PlatformSpecific::setBaseDir(".");
    checkPath(platform.saveGamePath(), "./ProjectWormhole", "saveGamePath with base \".\"");

    return failures ? 1 : 0;
}
