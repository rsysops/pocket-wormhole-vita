#include "engine/rendering/TextureLoader.h"

#include <stdexcept>

#include "engine/rendering/GL.h"

namespace xftl::rendering {

std::shared_ptr<Texture> TextureLoader::loadTexture(sys::ResourceContext &context,
                                                    slick::opengl::ImageData &imageData) {
    // Very heavily copied from InternalTextureLoader.

    GLuint textureID = 0;
    glGenTextures(1, &textureID);
    GLint dstPixelFormat = GL_RGBA8;
    GLenum target = GL_TEXTURE_2D;

    // bind this texture
    glBindTexture(target, textureID);

    // The game never tiles textures via GL_REPEAT (tiling is done by
    // drawing repeated quads), and with linear filtering REPEAT blends
    // the outermost pixel columns with the opposite edge of the texture
    // or its power-of-two padding - visible as dark fringes around
    // scaled (touch-UI) draws, eg the beacon-label pills on the jump
    // map. Clamp instead.
    glTexParameteri(target, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(target, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    int width = imageData.getWidth();
    int height = imageData.getHeight();
    bool hasAlpha = imageData.getDepth() == 32;

    GLint max = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &max);
    if (imageData.getTexWidth() > max || imageData.getTexHeight() > max) {
        glDeleteTextures(1, &textureID); // Kotlin leaks it here
        throw std::runtime_error("Attempt to allocate a texture to big for the current hardware");
    }

    GLenum srcPixelFormat = hasAlpha ? GL_RGBA : GL_RGB;

    prepareTextureData(imageData);

    // produce a texture from the byte buffer
    glTexImage2D(target, 0, dstPixelFormat, slick::opengl::InternalTextureLoader::get2Fold(width),
                 slick::opengl::InternalTextureLoader::get2Fold(height), 0, srcPixelFormat, GL_UNSIGNED_BYTE,
                 imageData.getImageBufferData().data());

    auto tex = std::make_shared<Texture>(imageData.getTexWidth(), imageData.getTexHeight(),

                                         imageData.getWidth(), imageData.getHeight(),

                                         textureID);

    // Delete the OpenGL image when appropriate
    context.registerResource(tex);

    return tex;
}

void TextureLoader::prepareTextureData(slick::opengl::ImageData &imageData) {
    int width = imageData.getWidth();
    int height = imageData.getHeight();
    bool hasAlpha = imageData.getDepth() == 32;

    // The whole buffer, padding included
    std::vector<uint8_t> &buf = imageData.getImageBufferData();

    // Premultiply the RGB channels by alpha. Linear filtering averages a
    // pixel's neighbours, and fully-transparent pixels have meaningless
    // RGB values (the PNGs keep their colour there - some black, some
    // the art's own colour), so filtering unpremultiplied data bleeds
    // those colours into edges of scaled draws. Filtering premultiplied
    // data is correct; the image shader divides the alpha back out after
    // sampling, so 1:1 nearest draws are restored to their original
    // values. See image_rect_frag.glsl.
    if (hasAlpha) {
        size_t off = 0;
        size_t size = buf.size();
        while (off + 4 <= size) {
            int a = buf[off + 3];
            if (a != 255) {
                for (int c = 0; c <= 2; c++) {
                    int v = buf[off + c];
                    buf[off + c] = uint8_t((v * a + 127) / 255);
                }
            }
            off += 4;
        }
    }

    // Replicate the right column and bottom row into the power-of-two
    // padding: the padding is otherwise transparent black (the decoder
    // only writes width x height pixels), and with linear filtering the
    // outermost fragments of scaled draws blend with it - darkening the
    // right/bottom edges of non-power-of-two art (eg the beacon-label
    // pills' caps, whose rounded ends sit against the pad). Left/top
    // edges are texture edges and already clamp cleanly. Nearest
    // sampling never touches the padding, so 1:1 draws are unaffected.
    {
        size_t texWidth = size_t(imageData.getTexWidth());
        size_t texHeight = size_t(imageData.getTexHeight());
        size_t bpp = hasAlpha ? 4 : 3;

        if (size_t(width) < texWidth) {
            for (size_t y = 0; y < size_t(height); y++) {
                size_t srcOff = (y * texWidth + width - 1) * bpp;
                for (size_t x = width; x < texWidth; x++) {
                    size_t dstOff = (y * texWidth + x) * bpp;
                    for (size_t c = 0; c < bpp; c++)
                        buf[dstOff + c] = buf[srcOff + c];
                }
            }
        }
        if (size_t(height) < texHeight) {
            size_t srcRow = (height - 1) * texWidth * bpp;
            for (size_t y = height; y < texHeight; y++) {
                size_t dstOff = y * texWidth * bpp;
                for (size_t x = 0; x < texWidth * bpp; x++)
                    buf[dstOff + x] = buf[srcRow + x];
            }
        }
    }
}

Image TextureLoader::loadImage(sys::ResourceContext &context, slick::opengl::ImageData &imageData) {
    std::shared_ptr<Texture> texture = loadTexture(context, imageData);
    return Image(0, 0, texture->imageWidth, texture->imageHeight, texture);
}

Image TextureLoader::loadImage(sys::ResourceContext &context, const std::vector<uint8_t> &stream,
                               const std::string &path) {
    std::unique_ptr<slick::opengl::LoadableImageData> imageData = slick::opengl::ImageDataFactory::getImageDataFor(path);

    // Discard the result, we'll get the same thing by calling imageBufferData later
    imageData->loadImage(stream, false, nullptr);

    return loadImage(context, *imageData);
}

} // namespace xftl::rendering
