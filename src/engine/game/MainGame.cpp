#include "engine/game/MainGame.h"

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <string>

#include "engine/sys/PlatformSpecific.h"

namespace xftl::game {

namespace {

// The whitespace Java's String.strip() removes (Character.isWhitespace), as
// UTF-8: the ASCII controls, then Unicode's space separators but the
// no-break ones (U+00A0, U+2007, U+202F) and the line and paragraph
// separators
const char *const WHITESPACE[] = {
    "\t", "\n", "\v", "\f", "\r", "\x1c", "\x1d", "\x1e", "\x1f", " ",
    "\xe1\x9a\x80",                                                 // U+1680
    "\xe2\x80\x80", "\xe2\x80\x81", "\xe2\x80\x82", "\xe2\x80\x83", // U+2000-2003
    "\xe2\x80\x84", "\xe2\x80\x85", "\xe2\x80\x86",                 // U+2004-2006
    "\xe2\x80\x88", "\xe2\x80\x89", "\xe2\x80\x8a",                 // U+2008-200A
    "\xe2\x80\xa8", "\xe2\x80\xa9",                                 // U+2028, U+2029
    "\xe2\x81\x9f", "\xe3\x80\x80",                                 // U+205F, U+3000
};

// The length of the whitespace s has at [pos] (start) or ending at [pos]
// (!start), 0 if none
size_t whitespaceAt(const std::string &s, size_t pos, bool start) {
    for (const char *w : WHITESPACE) {
        size_t n = std::strlen(w);
        if (start ? pos + n <= s.size() && s.compare(pos, n, w) == 0 : n <= pos && s.compare(pos - n, n, w) == 0)
            return n;
    }
    return 0;
}

// Java's String.strip()
std::string strip(const std::string &s) {
    size_t begin = 0, end = s.size();
    while (size_t n = whitespaceAt(s, begin, true))
        begin += n;
    while (end > begin) {
        size_t n = whitespaceAt(s, end, false);
        if (!n)
            break;
        end -= n;
    }
    return s.substr(begin, end - begin);
}

bool isRegularFile(const std::filesystem::path &path) {
    std::error_code ec;
    return std::filesystem::is_regular_file(path, ec);
}

} // namespace

std::optional<std::filesystem::path> MainGame::findFtlDat() {
    // Let the user override the path with an environment variable (the Java
    // version's system property xftl.datafile-path isn't ported)
    if (const char *override = std::getenv("XFTL_DATAFILE"))
        return std::filesystem::path(override);

    // There's a text file which contains the path to the ftl.dat file
    std::filesystem::path ftlPathFile = sys::PlatformSpecific::INSTANCE().ftlDatPathFile();
    if (!isRegularFile(ftlPathFile)) {
        // Create the file, so the user can find and edit it
        static const char PLACEHOLDER[] = "Put the path to ftl.dat here";
        std::FILE *f = std::fopen(ftlPathFile.c_str(), "wb");
        bool written = f && std::fwrite(PLACEHOLDER, 1, sizeof PLACEHOLDER - 1, f) == sizeof PLACEHOLDER - 1;
        int error = errno;
        if (f && std::fclose(f) != 0 && written) {
            written = false;
            error = errno;
        }
        if (!written)
            std::fprintf(stderr, "Failed to write placeholder to: %s (%s)\n", ftlPathFile.c_str(),
                         std::strerror(error));

        return std::nullopt;
    }

    std::string rawPath;
    {
        // Abort if it can't be read, since there's probably something valid
        // there
        std::FILE *f = std::fopen(ftlPathFile.c_str(), "rb");
        if (!f)
            throw std::runtime_error("can't open " + ftlPathFile.string() + ": " + std::strerror(errno));
        char buffer[4096];
        size_t n;
        while ((n = std::fread(buffer, 1, sizeof buffer, f)) > 0)
            rawPath.append(buffer, n);
        bool failed = std::ferror(f);
        std::fclose(f);
        if (failed)
            throw std::runtime_error("can't read " + ftlPathFile.string());
        rawPath = strip(rawPath);
    }

    // What Java's Paths.get refuses on Unix (InvalidPathException): a NUL
    if (rawPath.find('\0') != std::string::npos) {
        std::fprintf(stderr, "Invalid ftl.dat path (could not parse): '%s'\n", rawPath.c_str());
        return std::nullopt;
    }
    std::filesystem::path path(rawPath);

    if (!isRegularFile(path)) {
        std::fprintf(stderr, "Invalid ftl.dat path: '%s'\n", rawPath.c_str());
        return std::nullopt;
    }

    return path;
}

} // namespace xftl::game
