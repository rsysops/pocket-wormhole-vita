// Port of app/src/main/java/org/newdawn/slick/opengl/ImageData.java,
// LoadableImageData.java, InternalTextureLoader.java and
// ImageDataFactory.java, ported up to the parent's commit in UPSTREAM_PORTED.
//
// The parent's copy of Slick keeps only what the engine uses of it. The
// image buffer is a std::vector (Java: a ByteBuffer), and loadImage takes
// the file's bytes (Java: an InputStream).
#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace slick::opengl {

class ImageData {
public:
    virtual ~ImageData() = default;

    virtual int getDepth() const = 0;
    virtual int getWidth() const = 0;
    virtual int getHeight() const = 0;
    virtual int getTexWidth() const = 0;
    virtual int getTexHeight() const = 0;
    // The pixels, padded to getTexWidth() x getTexHeight(): TextureLoader
    // changes them in place
    virtual std::vector<uint8_t> &getImageBufferData() = 0;
};

class LoadableImageData : public ImageData {
public:
    virtual void configureEdging(bool edging) = 0;

    virtual std::vector<uint8_t> &loadImage(const std::vector<uint8_t> &fis) = 0;
    virtual std::vector<uint8_t> &loadImage(const std::vector<uint8_t> &fis, bool flipped,
                                            const int *transparent) = 0;
    virtual std::vector<uint8_t> &loadImage(const std::vector<uint8_t> &fis, bool flipped, bool forceAlpha,
                                            const int *transparent) = 0;
};

class InternalTextureLoader {
public:
    /**
     * Round a value up to the next power of two.
     */
    static int get2Fold(int fold);
};

class ImageDataFactory {
public:
    // A PNGImageData, whatever the path (on Android, an AndroidImageData)
    static std::unique_ptr<LoadableImageData> getImageDataFor(const std::string &path);
};

} // namespace slick::opengl
