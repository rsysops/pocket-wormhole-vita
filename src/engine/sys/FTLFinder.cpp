// Port of app/src/main/java/xyz/znix/xftl/sys/FTLFinder.kt, ported up to the
// parent's commit in UPSTREAM_PORTED.
#include "engine/sys/FTLFinder.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>

#include "engine/sys/PlatformSpecific.h"

namespace xftl::sys {

namespace {

const char *const STEAM_LOCATIONS[] = {
    "C:\\Program Files (x86)\\Steam\\SteamApps\\libraryfolders.vdf",
    "~/.local/share/Steam/steamapps/libraryfolders.vdf",
    // TODO apparently there's a different location for new Linux installs?
    "~/Library/Application Support/Steam/steamapps/libraryfolders.vdf",
};

const char *const EPIC_LOCATION = "C:\\Program Files\\Epic Games\\FasterThanLight\\ftl.dat";

// Kotlin's matches() of "\\s*\"path\"\\s+\"([^\"]*)\"\\s*" on the whole line,
// by hand: std::regex is slow and big, and GCC 13 warns inside it. \s is
// Java's: space, \t, \n, \x0B, \f, \r.
bool isSpace(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\x0B' || c == '\f' || c == '\r'; }

std::optional<std::string> matchVdfPath(const std::string &line) {
    size_t i = 0, n = line.size();
    auto skipSpaces = [&] {
        size_t start = i;
        while (i < n && isSpace(line[i]))
            i++;
        return i - start;
    };
    skipSpaces();
    static const std::string KEY = "\"path\"";
    if (line.compare(i, KEY.size(), KEY) != 0)
        return std::nullopt;
    i += KEY.size();
    if (skipSpaces() == 0 || i >= n || line[i] != '"')
        return std::nullopt;
    size_t end = line.find('"', i + 1);
    if (end == std::string::npos)
        return std::nullopt;
    std::string path = line.substr(i + 1, end - i - 1);
    i = end + 1;
    skipSpaces();
    if (i != n)
        return std::nullopt;
    return path;
}

bool isRegularFile(const std::filesystem::path &path) {
    std::error_code error;
    return std::filesystem::is_regular_file(path, error);
}

} // namespace

std::vector<std::filesystem::path> FTLFinder::findInstallations() {
    std::vector<std::filesystem::path> results = findSteam();

    if (isRegularFile(EPIC_LOCATION))
        results.push_back(EPIC_LOCATION);

    return results;
}

std::optional<std::filesystem::path> FTLFinder::findRunningInstance() {
    return PlatformSpecific::INSTANCE().findRunningInstanceDat();
}

std::vector<std::filesystem::path> FTLFinder::findSteam() {
    // Steam stores a list of library locations in VDF files
    // Search those to try and find an FTL installation
    const char *home = std::getenv("HOME");
    std::string userDir = home ? home : "";

    std::vector<std::filesystem::path> result;

    for (std::string location : STEAM_LOCATIONS) {
        // Kotlin's replace("~", userDir): every ~
        for (size_t at = 0; (at = location.find('~', at)) != std::string::npos; at += userDir.size())
            location.replace(at, 1, userDir);
        std::vector<std::filesystem::path> found = searchSteamVDF(location);
        result.insert(result.end(), found.begin(), found.end());
    }

    return result;
}

std::vector<std::filesystem::path> FTLFinder::searchSteamVDF(const std::filesystem::path &vdf) {
    if (!isRegularFile(vdf))
        return {};

    // (Kotlin reports an IOException reading it, and goes on)
    std::ifstream in(vdf);
    if (!in) {
        std::printf("Exception while searching Steam VDF file for FTL installation: can't read %s\n",
                    vdf.string().c_str());
        return {};
    }

    std::vector<std::filesystem::path> result;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        std::optional<std::string> path = matchVdfPath(line);
        if (!path)
            continue;

        std::filesystem::path steamDir = *path;
        std::filesystem::path ftlDat = steamDir / "steamapps/common/FTL Faster Than Light/data/ftl.dat";
        if (!isRegularFile(ftlDat))
            continue;

        result.push_back(ftlDat);
    }

    return result;
}

} // namespace xftl::sys
