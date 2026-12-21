// Port of app/src/main/java/xyz/znix/xftl/FontOverrideData.kt
// (FontOverrideData), ported up to the parent's commit in UPSTREAM_PORTED.
//
// Kotlin's object loads the file when first used: so does fonts(). If that
// throws, the next call tries again (Kotlin's class would stay broken).
#pragma once

#include <optional>
#include <string>
#include <unordered_map>

namespace xftl {

class FontOverrideData {
public:
    class FontInfo {
    public:
        FontInfo(std::optional<int> lineTop, std::optional<int> baselineOffset)
            : lineTop(lineTop), baselineOffset(baselineOffset) {}

        // Read-only in Kotlin (val)
        std::optional<int> lineTop;
        std::optional<int> baselineOffset;
    };

    // By the font's path in ftl.dat (fonts/HL2.font). Read from the engine's
    // resources (assets/font-data-override.xml): throws std::runtime_error if
    // it's missing or can't be parsed, std::invalid_argument if its root
    // isn't fontdata.
    static const std::unordered_map<std::string, FontInfo> &fonts();

    /**
     * FOR DEVELOPMENT ONLY!
     *
     * This reloads the XML file, making it easy to change while the game is running.
     */
    static void debugReload();

private:
    static std::unordered_map<std::string, FontInfo> &loadedFonts();
    static std::unordered_map<std::string, FontInfo> load();
};

} // namespace xftl
