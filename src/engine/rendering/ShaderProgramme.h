// Port of app/src/main/java/xyz/znix/xftl/rendering/ShaderProgramme.kt
// (ShaderProgramme), ported up to the parent's commit in UPSTREAM_PORTED.
//
// On the Vita, the shaders are converted to GLSL ES 1.00 (toGlsl100Shader)
// rather than ES 3.00: vitaGL's GLSL translator crashes in glLinkProgram on
// the ES 3.00 ones (2026-12-21).
//
// Its errors (Kotlin's error(), IllegalStateException) are
// std::runtime_error, and those of a compile or a link carry the shader's
// log too: the Kotlin version only prints it, to stdout, which nobody sees
// on the Vita.
#pragma once

#include <string>

#include "engine/rendering/GL.h"

namespace xftl::rendering {

class ShaderProgramme {
public:
    // Reads the two shaders with XftlResources, compiles and links them
    ShaderProgramme(const std::string &vertPath, const std::string &fragPath);
    ShaderProgramme(const ShaderProgramme &) = delete;
    ShaderProgramme &operator=(const ShaderProgramme &) = delete;

    GLuint handle() const { return handle_; }

    // Throws std::invalid_argument if the attribute is missing
    GLint getAttributeLocation(const std::string &name) const;

    GLint getUniformLocation(const std::string &name) const;

    // Kotlin's AutoCloseable.close(): deletes the programme. Not called on
    // destruction, which may come after the GL context is gone.
    void close();

    /**
     * Convert desktop GLSL (#version 330 core) to GLSL ES 3.0, which is
     * what Android's GLES3 provides. The engine's shaders are otherwise
     * compatible.
     */
    static std::string toGlesShader(const std::string &source, GLenum type);

    /**
     * Convert desktop GLSL (#version 330 core) to GLSL ES 1.00, for vitaGL's
     * GLSL translator (not in the parent): no #version; in/out become
     * attribute/varying; the fragment shader's output becomes gl_FragColor,
     * and texture() texture2D(). Only what the engine's shaders use.
     */
    static std::string toGlsl100Shader(const std::string &source, GLenum type);

    // Which conversion createShader makes: toGlsl100Shader if true (the
    // default on the Vita), toGlesShader otherwise. The PC tests draw with
    // both. Changing it takes effect for shaders made afterwards (see the
    // renderers' onContextRecreated).
    static bool USE_GLSL_100;

    // A Point(1, 1) in Kotlin (the math package's points aren't ported yet)
    struct ScreenSize {
        int x = 1;
        int y = 1;
    };

    /**
     * This must be set by SlickGame, and is used to transform
     * the coordinates into pixel-space correctly.
     */
    static ScreenSize SHADER_SCREEN_SIZE;

private:
    GLuint createShader(const std::string &path, GLenum type);

    static void checkError();

    GLuint handle_ = 0;
};

} // namespace xftl::rendering
