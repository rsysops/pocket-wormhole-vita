// Port of app/src/main/java/xyz/znix/xftl/rendering/BulkColourRenderer.kt
// (BulkColourRenderer), ported up to the parent's commit in UPSTREAM_PORTED.
#pragma once

#include <memory>

#include "engine/rendering/BulkRenderer.h"
#include "engine/rendering/Colour.h"
#include "engine/rendering/ShaderProgramme.h"

namespace xftl::rendering {

class BulkColourRenderer : public BulkRenderer {
public:
    // GL_QUADS, GL_TRIANGLES or GL_LINES
    explicit BulkColourRenderer(GLenum drawType);

    const GLenum drawType;

    void pushVert(float x, float y, float r, float g, float b, float a);

    void pushVert(float x, float y, const Colour &colour) { pushVert(x, y, colour.r, colour.g, colour.b, colour.a); }

    void flush();

    /** The GL context was (re)created; drop cached handles from the old one. */
    static void onContextRecreated();

private:
    static ShaderProgramme &getShader();

    // The shader programme is compiled per GL context. It used to be a
    // static lazy singleton, which kept the handle from a dead context
    // when the engine re-initialised in the same process (e.g. reopening
    // the app after Save+Quit) - every draw then silently no-ops and only
    // the clear colour shows (the "grey screen after Save+Quit" bug).
    static std::unique_ptr<ShaderProgramme> shader;
    static GLint posAttrib;
    static GLint colourAttrib;
    static GLint posTransformLoc;
};

} // namespace xftl::rendering
