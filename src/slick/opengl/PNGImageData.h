// Port of app/src/main/java/org/newdawn/slick/opengl/AndroidImageData.java
// (AndroidImageData), ported up to the parent's commit in UPSTREAM_PORTED.
//
// PNG files are decoded with libpng, in place of the parent's modified
// PNGDecoder.java (which handles FTL's and Multiverse's indexed PNGs: libpng
// does too). AndroidImageData decodes other images with Android's
// BitmapFactory: there's no such decoder here, so they throw. FTL's images
// are all PNG.
#pragma once

#include "slick/opengl/ImageData.h"

namespace slick::opengl {

/**
 * Data is always produced as RGBA with power-of-two texture dimensions,
 * matching Slick's ImageIOImageData behaviour: rows top-down, the padding
 * transparent black.
 *
 * libpng turns every kind of PNG into 8-bit RGBA: palettes and their
 * transparency (tRNS), grey, 16-bit channels (their high byte), and
 * interlaced images. Like PNGDecoder, it applies no gamma (gAMA, sRGB,
 * iCCP are ignored).
 */
class PNGImageData : public LoadableImageData {
public:
    void configureEdging(bool) override {}

    int getDepth() const override { return hasAlpha_ ? 32 : 24; }
    int getWidth() const override { return width_; }
    int getHeight() const override { return height_; }
    int getTexWidth() const override { return texWidth_; }
    int getTexHeight() const override { return texHeight_; }
    std::vector<uint8_t> &getImageBufferData() override { return imageData_; }

    // Throw std::runtime_error if the image can't be decoded
    std::vector<uint8_t> &loadImage(const std::vector<uint8_t> &fis) override {
        return loadImage(fis, false, nullptr);
    }
    std::vector<uint8_t> &loadImage(const std::vector<uint8_t> &fis, bool flipped, const int *transparent) override {
        return loadImage(fis, flipped, false, transparent);
    }
    std::vector<uint8_t> &loadImage(const std::vector<uint8_t> &fis, bool flipped, bool forceAlpha,
                                    const int *transparent) override;

private:
    static bool isPng(const std::vector<uint8_t> &data);

    void loadPng(const std::vector<uint8_t> &data);

    /**
     * Copies a tightly-packed width*height RGBA buffer into a power-of-two
     * padded buffer (transparent padding), as Slick does.
     */
    void fromPackedRgba(const std::vector<uint8_t> &packed, int w, int h);

    int width_ = 0;
    int height_ = 0;
    int texWidth_ = 0;
    int texHeight_ = 0;
    bool hasAlpha_ = false;
    std::vector<uint8_t> imageData_;
};

} // namespace slick::opengl
