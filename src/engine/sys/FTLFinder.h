// Port of app/src/main/java/xyz/znix/xftl/sys/FTLFinder.kt (FTLFinder),
// ported up to the parent's commit in UPSTREAM_PORTED.
//
// "~" is $HOME (Java's user.home), and the platform is never macOS: on the
// Vita, none of these paths exist.
#pragma once

#include <filesystem>
#include <optional>
#include <vector>

namespace xftl::sys {

/**
 * Searches for FTL installations.
 */
class FTLFinder {
public:
    static std::vector<std::filesystem::path> findInstallations();

    static std::optional<std::filesystem::path> findRunningInstance();

private:
    static std::vector<std::filesystem::path> findSteam();
    static std::vector<std::filesystem::path> searchSteamVDF(const std::filesystem::path &vdf);
};

} // namespace xftl::sys
