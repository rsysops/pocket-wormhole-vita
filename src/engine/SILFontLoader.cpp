// Port of app/src/main/java/xyz/znix/xftl/SILFontLoader.kt (SILFontLoader),
// ported up to the parent's commit in UPSTREAM_PORTED.
#include "engine/SILFontLoader.h"

#include <algorithm>
#include <cfloat>
#include <cstring>

#include "engine/Datafile.h"
#include "engine/FTLFile.h"
#include "engine/rendering/Graphics.h"
#include "engine/rendering/TextureLoader.h"
#include "slick/opengl/ImageData.h"

namespace xftl {

namespace {

void check(bool ok) {
    if (!ok)
        throw SILFontException("Check failed.");
}

// SeekingInputStream under a DataInputStream: big-endian, reads past the end
// throw (EOFException), but read() gives -1 as Java's
class SeekingInputStream {
public:
    explicit SeekingInputStream(const std::vector<uint8_t> &data) : data_(data) {}

    // Kotlin's position: may be set anywhere, as ByteArrayInputStream's pos
    long long position = 0;

    int read() {
        if (position < 0)
            throw SILFontException("Read at a negative position");
        if (position >= (long long)data_.size())
            return -1;
        return data_[size_t(position++)];
    }

    void readFully(uint8_t *out, size_t length) {
        for (size_t i = 0; i < length; i++) {
            int b = read();
            if (b < 0)
                throw SILFontException("End of the font file");
            out[i] = uint8_t(b);
        }
    }

    int readUnsignedByte() {
        uint8_t b;
        readFully(&b, 1);
        return b;
    }

    int readByte() { return int8_t(readUnsignedByte()); }

    int readUnsignedShort() {
        uint8_t b[2];
        readFully(b, 2);
        return (b[0] << 8) | b[1];
    }

    int readShort() { return int16_t(readUnsignedShort()); }

    int readInt() {
        uint8_t b[4];
        readFully(b, 4);
        return int32_t((uint32_t(b[0]) << 24) | (uint32_t(b[1]) << 16) | (uint32_t(b[2]) << 8) | b[3]);
    }

    // InputStream.read(byte[]): up to [out]'s size, the rest left as it is
    void read(std::vector<uint8_t> &out) {
        if (out.empty())
            return;
        if (position < 0)
            throw SILFontException("Read at a negative position");
        if (position >= (long long)data_.size())
            return;
        size_t n = std::min(out.size(), data_.size() - size_t(position));
        std::memcpy(out.data(), data_.data() + position, n);
        position += (long long)n;
    }

private:
    const std::vector<uint8_t> &data_;
};

class MonochromeImage : public slick::opengl::ImageData {
public:
    MonochromeImage(int w, int h, const std::vector<uint8_t> &load) : w(w), h(h) {
        // Image is stored as RGBA, and our font should be 0xfff with the alpha loaded
        // from the file. This way we can easily control the colour of the rendered
        // text by applying a filter.
        data.reserve(load.size() * 4);
        for (uint8_t element : load) {
            for (int j = 1; j <= 3; j++)
                data.push_back(0xff);

            // Copy over the alpha
            data.push_back(element);
        }
    }

    int getHeight() const override { return h; }
    int getTexWidth() const override { return w; }
    int getDepth() const override { return 8 * 4; }
    std::vector<uint8_t> &getImageBufferData() override { return data; }
    int getWidth() const override { return w; }
    int getTexHeight() const override { return h; }

private:
    int w, h;
    std::vector<uint8_t> data;
};

// Kotlin's split(): every part, the empty ones too
std::vector<std::string> split(const std::string &s, const char *delimiters) {
    std::vector<std::string> parts;
    size_t start = 0;
    while (true) {
        size_t end = s.find_first_of(delimiters, start);
        if (end == std::string::npos) {
            parts.push_back(s.substr(start));
            return parts;
        }
        parts.push_back(s.substr(start, end - start));
        start = end + 1;
    }
}

} // namespace

struct SILFontLoader::Loaded {
    std::shared_ptr<std::unordered_map<kt::Char, Charinfo>> chars;
    Charinfo unknownChar;
    rendering::Image picture;
    std::shared_ptr<rendering::BulkImageRenderer> renderer;
    int lineSpacing, baselineToTop, trueBaselineOffset;
};

SILFontLoader::SILFontLoader(sys::ResourceContext &context, Datafile &df, const FTLFile &file)
    : SILFontLoader(context,
                    [&]() -> const FontOverrideData::FontInfo * {
                        auto &fonts = FontOverrideData::fonts();
                        auto it = fonts.find(file.name);
                        return it == fonts.end() ? nullptr : &it->second;
                    }(),
                    df.read(file)) {}

SILFontLoader::SILFontLoader(sys::ResourceContext &context, const FontOverrideData::FontInfo *override,
                             const std::vector<uint8_t> &data)
    : SILFontLoader(load(context, override, data)) {}

SILFontLoader::SILFontLoader(Loaded &&loaded)
    : chars_(std::move(loaded.chars)), unknownChar_(loaded.unknownChar), picture_(std::move(loaded.picture)),
      renderer_(std::move(loaded.renderer)), lineSpacing_(loaded.lineSpacing), baselineToTop_(loaded.baselineToTop),
      trueBaselineOffset_(loaded.trueBaselineOffset) {}

SILFontLoader::Loaded SILFontLoader::load(sys::ResourceContext &context, const FontOverrideData::FontInfo *override,
                                          const std::vector<uint8_t> &data) {
    SeekingInputStream bytes(data);

    uint8_t magic[4];
    bytes.readFully(magic, 4);
    check(std::memcmp(magic, "FONT", 4) == 0);

    int version = bytes.read();
    int lineSpacing = bytes.read();
    int fileBaseline = bytes.read();
    int baselineToTop = override && override->lineTop ? *override->lineTop : fileBaseline;
    int trueBaselineOffset = override && override->baselineOffset ? *override->baselineOffset : 0;

    // Pad
    bytes.read();

    int charinfoOffset = bytes.readInt();

    int charinfoCount = bytes.readUnsignedShort();
    int charinfoSize = bytes.readUnsignedShort();

    auto chars = std::make_shared<std::unordered_map<kt::Char, Charinfo>>(charinfoCount);

    int textureOffset = bytes.readInt();
    [[maybe_unused]] int textureSize = bytes.readInt();

    check(version == 1);

    bytes.position = charinfoOffset;

    for (int i = 1; i <= charinfoCount; i++) {
        int ch = bytes.readInt();

        int x = bytes.readShort();
        int y = bytes.readShort();

        int w = bytes.readUnsignedByte();
        int h = bytes.readUnsignedByte();

        int accent = bytes.readByte();

        // Pad
        bytes.read();

        int prekern = bytes.readShort();
        int postkern = bytes.readShort();

        // Int.toChar(): the low 16 bits
        kt::Char c = kt::Char(uint32_t(ch));
        (*chars)[c] = Charinfo{c, x, y, w, h, accent, float(prekern) / 256.0f, float(postkern) / 256.0f};
    }

    // (In Ints that wrap, as Kotlin's)
    check(bytes.position == int(uint32_t(charinfoOffset) + uint32_t(charinfoSize) * uint32_t(charinfoCount)));

    // Read the texture

    bytes.position = textureOffset;
    uint8_t texMagic[4];
    bytes.readFully(texMagic, 4);
    check(std::memcmp(texMagic, "TEX\n", 4) == 0);

    int texVersion = bytes.read();
    check(texVersion == 2);

    int format = bytes.read();
    check(format == 64);

    int mipmaps = bytes.read();
    check(mipmaps == 0);

    int opaqueBitmap = bytes.read();
    check(opaqueBitmap == 0);

    int texWidth = bytes.readUnsignedShort();
    int texHeight = bytes.readUnsignedShort();

    // Throw away four bytes
    bytes.readInt();

    int pixelOffsets = bytes.readInt();
    int pixelSize = bytes.readInt();

    [[maybe_unused]] int bitmapOffset = bytes.readInt();
    [[maybe_unused]] int bitmapSize = bytes.readInt();

    bytes.position = int(uint32_t(pixelOffsets) + uint32_t(textureOffset));

    // Kotlin's ByteArray(pixelSize) throws for a negative size. And not in
    // Kotlin: the texture is made from texWidth x texHeight pixels, which a
    // short pixelSize would read past the end of
    if (pixelSize < 0 || (long long)pixelSize < (long long)texWidth * texHeight)
        throw SILFontException("The font's pixels are smaller than its texture");
    std::vector<uint8_t> pixels(size_t(pixelSize), 0);
    bytes.read(pixels);

    MonochromeImage img(texWidth, texHeight, pixels);

    rendering::Image picture = rendering::TextureLoader::loadImage(context, img);
    auto renderer = std::make_shared<rendering::BulkImageRenderer>();

    // Enlarged fonts are supposed to be pixelated.
    renderer->imageFiltering = GL_NEAREST;

    // Replace unknown characters with question marks
    auto unknown = chars->find(u'?');
    if (unknown == chars->end())
        throw SILFontException("Key ? is missing in the map.");
    Charinfo unknownChar = unknown->second;

    return Loaded{std::move(chars), unknownChar,   std::move(picture),
                  std::move(renderer), lineSpacing, baselineToTop, trueBaselineOffset};
}

const SILFontLoader::Charinfo &SILFontLoader::charInfo(kt::Char ch) const {
    auto it = chars_->find(ch);
    return it == chars_->end() ? unknownChar_ : it->second;
}

void SILFontLoader::drawString(float x, float y, const std::string &text, const rendering::Colour &col) {
    drawStringTruncated(x, y, FLT_MAX, text, col);
}

void SILFontLoader::drawStringTruncated(float x, float y, float width, const std::string &text,
                                        const rendering::Colour &col) {
    float next = x;
    for (kt::Char ch : kt::utf16(text)) {
        const Charinfo &info = charInfo(ch);

        float cy = y + float(kt::roundToInt(scale * float(-info.ascent)));
        next += float(kt::roundToInt(info.prekern * scale));
        int cx = kt::roundToInt(next);

        // Check if this character is going to overflow the allowed area
        float charWidth = kt::min((width + x - float(cx)) / scale, float(info.w));

        renderer_->pushImage(float(cx), cy, float(cx) + charWidth * scale, cy + float(info.h) * scale, float(info.x),
                             float(info.y), float(info.x) + charWidth, float(info.y + info.h), col);
        next += float(kt::roundToInt((float(info.w) + info.postkern) * scale));

        // (As in Kotlin, this returns before the flush: what was pushed is
        // drawn by the font's next flush.)
        if (next - x > width)
            return;
    }

    renderer_->imageFiltering = rendering::Graphics::currentImageFiltering();
    renderer_->flush(picture_);
}

void SILFontLoader::drawStringPaired(SILFontLoader &bgFont, float x, float y, const std::string &text,
                                     const rendering::Colour &fg, const rendering::Colour &bg) {
    // If we don't round off the Y, then at values about half way between
    // integers we can end up drawing the background a pixel below
    // the foreground.
    int roundedY = kt::roundToInt(y);

    float next = x;
    for (kt::Char ch : kt::utf16(text)) {
        const Charinfo &info = charInfo(ch);

        int cy = roundedY + kt::roundToInt(scale * float(-info.ascent));
        next += float(kt::roundToInt(info.prekern * scale));
        int cx = kt::roundToInt(next);

        // Push the image for the main font
        renderer_->pushImage(float(cx), float(cy), float(cx) + float(info.w) * scale, float(cy) + float(info.h) * scale,
                             float(info.x), float(info.y), float(info.x) + float(info.w), float(info.y + info.h), fg);

        // Push the image for the background font
        const Charinfo &bgInfo = bgFont.charInfo(ch);
        float bgCX = float(cx) + 1 * scale; // Shift 1px for hl1/hl2 alignment
        float bgCY = float(cy) + 1 * scale;
        bgFont.renderer_->pushImage(bgCX, bgCY, bgCX + float(bgInfo.w) * scale, bgCY + float(bgInfo.h) * scale,
                                    float(bgInfo.x), float(bgInfo.y), float(bgInfo.x) + float(bgInfo.w),
                                    float(bgInfo.y + bgInfo.h), bg);

        next += float(kt::roundToInt((float(info.w) + info.postkern) * scale));
    }

    bgFont.renderer_->imageFiltering = rendering::Graphics::currentImageFiltering();
    bgFont.renderer_->flush(bgFont.picture_);
    renderer_->imageFiltering = rendering::Graphics::currentImageFiltering();
    renderer_->flush(picture_);
}

void SILFontLoader::drawStringCentred(float x, float y, float width, const std::string &text,
                                      const rendering::Colour &col) {
    float textX = x + (width - float(getWidth(text))) / 2;
    drawString(textX, y, text, col);
}

void SILFontLoader::drawStringCentredVertical(int x, int centreY, int width, int spacing, const std::string &text,
                                              const rendering::Colour &col) {
    std::vector<std::string> lines = wrapString(text, width);

    int y = centreY - (int(lines.size()) - 1) * spacing / 2;

    for (const std::string &line : lines) {
        drawStringCentred(float(x), float(y), float(width), line, col);
        y += spacing;
    }
}

void SILFontLoader::drawStringLeftAligned(float x, float y, const std::string &text, const rendering::Colour &colour) {
    drawString(x - float(getWidth(text)), y, text, colour);
}

int SILFontLoader::getWidth(const std::string &str) const {
    int maxLine = 0;
    int current = 0;
    int next = 0;
    for (kt::Char ch : kt::utf16(str)) {
        // If we hit a newline, keep track of this line if it's
        // the longest one we've found. Then reset the width
        // for the next line's length.
        if (ch == u'\n') {
            maxLine = std::max(maxLine, current);
            current = 0;
            next = 0;
            continue;
        }

        const Charinfo &info = charInfo(ch);
        next += kt::roundToInt(info.prekern * scale);

        current = next + kt::roundToInt(float(info.w) * scale);
        next += kt::roundToInt((float(info.w) + info.postkern) * scale);
    }
    return std::max(current, maxLine);
}

bool SILFontLoader::supportsCharacter(kt::Char c) const { return chars_->count(c) != 0; }

std::vector<std::string> SILFontLoader::wrapString(const std::string &string, int maxWidth) const {
    std::vector<std::string> lines;

    // We have to round the prekern and width+postkern separately, since that's how we render it.
    auto space = chars_->find(u' ');
    if (space == chars_->end())
        throw SILFontException("Key   is missing in the map.");
    const Charinfo &spaceInfo = space->second;
    int spaceWidth = kt::roundToInt(spaceInfo.prekern * scale) +
                     kt::roundToInt((float(spaceInfo.w) + spaceInfo.postkern) * scale);

    int currentWidth = 0;
    std::string line;

    auto addWord = [&](const std::string &word) {
        if (!line.empty()) {
            line += ' ';
            currentWidth += spaceWidth;
        }

        int nextWidth = 0;
        for (kt::Char ch : kt::utf16(word)) {
            const Charinfo &info = charInfo(ch);
            nextWidth += kt::roundToInt(info.prekern * scale);

            // Always include the postkern, since we'll be writing
            // another word after this. And if we wrap at slightly
            // the wrong time by the distance of a postkern, who cares.
            float postKern = info.postkern;
            nextWidth += kt::roundToInt((float(info.w) + postKern) * scale);
        }

        // If this word would make the line to long, split it here.
        // The exception is that if the line is currently empty, this word
        // won't ever fit - so don't leave a blank line before it.
        if (currentWidth + nextWidth > maxWidth && !line.empty()) {
            lines.push_back(line);
            line.clear();
            currentWidth = 0;
        }

        line += word;
        currentWidth += nextWidth;
    };

    std::vector<std::string> unwrappedLines = split(string, "\n");
    for (size_t lineNum = 0; lineNum < unwrappedLines.size(); lineNum++) {
        if (lineNum != 0) {
            lines.push_back(line);
            line.clear();
            currentWidth = 0;
        }

        for (const std::string &word : split(unwrappedLines[lineNum], " \t"))
            addWord(word);
    }

    lines.push_back(line);

    return lines;
}

} // namespace xftl
