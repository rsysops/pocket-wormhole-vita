// Port of app/src/main/java/xyz/znix/xftl/sys/XftlResources.kt
// (XftlResources), ported up to the parent's commit in UPSTREAM_PORTED.
//
// Returns the file's bytes where Kotlin returns an InputStream over them. The
// Kotlin version falls back on the classpath when no opener is set; there is
// none in C++, so it returns nullopt.
#pragma once

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace xftl::sys {

/**
 * Loads engine resources (shaders, fonts, XML data): the files of the
 * parent's app/src/main/assets/resources/.
 *
 * On the Vita they're in the app's vpk, under app0:resources/; the PC tests
 * read them from the parent's folder. Each sets the opener.
 */
class XftlResources {
public:
    using Opener = std::function<std::optional<std::vector<uint8_t>>(const std::string &path)>;

    // Not thread-safe (@Volatile in Kotlin): set it before the engine starts
    static Opener opener;

    // The resource's bytes, or nullopt if there's no such resource. [path]
    // is relative to the resources folder; a leading / is dropped.
    static std::optional<std::vector<uint8_t>> open(const std::string &path);

    // An opener reading the resources from the files in [directory]
    static Opener directoryOpener(const std::string &directory);
};

} // namespace xftl::sys
