// Port of app/src/main/java/xyz/znix/xftl/rendering/BulkImageRenderer.kt
// (BulkImageRenderer), ported up to the parent's commit in UPSTREAM_PORTED.
#pragma once

#include <memory>

#include "engine/rendering/BulkRenderer.h"
#include "engine/rendering/Colour.h"
#include "engine/rendering/Image.h"
#include "engine/rendering/ShaderProgramme.h"

namespace xftl::rendering {

/**
 * Instances of this class accumulate a bunch of stuff
 * to render, and then send it to the graphics API when flushed.
 *
 * This can be used to improve rendering performance for
 * stuff like text where there's otherwise a silly number
 * of draw calls.
 */
class BulkImageRenderer : public BulkRenderer {
public:
    BulkImageRenderer();

    GLint imageFiltering = Image::DEFAULT_TEXTURE_FILTERING;

    void pushImage(float x1, float y1, // Corner A on-screen
                   float x2, float y2, // Corner B on-screen
                   float u1, float v1, // Corner A in-texture
                   float u2, float v2, // Corner B in-texture
                   const Colour &colour) {
        pushImage(x1, y1, x2, y2, u1, v1, u2, v2, colour.r, colour.g, colour.b, colour.a);
    }

    void pushImage(float x1, float y1, // Corner A on-screen
                   float x2, float y2, // Corner B on-screen
                   float u1, float v1, // Corner A in-texture
                   float u2, float v2, // Corner B in-texture
                   float r, float g, float b, float a // Modulate colour
    );

    void pushVert(float x, float y, float u, float v) { pushVert(x, y, u, v, 1.0f, 1.0f, 1.0f, 1.0f); }

    void pushVert(float x, float y, float u, float v, float r, float g, float b, float a // Modulate colour
    );

    void flush(const Image &image);

    /** The GL context was (re)created; drop cached handles from the old one. */
    static void onContextRecreated();

private:
    void updateUvTransformMatrix(const Image &image);

    static ShaderProgramme &getShader();

    // Per-context shader cache - see BulkColourRenderer's comment.
    static std::unique_ptr<ShaderProgramme> shader;
    static GLint posAttrib;
    static GLint uvAttrib;
    static GLint colourAttrib;
    static GLint posTransformLoc;
    static GLint uvTransformLoc;
};

} // namespace xftl::rendering
