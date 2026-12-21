#include "engine/rendering/Texture.h"

#include <stdexcept>

namespace xftl::rendering {

void Texture::bind(GLint filtering) {
    glBindTexture(GL_TEXTURE_2D, glName_);

    // As in Kotlin, currentFiltering is never updated: both filters are set
    // on each bind
    if (currentFiltering_ != filtering) {
        // Note we have to set both min and mag, since we use this when drawing
        // rotated (but not scaled) drones.
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filtering);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filtering);
    }
}

void Texture::free() {
    if (freed_)
        throw std::invalid_argument("Failed requirement.");
    freed_ = true;

    glDeleteTextures(1, &glName_);
}

} // namespace xftl::rendering
