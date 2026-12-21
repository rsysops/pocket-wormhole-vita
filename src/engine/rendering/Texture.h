// Port of app/src/main/java/xyz/znix/xftl/rendering/Texture.kt (Texture),
// ported up to the parent's commit in UPSTREAM_PORTED.
#pragma once

#include "engine/rendering/GL.h"
#include "engine/sys/ResourceContext.h"

namespace xftl::rendering {

/**
 * A representation of the underlying texture data that an image represents a view of.
 */
class Texture : public sys::INativeResource {
public:
    Texture(int rawTextureWidth, int rawTextureHeight, int imageWidth, int imageHeight, GLuint glName)
        : rawTextureWidth(rawTextureWidth), rawTextureHeight(rawTextureHeight), imageWidth(imageWidth),
          imageHeight(imageHeight), glName_(glName) {}

    // The size of the texture, as uploaded to the GPU.
    const int rawTextureWidth;
    const int rawTextureHeight;

    // The size of the portion of the image that contains something useful.
    // This is larger, as Slick rounds images up to power-of-two sizes.
    // TODO can we save some VRAM by not doing this? Is it an old compatibility issue?
    const int imageWidth;
    const int imageHeight;

    bool freed() const override { return freed_; }

    /**
     * Bind the texture, with a given filtering setting - either [GL_LINEAR]
     * or [GL_NEAREST] - the latter should be used when scaling up the image.
     */
    void bind(GLint filtering);

    // Throws std::invalid_argument if it is already freed
    void free() override;

private:
    // The OpenGL resource reference ('name') of this image.
    const GLuint glName_;
    GLint currentFiltering_ = -1;
    bool freed_ = false;
};

} // namespace xftl::rendering
