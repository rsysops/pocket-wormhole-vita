#include "VitaGameContainer.h"

#include <psp2/ctrl.h>
#include <psp2/touch.h>
#include <vitaGL.h>

#include <exception>

#include "Log.h"
#include "engine/game/MainGame.h"
#include "engine/game/MainMenuState.h"
#include "engine/rendering/ShaderProgramme.h"
#include "engine/rendering/Texture.h"
#include "engine/sys/DatafileSelectState.h"

namespace vita {

namespace {

struct Button {
    unsigned mask;
    const char *name;
};

const Button BUTTONS[] = {
    {SCE_CTRL_CROSS, "CROSS"}, {SCE_CTRL_CIRCLE, "CIRCLE"}, {SCE_CTRL_SQUARE, "SQUARE"},
    {SCE_CTRL_TRIANGLE, "TRIANGLE"}, {SCE_CTRL_UP, "UP"}, {SCE_CTRL_DOWN, "DOWN"},
    {SCE_CTRL_LEFT, "LEFT"}, {SCE_CTRL_RIGHT, "RIGHT"}, {SCE_CTRL_LTRIGGER, "L"},
    {SCE_CTRL_RTRIGGER, "R"}, {SCE_CTRL_SELECT, "SELECT"}, {SCE_CTRL_START, "START"},
};

} // namespace

VitaGameContainer::VitaGameContainer(xftl::game::MainGame &game) : game_(game) {
    g_.markCurrentImageTransformSource();
    createTexture();
}

VitaGameContainer::~VitaGameContainer() {
    if (target_)
        target_->texture->free();
    if (depthStencil_)
        glDeleteRenderbuffers(1, &depthStencil_);
    if (framebuffer_)
        glDeleteFramebuffers(1, &framebuffer_);
}

bool VitaGameContainer::createTexture() {
    const int w = VitaInput::GAME_W, h = VitaInput::GAME_H;
    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    target_.emplace(0, 0, w, h, std::make_shared<xftl::rendering::Texture>(w, h, w, h, texture));

    // With depth and stencil, as Android's framebuffer (the engine's
    // stencils will need it)
    glGenFramebuffers(1, &framebuffer_);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer_);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);
    glGenRenderbuffers(1, &depthStencil_);
    glBindRenderbuffer(GL_RENDERBUFFER, depthStencil_);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, w, h);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, depthStencil_);
    GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (status == GL_FRAMEBUFFER_COMPLETE)
        return true;

    logLine("scaling: the texture's framebuffer is incomplete (0x%x): drawing to the screen", unsigned(status));
    target_->texture->free();
    target_.reset();
    glDeleteRenderbuffers(1, &depthStencil_);
    glDeleteFramebuffers(1, &framebuffer_);
    depthStencil_ = framebuffer_ = 0;
    return false;
}

bool VitaGameContainer::run() {
    if (target_)
        logLine("scaling: texture (1280x720, drawn at 0.75, linear)");

    // Android's onSurfaceCreated: the game listens to the input only if it
    // is a listener itself (MainGame isn't), then its init
    double start = seconds();
    try {
        game_.init(*this);
    } catch (const std::exception &e) {
        logLine("game: init failed: %s", e.what());
        return false;
    }
    logLine("game: init in %.0f ms", (seconds() - start) * 1000);
    logStateChange();

    double last = seconds();
    double fpsStart = last;
    unsigned frames = 0;
    bool shown = false;
    while (running_) {
        double now = seconds();
        float delta = float(now - last);
        last = now;

        double frameStart = now;
        frame(delta);
        if (!running_)
            break;
        double frameTime = seconds() - frameStart;
        vglSwapBuffers(GL_FALSE);
        // The first frame waits for vitaGL's splash screen to fade out (1 s)
        if (!shown) {
            logLine("first frame (%.0f ms, shaders compiled)", frameTime * 1000);
            shown = true;
        }

        // The frame rate, every 10 s
        frames++;
        now = seconds();
        if (now - fpsStart >= 10.0) {
            logLine("fps %.1f", frames / (now - fpsStart));
            frames = 0;
            fpsStart = now;
        }
    }
    flushRepeats();
    return true;
}

void VitaGameContainer::exit() {
    logLine("game: exit");
    game_.shutdown();
    // The game's states are shut down: they get no more events
    input_.removeAllListeners();
    running_ = false;
}

void VitaGameContainer::frame(float delta) {
    try {
        readButtons();
        if (!running_)
            return;

        // The front touch screen counts 1920x1088 for the 960x544 screen
        SceTouchData touch{};
        VitaInput::Touch sample;
        if (sceTouchPeek(SCE_TOUCH_PORT_FRONT, &touch, 1) >= 0 && touch.reportNum > 0) {
            sample.down = true;
            sample.x = touch.report[0].x / 2.0f;
            sample.y = touch.report[0].y / 2.0f;
        }
        if (sample.down && !touching_) {
            logLine("touch %.0f %.0f: game %d %d", sample.x, sample.y, VitaInput::toGameX(sample.x),
                    VitaInput::toGameY(sample.y));
        }
        touching_ = sample.down;
        input_.poll(sample);
    } catch (const std::exception &e) {
        // Event listeners run engine code: keep the game alive, as Android
        logException("input", e);
    }
    if (!running_)
        return;

    try {
        game_.update(*this, delta);
    } catch (const std::exception &e) {
        logException("update", e);
    }
    if (!running_)
        return;
    logStateChange();

    render();

    // A frame has been drawn; pending clicks may now be sent
    input_.markRendered();
}

void VitaGameContainer::readButtons() {
    SceCtrlData pad{};
    sceCtrlPeekBufferPositive(0, &pad, 1);
    unsigned pressed = pad.buttons & ~previousButtons_;
    previousButtons_ = pad.buttons;

    for (const Button &b : BUTTONS) {
        if (pressed & b.mask)
            logLine("press %s", b.name);
    }
    // Android's back button
    if (pressed & SCE_CTRL_CIRCLE)
        input_.injectKeyPress(xftl::sys::Input::KEY_ESCAPE);
}

void VitaGameContainer::render() {
    using xftl::rendering::ShaderProgramme;
    // (Without the texture, straight to the screen, through a 960x540
    // viewport: the GPU then drops a pixel in four)
    const bool toTexture = target_.has_value();

    // Clear the whole target to black, then draw the game in its place
    glDisable(GL_SCISSOR_TEST);
    if (toTexture) {
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer_);
        glViewport(0, 0, VitaInput::GAME_W, VitaInput::GAME_H);
    } else {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, SCREEN_W, SCREEN_H);
    }
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    // Into the texture, the blending keeps its alpha at 1 (the clear's): the
    // image shader divides the colour by the alpha it samples (the textures
    // are premultiplied), so an alpha below 1 there would brighten the art's
    // soft edges when the texture is drawn. (A clear of the alpha alone,
    // with glColorMask, cleared the colours too: vitaGL's glClear ignores
    // the mask, 2026-12-21.)
    if (toTexture)
        glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
    if (!toTexture)
        glViewport(0, SCREEN_H - VitaInput::VIEW_Y - VitaInput::VIEW_H, VitaInput::VIEW_W, VitaInput::VIEW_H);

    try {
        game_.render(*this, g_);
    } catch (const std::exception &e) {
        logException("render", e);
        // The exception skipped whatever popTransform calls were pending;
        // clear the stack or every later frame fails checkNoPushedTransforms
        g_.recoverFromAbortedRender();
    }
    if (!toTexture)
        return;

    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Then the texture on the screen, at 0.75 (the scale makes the engine
    // filter it, linear) and upside down: a framebuffer's first row is its
    // bottom
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, SCREEN_W, SCREEN_H);
    ShaderProgramme::SHADER_SCREEN_SIZE.set(SCREEN_W, SCREEN_H);
    g_.loadIdentityMatrix();
    g_.clear(xftl::rendering::Colour::black);
    g_.pushTransform();
    g_.translate(0, float(VitaInput::VIEW_Y));
    g_.scale(float(VitaInput::VIEW_W) / VitaInput::GAME_W, float(VitaInput::VIEW_H) / VitaInput::GAME_H);
    target_->draw(0, 0, float(VitaInput::GAME_W), float(VitaInput::GAME_H), 0, float(VitaInput::GAME_H),
                  float(VitaInput::GAME_W), 0, 1.0f, xftl::rendering::Colour::white);
    g_.popTransform();
}

void VitaGameContainer::logStateChange() {
    const xftl::game::MainGame::GameState *state = game_.getCurrentState();
    if (state == loggedState_)
        return;
    loggedState_ = state;
    const char *name = "other";
    if (dynamic_cast<const xftl::game::MainMenuState *>(state))
        name = "main menu";
    else if (dynamic_cast<const xftl::sys::DatafileSelectState *>(state))
        name = "datafile select";
    logLine("state: %s", name);
}

void VitaGameContainer::logException(const char *where, const std::exception &e) {
    std::string message = std::string(where) + ": " + e.what();
    double now = seconds();
    bool repeat = message == lastException_ && now - lastExceptionTime_ < 1.0;
    lastExceptionTime_ = now;
    if (repeat) {
        repeats_++;
        return;
    }
    flushRepeats();
    lastException_ = message;
    logLine("exception in %s", message.c_str());
}

void VitaGameContainer::flushRepeats() {
    if (repeats_ > 0)
        logLine("(the last exception again, %u times)", repeats_);
    repeats_ = 0;
}

} // namespace vita
