#include "engine/sys/XftlResources.h"

#include <cstdio>

namespace xftl::sys {

XftlResources::Opener XftlResources::opener;

std::optional<std::vector<uint8_t>> XftlResources::open(const std::string &path) {
    std::string p = path.rfind('/', 0) == 0 ? path.substr(1) : path;
    if (opener)
        return opener(p);
    return std::nullopt;
}

XftlResources::Opener XftlResources::directoryOpener(const std::string &directory) {
    return [directory](const std::string &path) -> std::optional<std::vector<uint8_t>> {
        std::FILE *f = std::fopen((directory + "/" + path).c_str(), "rb");
        if (!f)
            return std::nullopt;
        std::vector<uint8_t> bytes;
        uint8_t buffer[16384];
        size_t n;
        while ((n = std::fread(buffer, 1, sizeof buffer, f)) > 0)
            bytes.insert(bytes.end(), buffer, buffer + n);
        bool failed = std::ferror(f);
        std::fclose(f);
        if (failed)
            return std::nullopt;
        return bytes;
    };
}

} // namespace xftl::sys
