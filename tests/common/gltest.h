// The PC tests' OpenGL ES 3: Mesa's surfaceless EGL (software, no GPU),
// drawing into a framebuffer of its own. Run the test with
// EGL_PLATFORM=surfaceless.
#pragma once

#include <EGL/egl.h>
#include <EGL/eglext.h>

#include <cstdint>
#include <vector>

#include "engine/rendering/GL.h"
#include "engine/rendering/ShaderProgramme.h"

namespace gltest {

// A context drawing into a [w]x[h] framebuffer, with the engine's base GL
// state (as AndroidGameContainer sets it up)
inline bool initGL(int w, int h) {
    EGLDisplay display = eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, nullptr);
    if (display == EGL_NO_DISPLAY || !eglInitialize(display, nullptr, nullptr))
        return false;
    eglBindAPI(EGL_OPENGL_ES_API);
    // No config: Mesa's surfaceless software driver has none
    // (EGL_KHR_no_config_context), and the framebuffer below needs none
    EGLConfig config = EGL_NO_CONFIG_KHR;
    const EGLint contextAttribs[] = {EGL_CONTEXT_MAJOR_VERSION, 3, EGL_NONE};
    EGLContext context = eglCreateContext(display, config, EGL_NO_CONTEXT, contextAttribs);
    if (context == EGL_NO_CONTEXT || !eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, context))
        return false;

    GLuint fbo, rb;
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glGenRenderbuffers(1, &rb);
    glBindRenderbuffer(GL_RENDERBUFFER, rb);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, w, h);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, rb);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        return false;
    glViewport(0, 0, w, h);

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    xftl::rendering::ShaderProgramme::SHADER_SCREEN_SIZE.x = w;
    xftl::rendering::ShaderProgramme::SHADER_SCREEN_SIZE.y = h;
    return true;
}

// The RGBA of the framebuffer's pixel x,y, y down from the top as the
// engine counts it, in a framebuffer [h] high
inline std::vector<int> pixel(int x, int y, int h) {
    uint8_t p[4];
    glReadPixels(x, h - 1 - y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, p);
    return {p[0], p[1], p[2], p[3]};
}

} // namespace gltest
