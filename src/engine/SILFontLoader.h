// Port of app/src/main/java/xyz/znix/xftl/SILFontLoader.kt (SILFontLoader),
// ported up to the parent's commit in UPSTREAM_PORTED.
//
// The text is UTF-8; it's walked as Kotlin's Chars (UTF-16 units, see
// kt::utf16), so a character the font lacks draws as its '?' as in Kotlin.
// The clones of a font (the copy constructor) share its characters, picture
// and renderer, as Kotlin's do.
#pragma once

#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#include "engine/FontOverrideData.h"
#include "engine/Kotlin.h"
#include "engine/rendering/BulkImageRenderer.h"
#include "engine/rendering/Colour.h"
#include "engine/rendering/Image.h"

namespace xftl {

class Datafile;
class FTLFile;
namespace sys {
class ResourceContext;
}

// What the Kotlin version's check() throws for a broken font file (and its
// DataInputStream's EOFException, and getValue's NoSuchElementException
// when the font has no '?')
class SILFontException : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class SILFontLoader {
public:
    // Throws SILFontException for a broken font, DatafileException if the
    // file can't be read
    SILFontLoader(sys::ResourceContext &context, Datafile &df, const FTLFile &file);

    // [override]: nullptr for none (Kotlin's null). Throws SILFontException
    // for a broken font
    SILFontLoader(sys::ResourceContext &context, const FontOverrideData::FontInfo *override,
                  const std::vector<uint8_t> &data);

    /**
     * Create a new [SILFontLoader] representing the same font as the supplied instance. This shares
     * the image and character data (thus making clones like this is cheap), but the scale (and any other
     * later adjustable properties) are kept separate.
     */
    SILFontLoader(const SILFontLoader &other) = default;
    SILFontLoader &operator=(const SILFontLoader &) = delete;

    /**
     * The vertical spacing between any two lines of text.
     */
    int lineSpacing() const { return lineSpacing_; }

    /**
     * How far the visual top of the line is above the baseline.
     *
     * This is set in font-data-override.xml
     */
    int baselineToTop() const { return baselineToTop_; }

    /**
     * An offset set in font-data-override.xml for HL2, that moves the baseline
     * down with a positive value.
     */
    int trueBaselineOffset() const { return trueBaselineOffset_; }

    float scale = 1.0f;

    void drawString(float x, float y, const std::string &text, const rendering::Colour &col);

    void drawStringTruncated(float x, float y, float width, const std::string &text, const rendering::Colour &col);

    /**
     * Draw a string, with characters from another font placed at the same position.
     *
     * This is specifically intended for the HL2 font, with the HL1 font being
     * passed in. This is used for the damage/miss/resist text, which has its
     * background filled in.
     */
    void drawStringPaired(SILFontLoader &bgFont, float x, float y, const std::string &text,
                          const rendering::Colour &fg, const rendering::Colour &bg);

    void drawStringCentred(float x, float y, float width, const std::string &text, const rendering::Colour &col);

    /**
     * Split a string into multiple lines, and draw it centred around a given Y value ([centreY]).
     *
     * [centreY] is the Y that, if the string is a single line, it will be drawn at.
     */
    void drawStringCentredVertical(int x, int centreY, int width, int spacing, const std::string &text,
                                   const rendering::Colour &col);

    void drawStringLeftAligned(float x, float y, const std::string &text, const rendering::Colour &colour);

    int getWidth(const std::string &str) const;

    // A Kotlin Char: one UTF-16 unit
    bool supportsCharacter(kt::Char c) const;

    // Throws SILFontException if the font has no space
    std::vector<std::string> wrapString(const std::string &string, int maxWidth) const;

private:
    struct Charinfo {
        kt::Char ch;
        int x, y, w, h, ascent;
        float prekern, postkern;
    };

    const Charinfo &charInfo(kt::Char ch) const;

    // The file, read: what the constructor sets
    struct Loaded;
    static Loaded load(sys::ResourceContext &context, const FontOverrideData::FontInfo *override,
                       const std::vector<uint8_t> &data);
    explicit SILFontLoader(Loaded &&loaded);

    std::shared_ptr<const std::unordered_map<kt::Char, Charinfo>> chars_;
    Charinfo unknownChar_;
    rendering::Image picture_;
    std::shared_ptr<rendering::BulkImageRenderer> renderer_;

    int lineSpacing_;
    int baselineToTop_;
    int trueBaselineOffset_;
};

} // namespace xftl
