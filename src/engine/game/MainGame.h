// Port of app/src/main/java/xyz/znix/xftl/game/MainGame.java (MainGame),
// ported up to the parent's commit in UPSTREAM_PORTED.
//
// Not ported yet: all but findFtlDat. In findFtlDat, the override by the Java
// system property xftl.datafile-path, which has no C++ counterpart: the
// override by the XFTL_DATAFILE environment variable stays.
#pragma once

#include <filesystem>
#include <optional>

namespace xftl::game {

class MainGame {
public:
    /**
     * Where ftl.dat is: XFTL_DATAFILE if it is set, otherwise the path
     * written in PlatformSpecific's ftlDatPathFile (ftl-path.txt), if it
     * names a file. nullopt when there is none: if ftl-path.txt doesn't
     * exist, it is created with a placeholder, so the user can find and edit
     * it (that fails, and is only reported on stderr, when its folder doesn't
     * exist).
     *
     * Throws std::runtime_error if ftl-path.txt exists but can't be read.
     */
    static std::optional<std::filesystem::path> findFtlDat();
};

} // namespace xftl::game
