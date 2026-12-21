// Checks the engine's fonts: see run.sh. The expected values follow the
// parent's Kotlin.
#include "common/gltest.h"
#include "engine/Datafile.h"
#include "engine/FontOverrideData.h"
#include "engine/SILFontLoader.h"
#include "engine/Utils.h"
#include "engine/rendering/BulkColourRenderer.h"
#include "engine/rendering/BulkImageRenderer.h"
#include "engine/rendering/Graphics.h"
#include "engine/sys/ResourceContext.h"
#include "engine/sys/XftlResources.h"

#include <cstdio>
#include <cstdlib>
#include <functional>
#include <stdexcept>
#include <string>
#include <vector>

using namespace xftl;
using namespace xftl::rendering;
using xftl::sys::ResourceContext;

namespace {

int failures = 0;

void check(bool ok, const std::string &what) {
    if (!ok) {
        std::printf("FAIL: %s\n", what.c_str());
        failures++;
    }
}

void checkInt(int got, int want, const std::string &what) {
    if (got != want) {
        std::printf("FAIL: %s: got %d, want %d\n", what.c_str(), got, want);
        failures++;
    }
}

std::string join(const std::vector<std::string> &lines) {
    std::string out = "[";
    for (size_t i = 0; i < lines.size(); i++)
        out += (i ? "|" : "") + lines[i];
    return out + "]";
}

void checkLines(const std::vector<std::string> &got, const std::vector<std::string> &want, const std::string &what) {
    if (got != want) {
        std::printf("FAIL: %s: got %s, want %s\n", what.c_str(), join(got).c_str(), join(want).c_str());
        failures++;
    }
}

template <typename E> void checkThrows(const std::function<void()> &f, const std::string &what) {
    try {
        f();
        std::printf("FAIL: %s: didn't throw\n", what.c_str());
        failures++;
    } catch (const E &) {
    } catch (const std::exception &e) {
        std::printf("FAIL: %s: threw something else: %s\n", what.c_str(), e.what());
        failures++;
    }
}

// ---- A font file, as FTL's (SIL's FONT, with a TEX texture)

struct Glyph {
    uint32_t ch;
    int x, y, w, h, ascent, prekern, postkern; // kerns in 1/256 px
};

void be16(std::vector<uint8_t> &out, int v) {
    out.push_back(uint8_t(v >> 8));
    out.push_back(uint8_t(v));
}

void be32(std::vector<uint8_t> &out, uint32_t v) {
    for (int shift = 24; shift >= 0; shift -= 8)
        out.push_back(uint8_t(v >> shift));
}

const int TEX_W = 16, TEX_H = 8;

// The glyphs: each a solid block of its size in the texture
const std::vector<Glyph> GLYPHS = {
    {'?', 0, 0, 2, 4, 4, 0, 0},
    {'A', 2, 0, 3, 4, 4, 0, 256},
    {' ', 5, 0, 2, 1, 0, 0, 0},
    {'B', 7, 0, 2, 6, 4, 128, 128}, // half pixels of kerning; 2 px below the baseline
    {0x10043, 9, 0, 1, 1, 1, 0, 0}, // past 0xffff: Kotlin's toChar() keeps the low 16 bits, 'C'
};

struct FontSpec {
    std::vector<Glyph> glyphs = GLYPHS;
    std::string magic = "FONT";
    int version = 1;
    int lineSpacing = 12;
    int baseline = 9;
    std::string texMagic = "TEX\n";
    int texVersion = 2;
    int format = 64;
    int pixelSizeDelta = 0;
    bool cutTexture = false;
};

std::vector<uint8_t> makeFont(const FontSpec &spec) {
    std::vector<uint8_t> out(spec.magic.begin(), spec.magic.end());
    out.push_back(uint8_t(spec.version));
    out.push_back(uint8_t(spec.lineSpacing));
    out.push_back(uint8_t(spec.baseline));
    out.push_back(0);
    const int header = 24;
    const int charinfoSize = 16;
    int textureOffset = header + charinfoSize * int(spec.glyphs.size());
    be32(out, header);
    be16(out, int(spec.glyphs.size()));
    be16(out, charinfoSize);
    be32(out, uint32_t(textureOffset));
    be32(out, 0); // textureSize, unused
    for (const Glyph &g : spec.glyphs) {
        be32(out, g.ch);
        be16(out, g.x);
        be16(out, g.y);
        out.push_back(uint8_t(g.w));
        out.push_back(uint8_t(g.h));
        out.push_back(uint8_t(int8_t(g.ascent)));
        out.push_back(0);
        be16(out, g.prekern);
        be16(out, g.postkern);
    }

    // The texture
    out.insert(out.end(), spec.texMagic.begin(), spec.texMagic.end());
    out.push_back(uint8_t(spec.texVersion));
    out.push_back(uint8_t(spec.format));
    out.push_back(0); // mipmaps
    out.push_back(0); // opaque bitmap
    be16(out, TEX_W);
    be16(out, TEX_H);
    be32(out, 0);
    const int texHeader = 32;
    be32(out, texHeader);
    be32(out, uint32_t(TEX_W * TEX_H + spec.pixelSizeDelta));
    be32(out, 0);
    be32(out, 0);
    std::vector<uint8_t> alpha(TEX_W * TEX_H, 0);
    for (const Glyph &g : spec.glyphs)
        for (int y = g.y; y < g.y + g.h; y++)
            for (int x = g.x; x < g.x + g.w; x++)
                alpha[size_t(y * TEX_W + x)] = (g.ch == ' ') ? 0 : 255;
    out.insert(out.end(), alpha.begin(), alpha.end());
    if (spec.cutTexture)
        out.resize(out.size() - 10);
    return out;
}

class MemoryDatafile : public IVanillaDatafile {
public:
    MemoryDatafile(std::string name, std::vector<uint8_t> data) : data_(std::move(data)) {
        entries_.push_back({std::move(name), 0, uint32_t(data_.size())});
    }
    const std::vector<VanillaDatafileEntry> &getAllFiles() const override { return entries_; }
    bool containsFile(const std::string &name) const override { return name == entries_[0].name; }
    std::vector<uint8_t> read(const VanillaDatafileEntry &) override { return data_; }
    bool xmlCacheSupported() const override { return false; }

private:
    std::vector<VanillaDatafileEntry> entries_;
    std::vector<uint8_t> data_;
};

// ---- Utils.kt's XML helpers

void xmlHelpers() {
    pugi::xml_document doc;
    doc.load_string("<e a=\"x\" n=\"-42\" big=\"2147483648\" plus=\"+7\" bad=\"4 \"/>");
    pugi::xml_node e = doc.document_element();
    check(requireAttributeValue(e, "a") == "x", "requireAttributeValue");
    checkInt(requireAttributeValueInt(e, "n"), -42, "requireAttributeValueInt");
    checkInt(requireAttributeValueInt(e, "plus"), 7, "requireAttributeValueInt +7");
    checkThrows<std::runtime_error>([&] { requireAttributeValue(e, "missing"); }, "missing attribute");
    checkThrows<std::runtime_error>([&] { requireAttributeValueInt(e, "big"); }, "Int overflow");
    checkThrows<std::runtime_error>([&] { requireAttributeValueInt(e, "bad"); }, "trailing space");
    checkThrows<std::runtime_error>([&] { requireAttributeValueInt(e, "a"); }, "not a number");
}

// ---- font-data-override.xml (the parent's)

void overrides() {
    const auto &fonts = FontOverrideData::fonts();
    auto hl2 = fonts.find("fonts/HL2.font");
    check(hl2 != fonts.end(), "HL2 is in the overrides");
    if (hl2 != fonts.end())
        check(hl2->second.lineTop == 7 && hl2->second.baselineOffset == 1, "HL2: lineTop 7, lineBottom 1");
    auto justin = fonts.find("fonts/JustinFont8.font");
    check(justin != fonts.end() && justin->second.lineTop == 8 && !justin->second.baselineOffset,
          "JustinFont8: lineTop 8, no lineBottom");
    check(fonts.count("fonts/c&c.font") == 1, "&amp; in a name");
    checkInt(int(fonts.size()), 9, "the file's fonts");

    FontOverrideData::debugReload();
    checkInt(int(FontOverrideData::fonts().size()), 9, "debugReload");
}

// ---- Reading the font, without drawing

void reading(ResourceContext &context) {
    SILFontLoader font(context, nullptr, makeFont({}));
    checkInt(font.lineSpacing(), 12, "lineSpacing");
    checkInt(font.baselineToTop(), 9, "baselineToTop from the file");
    checkInt(font.trueBaselineOffset(), 0, "trueBaselineOffset without override");

    FontOverrideData::FontInfo override(5, 2);
    SILFontLoader overridden(context, &override, makeFont({}));
    checkInt(overridden.baselineToTop(), 5, "baselineToTop from the override");
    checkInt(overridden.trueBaselineOffset(), 2, "trueBaselineOffset from the override");
    FontOverrideData::FontInfo partial(std::nullopt, 3);
    checkInt(SILFontLoader(context, &partial, makeFont({})).baselineToTop(), 9, "override without lineTop");

    // From the datafile: the override is found by the file's path
    auto vanilla = std::make_shared<MemoryDatafile>("fonts/HL2.font", makeFont({}));
    Datafile df(vanilla);
    SILFontLoader hl2(context, df, df["fonts/HL2.font"]);
    checkInt(hl2.baselineToTop(), 7, "HL2 from the datafile: its override");
    checkInt(hl2.trueBaselineOffset(), 1, "HL2's lineBottom");

    check(font.supportsCharacter(u'A') && font.supportsCharacter(u'?') && !font.supportsCharacter(u'Z'),
          "supportsCharacter");
    check(font.supportsCharacter(u'C'), "0x10043 is C (Int.toChar())");
    checkInt(font.getWidth("C"), 1, "C's width");

    // Widths: prekern, then the width; postkerns between characters
    checkInt(font.getWidth(""), 0, "width of nothing");
    checkInt(font.getWidth("A"), 3, "width A");
    checkInt(font.getWidth("AA"), 7, "width AA (postkern 1)");
    checkInt(font.getWidth("B"), 3, "width B (prekern 0.5 rounds up)");
    checkInt(font.getWidth("BB"), 7, "width BB (2.5 rounds to 3)");
    checkInt(font.getWidth("Z"), 2, "unknown is ?");
    checkInt(font.getWidth("A\nAAA\nA"), 11, "the widest line");
    checkInt(font.getWidth("AAA\n"), 11, "a last empty line");
    checkInt(font.getWidth("\xc3\xa9"), 2, "UTF-8 e-acute: one Char, a ?");
    checkInt(font.getWidth("\xf0\x9f\x98\x80"), 4, "an emoji: two Chars (UTF-16), two ?s");
    checkInt(font.getWidth("\xff"), 2, "malformed UTF-8: one U+FFFD");

    SILFontLoader clone(font);
    clone.scale = 2.0f;
    checkInt(clone.getWidth("A"), 6, "a clone with scale 2");
    checkInt(font.getWidth("A"), 3, "the original keeps scale 1");
    check(clone.supportsCharacter(u'A'), "the clone shares the characters");

    // Wrapping: the space is added before the width check, so a wrapped
    // line keeps it, as in Kotlin
    checkLines(font.wrapString("A A A", 9), {"A ", "A ", "A"}, "wrap at 9");
    checkLines(font.wrapString("A A A", 10), {"A A ", "A"}, "wrap at 10");
    checkLines(font.wrapString("A A A", 100), {"A A A"}, "no wrap");
    checkLines(font.wrapString("AAAAA A", 5), {"AAAAA ", "A"}, "a long word on its own line");
    checkLines(font.wrapString("A\nA", 100), {"A", "A"}, "newline");
    checkLines(font.wrapString("A\n\nA", 100), {"A", "", "A"}, "empty line");
    checkLines(font.wrapString("A  A\tA", 100), {"A  A A"}, "empty words and tabs");
    checkLines(font.wrapString("", 100), {""}, "nothing");
    checkLines(font.wrapString("\xc3\xa9 \xc3\xa9", 4), {"\xc3\xa9 ", "\xc3\xa9"}, "UTF-8 words");
}

void errors(ResourceContext &context) {
    auto bad = [&](const FontSpec &spec, const std::string &what) {
        checkThrows<SILFontException>([&] { SILFontLoader(context, nullptr, makeFont(spec)); }, what);
    };
    FontSpec s;
    s.magic = "FONX";
    bad(s, "bad magic");
    s = {};
    s.version = 2;
    bad(s, "version 2");
    s = {};
    s.texMagic = "TEX!";
    bad(s, "bad texture magic");
    s = {};
    s.texVersion = 1;
    bad(s, "texture version 1");
    s = {};
    s.format = 32;
    bad(s, "texture format 32");
    s = {};
    s.pixelSizeDelta = -1;
    bad(s, "pixels smaller than the texture");
    s = {};
    s.glyphs.erase(s.glyphs.begin());
    bad(s, "no ?");
    checkThrows<SILFontException>([&] { SILFontLoader(context, nullptr, {'F', 'O', 'N'}); }, "3 bytes");
    std::vector<uint8_t> cut = makeFont({});
    cut.resize(40);
    checkThrows<SILFontException>([&] { SILFontLoader(context, nullptr, cut); }, "cut in the characters");

    // A texture cut short: Kotlin's read() leaves the rest at zero
    s = {};
    s.cutTexture = true;
    try {
        SILFontLoader font(context, nullptr, makeFont(s));
        checkInt(font.getWidth("A"), 3, "a short texture still loads");
    } catch (const std::exception &e) {
        check(false, std::string("short texture: ") + e.what());
    }

    // No space: wrapString throws (Kotlin's getValue)
    s = {};
    s.glyphs.erase(s.glyphs.begin() + 2);
    SILFontLoader noSpace(context, nullptr, makeFont(s));
    checkThrows<SILFontException>([&] { noSpace.wrapString("A A", 10); }, "wrapString without a space");
}

// ---- Drawing

const int W = 48, H = 32;

std::vector<int> rgb(int x, int y) {
    std::vector<int> p = gltest::pixel(x, y, H);
    p.resize(3);
    return p;
}

std::string str(const std::vector<int> &v) {
    return std::to_string(v[0]) + "," + std::to_string(v[1]) + "," + std::to_string(v[2]);
}

const std::vector<int> BLACK = {0, 0, 0}, WHITE = {255, 255, 255}, RED = {255, 0, 0};

void expect(int x, int y, const std::vector<int> &want, const std::string &what) {
    std::vector<int> got = rgb(x, y);
    check(got == want, what + " at " + std::to_string(x) + "," + std::to_string(y) + ": got " + str(got) +
                           ", want " + str(want));
}

void drawing(ResourceContext &context) {
    Graphics g;
    g.markCurrentImageTransformSource();
    SILFontLoader font(context, nullptr, makeFont({}));

    // "A?" at 10,10: A covers x 10-12, then 1 px of postkern, ? at 14-15;
    // both 4 high, above the baseline (y 6-9)
    g.clear(Colour::black);
    font.drawString(10, 10, "A?", Colour::white);
    expect(10, 6, WHITE, "A's top-left");
    expect(12, 9, WHITE, "A's bottom-right");
    expect(13, 8, BLACK, "the postkern gap");
    expect(14, 6, WHITE, "?'s top-left");
    expect(15, 9, WHITE, "?'s bottom-right");
    expect(16, 8, BLACK, "after ?");
    expect(10, 10, BLACK, "the baseline row is below");
    expect(10, 5, BLACK, "above A");

    // Tinted, and B: prekern 0.5 rounds to 1 px, and 2 px below the baseline
    g.clear(Colour::black);
    font.drawString(4, 10, "B", Colour::red);
    expect(4, 8, BLACK, "B's prekern");
    expect(5, 6, RED, "B's top-left, red");
    expect(6, 11, RED, "B below the baseline");
    expect(6, 12, BLACK, "under B");

    // A unknown character draws as ?
    g.clear(Colour::black);
    font.drawString(2, 10, "Z", Colour::white);
    expect(2, 6, WHITE, "Z drawn as ?");
    expect(3, 9, WHITE, "Z drawn as ?, its corner");
    expect(4, 9, BLACK, "after the ?");

    // A clone at scale 2: A is 6x8, 8 above the baseline
    g.clear(Colour::black);
    SILFontLoader big(font);
    big.scale = 2.0f;
    big.drawString(10, 20, "A", Colour::white);
    expect(10, 12, WHITE, "scale 2: top-left");
    expect(15, 19, WHITE, "scale 2: bottom-right");
    expect(16, 19, BLACK, "scale 2: right of it");
    expect(10, 11, BLACK, "scale 2: above it");

    // Centred, left-aligned
    g.clear(Colour::black);
    font.drawStringCentred(0, 10, 23, "A", Colour::white); // (23 - 3) / 2 = 10
    expect(10, 6, WHITE, "drawStringCentred");
    expect(9, 6, BLACK, "drawStringCentred, left of it");
    g.clear(Colour::black);
    font.drawStringLeftAligned(20, 10, "A", Colour::white); // ends at 20
    expect(17, 6, WHITE, "drawStringLeftAligned start");
    expect(19, 9, WHITE, "drawStringLeftAligned end");
    expect(20, 9, BLACK, "drawStringLeftAligned, right of it");

    // Truncated: the character crossing the width is cut at it. It also
    // ends the string early, which leaves it to the next flush (below)
    g.clear(Colour::black);
    font.drawStringTruncated(10, 10, 2, "A", Colour::white);
    font.drawString(0, 0, "", Colour::white);
    expect(11, 7, WHITE, "truncated A, within the width");
    expect(12, 7, BLACK, "truncated A, past the width");

    // Truncated, ending early: returns before the flush, so nothing shows
    // until the font's next draw (Kotlin does the same)
    g.clear(Colour::black);
    font.drawStringTruncated(10, 10, 5, "AAAA", Colour::white);
    expect(10, 6, BLACK, "an early return draws nothing yet");
    font.drawString(30, 10, "A", Colour::white);
    expect(10, 6, WHITE, "...until the next draw");
    expect(14, 6, WHITE, "...the second A too (cut at the width)");
    expect(30, 6, WHITE, "and the next draw's own");

    // Paired: the background font 1 px right and down, under the text
    g.clear(Colour::black);
    SILFontLoader bg(context, nullptr, makeFont({}));
    font.drawStringPaired(bg, 10, 10, "A", Colour::white, Colour::red);
    expect(10, 6, WHITE, "paired: the text");
    expect(12, 9, WHITE, "paired: the text on top of the background");
    expect(13, 7, RED, "paired: the background right of it");
    expect(11, 10, RED, "paired: the background below it");
    expect(10, 10, BLACK, "paired: below-left is clear");

    // Centred vertically: two lines, spacing 10, around y 20
    g.clear(Colour::black);
    font.drawStringCentredVertical(0, 20, 7, 10, "A A", Colour::white); // two lines, at y 15 and 25
    expect(2, 11, WHITE, "first line (y 15), centred in 7");
    expect(2, 21, WHITE, "second line (y 25)");
    expect(2, 15, BLACK, "between the lines");
}

} // namespace

int main(int argc, char **argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: font_test RESOURCES_DIR\n");
        return 2;
    }
    xftl::sys::XftlResources::opener = xftl::sys::XftlResources::directoryOpener(argv[1]);

    xmlHelpers();
    overrides();

    if (!gltest::initGL(W, H)) {
        std::printf("FAIL: no OpenGL ES 3 context\n");
        return 1;
    }
    ResourceContext context;
    try {
        reading(context);
        errors(context);
    } catch (const std::exception &e) {
        std::printf("FAIL: %s\n", e.what());
        failures++;
    }
    for (bool glsl100 : {false, true}) {
        ShaderProgramme::USE_GLSL_100 = glsl100;
        BulkColourRenderer::onContextRecreated();
        BulkImageRenderer::onContextRecreated();
        int before = failures;
        try {
            drawing(context);
        } catch (const std::exception &e) {
            std::printf("FAIL: %s\n", e.what());
            failures++;
        }
        if (failures != before)
            std::printf("(those failures with GLSL ES %s)\n", glsl100 ? "1.00" : "3.00");
    }
    context.freeAll();
    return failures == 0 ? 0 : 1;
}
