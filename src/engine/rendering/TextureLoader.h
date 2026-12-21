// Port of app/src/main/java/xyz/znix/xftl/rendering/TextureLoader.kt
// (TextureLoader), ported up to the parent's commit in UPSTREAM_PORTED.
//
// The work loadTexture does on the pixels before the upload is in
// prepareTextureData, so that the PC tests can check it without a GPU.
// loadImage takes the file's bytes (Kotlin: an InputStream).
#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "engine/rendering/Image.h"
#include "engine/rendering/Texture.h"
#include "engine/sys/ResourceContext.h"
#include "slick/opengl/ImageData.h"

namespace xftl::rendering {

// Note: bits of this are copy/pasted from Slick's InternalTextureLoader.
class TextureLoader {
public:
    // Throws std::runtime_error if the texture is too big for the GPU
    // (Kotlin: IOException)
    static std::shared_ptr<Texture> loadTexture(sys::ResourceContext &context, slick::opengl::ImageData &imageData);

    static Image loadImage(sys::ResourceContext &context, slick::opengl::ImageData &imageData);

    // Throws std::runtime_error if the image can't be decoded
    static Image loadImage(sys::ResourceContext &context, const std::vector<uint8_t> &stream, const std::string &path);

    // Premultiplies the alpha, and fills the power-of-two padding with the
    // last column and row (see the .cpp)
    static void prepareTextureData(slick::opengl::ImageData &imageData);
};

} // namespace xftl::rendering
