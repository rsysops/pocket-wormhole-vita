// Checks the engine's renderer: see run.sh.
#include "engine/Datafile.h"
#include "engine/rendering/Graphics.h"
#include "engine/rendering/Image.h"
#include "engine/rendering/ShaderProgramme.h"
#include "engine/rendering/TextureLoader.h"
#include "engine/sys/ResourceContext.h"
#include "engine/sys/XftlResources.h"
#include "slick/opengl/PNGImageData.h"

#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <png.h>

#include <cmath>
#include <csetjmp>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

using namespace xftl::rendering;
using slick::opengl::PNGImageData;
using xftl::sys::ResourceContext;

namespace {

int failures = 0;

void check(bool ok, const std::string &what) {
    if (!ok) {
        std::printf("FAIL: %s\n", what.c_str());
        failures++;
    }
}

// ---- Writing test PNGs with libpng

struct PngSpec {
    int width, height;
    int colourType; // PNG_COLOR_TYPE_*
    int bitDepth;
    std::vector<uint8_t> pixels; // rows of packed samples, as libpng takes them
    std::vector<png_color> palette;
    std::vector<uint8_t> paletteAlpha; // tRNS of a palette image
    bool interlaced = false;
};

void writeToVector(png_structp png, png_bytep data, png_size_t length) {
    auto *out = static_cast<std::vector<uint8_t> *>(png_get_io_ptr(png));
    out->insert(out->end(), data, data + length);
}

std::vector<uint8_t> writePng(const PngSpec &spec) {
    std::vector<uint8_t> out;
    std::vector<png_bytep> rows;
    png_structp png = png_create_write_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    png_infop info = png_create_info_struct(png);
    if (setjmp(png_jmpbuf(png))) {
        std::printf("FAIL: writing a test PNG\n");
        std::exit(1);
    }
    png_set_write_fn(png, &out, writeToVector, nullptr);
    png_set_IHDR(png, info, spec.width, spec.height, spec.bitDepth, spec.colourType,
                 spec.interlaced ? PNG_INTERLACE_ADAM7 : PNG_INTERLACE_NONE, PNG_COMPRESSION_TYPE_DEFAULT,
                 PNG_FILTER_TYPE_DEFAULT);
    if (!spec.palette.empty())
        png_set_PLTE(png, info, spec.palette.data(), int(spec.palette.size()));
    if (!spec.paletteAlpha.empty())
        png_set_tRNS(png, info, spec.paletteAlpha.data(), int(spec.paletteAlpha.size()), nullptr);
    png_write_info(png, info);
    size_t rowBytes = png_get_rowbytes(png, info);
    for (int y = 0; y < spec.height; y++)
        rows.push_back(const_cast<png_bytep>(spec.pixels.data() + y * rowBytes));
    png_write_image(png, rows.data());
    png_write_end(png, nullptr);
    png_destroy_write_struct(&png, &info);
    return out;
}

// An 8-bit RGBA PNG of [w]x[h] from packed RGBA pixels
std::vector<uint8_t> rgbaPng(int w, int h, const std::vector<uint8_t> &pixels) {
    return writePng({w, h, PNG_COLOR_TYPE_RGBA, 8, pixels, {}, {}, false});
}

// The RGBA of pixel x,y of decoded image data
std::vector<int> pixelOf(PNGImageData &data, int x, int y) {
    const std::vector<uint8_t> &b = data.getImageBufferData();
    size_t off = (size_t(y) * data.getTexWidth() + x) * 4;
    return {b[off], b[off + 1], b[off + 2], b[off + 3]};
}

std::string str(const std::vector<int> &v) {
    std::string s = "(";
    for (size_t i = 0; i < v.size(); i++)
        s += (i ? "," : "") + std::to_string(v[i]);
    return s + ")";
}

void expectPixel(PNGImageData &data, int x, int y, std::vector<int> want, const std::string &what) {
    std::vector<int> got = pixelOf(data, x, y);
    check(got == want, what + ": got " + str(got) + ", want " + str(want));
}

// ---- PNG decoding

void pngDecoding() {
    // RGBA, 3x2: not a power of two, so padded to 4x2
    {
        std::vector<uint8_t> pixels = {
            255, 0, 0, 255, 0, 255, 0, 128, 0, 0, 255, 0, //
            10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 110, 120,
        };
        PNGImageData data;
        data.loadImage(rgbaPng(3, 2, pixels));
        check(data.getWidth() == 3 && data.getHeight() == 2, "RGBA size");
        check(data.getTexWidth() == 4 && data.getTexHeight() == 2, "RGBA texture size 4x2");
        check(data.getDepth() == 32, "RGBA depth 32");
        check(data.getImageBufferData().size() == 4 * 2 * 4, "RGBA buffer size");
        expectPixel(data, 0, 0, {255, 0, 0, 255}, "RGBA 0,0");
        expectPixel(data, 1, 0, {0, 255, 0, 128}, "RGBA 1,0");
        expectPixel(data, 2, 0, {0, 0, 255, 0}, "RGBA 2,0 keeps its colour where transparent");
        expectPixel(data, 2, 1, {90, 100, 110, 120}, "RGBA 2,1");
        expectPixel(data, 3, 0, {0, 0, 0, 0}, "RGBA padding is transparent black");
    }

    // RGB: alpha 255 everywhere, depth 32 still (as AndroidImageData)
    {
        PNGImageData data;
        data.loadImage(writePng({1, 1, PNG_COLOR_TYPE_RGB, 8, {1, 2, 3}, {}, {}, false}));
        check(data.getTexWidth() == 2 && data.getTexHeight() == 2, "1x1 pads to 2x2 (get2Fold's minimum)");
        check(data.getDepth() == 32, "RGB depth 32");
        expectPixel(data, 0, 0, {1, 2, 3, 255}, "RGB");
    }

    // Palette with transparency (FTL's and Multiverse's indexed PNGs), 4-bit
    {
        PngSpec spec{4, 1, PNG_COLOR_TYPE_PALETTE, 4, {0x01, 0x23}, {{0, 0, 0}, {255, 0, 0}, {0, 255, 0}, {0, 0, 255}},
                     {0, 255, 100}, false};
        PNGImageData data;
        data.loadImage(writePng(spec));
        expectPixel(data, 0, 0, {0, 0, 0, 0}, "palette index 0, transparent");
        expectPixel(data, 1, 0, {255, 0, 0, 255}, "palette index 1");
        expectPixel(data, 2, 0, {0, 255, 0, 100}, "palette index 2, alpha 100");
        expectPixel(data, 3, 0, {0, 0, 255, 255}, "palette index 3, past tRNS: opaque");
    }

    // Grey, grey with alpha, 16-bit, interlaced
    {
        PNGImageData data;
        data.loadImage(writePng({2, 1, PNG_COLOR_TYPE_GRAY, 8, {7, 200}, {}, {}, false}));
        expectPixel(data, 1, 0, {200, 200, 200, 255}, "grey");
    }
    {
        PNGImageData data;
        data.loadImage(writePng({1, 1, PNG_COLOR_TYPE_GRAY_ALPHA, 8, {50, 60}, {}, {}, false}));
        expectPixel(data, 0, 0, {50, 50, 50, 60}, "grey with alpha");
    }
    {
        PNGImageData data;
        data.loadImage(writePng({1, 1, PNG_COLOR_TYPE_RGBA, 16, {0xAB, 0xCD, 0x12, 0x34, 0x56, 0x78, 0xFF, 0xFF}, {}, {},
                                 false}));
        expectPixel(data, 0, 0, {0xAB, 0x12, 0x56, 0xFF}, "16-bit: the high bytes");
    }
    {
        std::vector<uint8_t> pixels;
        for (int i = 0; i < 9 * 9; i++)
            pixels.insert(pixels.end(), {uint8_t(i), uint8_t(i * 2), uint8_t(255 - i), 255});
        PNGImageData data;
        data.loadImage(writePng({9, 9, PNG_COLOR_TYPE_RGBA, 8, pixels, {}, {}, true}));
        check(data.getTexWidth() == 16 && data.getTexHeight() == 16, "interlaced 9x9 pads to 16x16");
        expectPixel(data, 4, 5, {49, 98, 206, 255}, "interlaced pixel 4,5");
        expectPixel(data, 8, 8, {80, 160, 175, 255}, "interlaced pixel 8,8");
    }

    // Not a PNG, a truncated PNG
    auto throws = [](const std::vector<uint8_t> &bytes) {
        try {
            PNGImageData data;
            data.loadImage(bytes);
        } catch (const std::runtime_error &) {
            return true;
        }
        return false;
    };
    check(throws({'G', 'I', 'F', '8', '9', 'a', 0, 0, 0, 0}), "a GIF is refused");
    std::vector<uint8_t> png = rgbaPng(2, 2, std::vector<uint8_t>(16, 7));
    png.resize(png.size() / 2);
    check(throws(png), "a truncated PNG is refused");
}

// ---- The texture's data before the upload

void textureData() {
    std::vector<uint8_t> pixels = {
        200, 100, 50, 255, 200, 100, 50, 128, 200, 100, 50, 0, //
        10, 20, 30, 255, 40, 50, 60, 1, 70, 80, 90, 255,
    };
    PNGImageData data;
    data.loadImage(rgbaPng(3, 2, pixels));
    // 3x2 in 4x2: a padding column, no padding row
    TextureLoader::prepareTextureData(data);
    expectPixel(data, 0, 0, {200, 100, 50, 255}, "opaque pixel unchanged");
    expectPixel(data, 1, 0, {100, 50, 25, 128}, "alpha 128 premultiplied, rounded");
    expectPixel(data, 2, 0, {0, 0, 0, 0}, "transparent pixel: black");
    expectPixel(data, 1, 1, {0, 0, 0, 1}, "alpha 1 premultiplied");
    expectPixel(data, 3, 0, {0, 0, 0, 0}, "padding column copies the last column (row 0)");
    expectPixel(data, 3, 1, {70, 80, 90, 255}, "padding column copies the last column (row 1)");

    // 1x3 in 2x4: a padding column and a padding row
    PNGImageData tall;
    tall.loadImage(rgbaPng(1, 3, {1, 2, 3, 255, 4, 5, 6, 255, 7, 8, 9, 255}));
    TextureLoader::prepareTextureData(tall);
    expectPixel(tall, 1, 2, {7, 8, 9, 255}, "padding column, last row");
    expectPixel(tall, 0, 3, {7, 8, 9, 255}, "padding row copies the last row");
    expectPixel(tall, 1, 3, {7, 8, 9, 255}, "padding corner");
}

// ---- Drawing, on Mesa's OpenGL ES 3

const int W = 64, H = 64;

bool initGL() {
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

    // Draw into a WxH framebuffer
    GLuint fbo, rb;
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glGenRenderbuffers(1, &rb);
    glBindRenderbuffer(GL_RENDERBUFFER, rb);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, W, H);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, rb);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        return false;
    glViewport(0, 0, W, H);

    // The base GL state, as AndroidGameContainer sets it up
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    ShaderProgramme::SHADER_SCREEN_SIZE.x = W;
    ShaderProgramme::SHADER_SCREEN_SIZE.y = H;
    return true;
}

// The framebuffer's pixel x,y, y down from the top as the engine counts it
std::vector<int> screen(int x, int y) {
    uint8_t p[4];
    glReadPixels(x, H - 1 - y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, p);
    return {p[0], p[1], p[2], p[3]};
}

bool near(const std::vector<int> &a, const std::vector<int> &b, int tolerance) {
    for (size_t i = 0; i < 3; i++) {
        if (std::abs(a[i] - b[i]) > tolerance)
            return false;
    }
    return true;
}

// Checks the RGB of pixel x,y (alpha is the framebuffer's, which blending
// makes meaningless)
void expectScreen(int x, int y, std::vector<int> want, const std::string &what, int tolerance = 0) {
    std::vector<int> got = screen(x, y);
    check(near(got, want, tolerance), what + " at " + std::to_string(x) + "," + std::to_string(y) + ": got " +
                                          str({got[0], got[1], got[2]}) + ", want " + str(want));
}

const std::vector<int> BLACK = {0, 0, 0}, RED = {255, 0, 0}, GREEN = {0, 255, 0}, BLUE = {0, 0, 255},
                       WHITE = {255, 255, 255};

class MemoryDatafile : public xftl::IVanillaDatafile {
public:
    MemoryDatafile(std::string name, std::vector<uint8_t> data) : data_(std::move(data)) {
        entries_.push_back({std::move(name), 0, uint32_t(data_.size())});
    }
    const std::vector<xftl::VanillaDatafileEntry> &getAllFiles() const override { return entries_; }
    bool containsFile(const std::string &name) const override { return name == entries_[0].name; }
    std::vector<uint8_t> read(const xftl::VanillaDatafileEntry &) override { return data_; }
    bool xmlCacheSupported() const override { return false; }

private:
    std::vector<xftl::VanillaDatafileEntry> entries_;
    std::vector<uint8_t> data_;
};

void drawing() {
    Graphics g;
    g.markCurrentImageTransformSource();

    // Rectangles, at exact pixels
    g.clear(Colour::black);
    expectScreen(0, 0, BLACK, "clear");
    g.colour = Colour::red;
    g.fillRect(8, 8, 16, 16);
    expectScreen(8, 8, RED, "fillRect top-left pixel");
    expectScreen(23, 23, RED, "fillRect bottom-right pixel");
    expectScreen(7, 8, BLACK, "fillRect left edge");
    expectScreen(24, 23, BLACK, "fillRect right edge");
    expectScreen(8, 24, BLACK, "fillRect bottom edge");

    // Outline: drawRect's size is the width minus one
    g.clear(Colour::black);
    g.colour = Colour::green;
    g.drawRect(10, 10, 9, 9);
    expectScreen(10, 10, GREEN, "drawRect corner");
    expectScreen(19, 15, GREEN, "drawRect right side");
    expectScreen(15, 19, GREEN, "drawRect bottom side");
    expectScreen(15, 15, BLACK, "drawRect inside");
    expectScreen(20, 15, BLACK, "drawRect outside");

    // Straight lines are rectangles; diagonal ones, GL lines
    g.clear(Colour::black);
    g.colour = Colour::blue;
    g.drawLine(5, 30, 40, 30);
    expectScreen(5, 30, BLUE, "horizontal line start");
    expectScreen(40, 30, BLUE, "horizontal line end (inclusive)");
    expectScreen(41, 30, BLACK, "horizontal line past its end");
    expectScreen(20, 31, BLACK, "horizontal line is 1 pixel wide");
    g.drawLine(0.5f, 40.5f, 20.5f, 60.5f);
    expectScreen(10, 50, BLUE, "diagonal line");

    // Ovals
    g.clear(Colour::black);
    g.colour = Colour::white;
    g.fillOval(20, 20, 20, 20);
    expectScreen(30, 30, WHITE, "fillOval centre");
    expectScreen(21, 21, BLACK, "fillOval corner stays out");
    g.drawOval(20, 20, 20, 20);
    expectScreen(30, 30, WHITE, "drawOval leaves the fill");

    // Batching: nothing reaches the screen until the outermost batch ends
    g.clear(Colour::black);
    g.colour = Colour::red;
    g.drawBatched([&] {
        g.fillRect(0, 0, 4, 4);
        g.drawBatched([&] { g.fillRect(4, 0, 4, 4); });
        expectScreen(1, 1, BLACK, "batched draw waits");
    });
    expectScreen(1, 1, RED, "batched draw, after the batch");
    expectScreen(5, 1, RED, "nested batched draw, after the batch");

    // Transforms: translate, scale, rotate, push/pop
    g.clear(Colour::black);
    g.pushTransform();
    g.translate(30, 30);
    g.fillRect(0, 0, 2, 2);
    expectScreen(30, 30, RED, "translate");
    g.scale(2, 2);
    g.fillRect(5, 5, 2, 2);
    expectScreen(40, 40, RED, "translate then scale: start");
    expectScreen(43, 43, RED, "translate then scale: end");
    expectScreen(44, 44, BLACK, "translate then scale: past the end");
    g.popTransform();
    g.fillRect(0, 0, 2, 2);
    expectScreen(0, 0, RED, "popTransform restores the identity");
    g.checkNoPushedTransforms();
    bool threw = false;
    try {
        g.popTransform();
    } catch (const std::out_of_range &) {
        threw = true;
    }
    check(threw, "popTransform with nothing pushed throws");

    g.clear(Colour::black);
    g.pushTransform();
    g.rotate(32, 32, 90); // x goes to y: a rectangle right of the point lands below it
    g.fillRect(40, 31, 8, 2);
    g.popTransform();
    expectScreen(32, 44, RED, "rotate 90 degrees");
    expectScreen(44, 32, BLACK, "rotate 90 degrees: not where it was");

    // Images
    ResourceContext context;
    std::vector<uint8_t> imagePixels = {
        255, 0, 0, 255, 0, 255, 0, 255, 0, 0, 255, 255, //
        255, 255, 255, 255, 255, 0, 0, 128, 0, 0, 0, 0,
    };
    Image image = TextureLoader::loadImage(context, rgbaPng(3, 2, imagePixels), "img/test.png");
    check(image.width == 3 && image.height == 2, "image size");
    check(image.texture->rawTextureWidth == 4 && image.texture->rawTextureHeight == 2, "texture size");

    g.clear(Colour::black);
    image.draw(10, 10);
    expectScreen(10, 10, RED, "image 1:1, pixel 0,0");
    expectScreen(11, 10, GREEN, "image 1:1, pixel 1,0");
    expectScreen(12, 10, BLUE, "image 1:1, pixel 2,0");
    expectScreen(10, 11, WHITE, "image 1:1, pixel 0,1");
    expectScreen(11, 11, {128, 0, 0}, "image 1:1, half-transparent red over black", 1);
    expectScreen(12, 11, BLACK, "image 1:1, transparent pixel");
    expectScreen(13, 10, BLACK, "image 1:1, no padding drawn");

    g.clear(Colour::white);
    image.draw(10.0f, 10.0f, 0.5f);
    expectScreen(10, 10, {255, 128, 128}, "image with alpha 0.5 over white", 1);

    g.clear(Colour::black);
    image.draw(10.0f, 10.0f, Colour(0.5f, 1.0f, 1.0f, 1.0f));
    expectScreen(10, 11, {128, 255, 255}, "image tinted", 1);

    g.clear(Colour::black);
    image.getSubImage(1, 0, 2, 1).draw(20, 20);
    expectScreen(20, 20, GREEN, "sub-image pixel 0");
    expectScreen(21, 20, BLUE, "sub-image pixel 1");
    expectScreen(22, 20, BLACK, "sub-image, nothing more");

    g.clear(Colour::black);
    image.drawSection(30, 30, 1, 1, 2, 0, 4, 4);
    expectScreen(30, 30, BLUE, "drawSection stretched, start");
    expectScreen(33, 33, BLUE, "drawSection stretched, end");
    expectScreen(34, 34, BLACK, "drawSection stretched, past the end");

    // Scaled: the filtering turns linear
    g.clear(Colour::black);
    check(Graphics::currentImageFiltering() == GL_NEAREST, "1:1 filtering is nearest");
    g.pushTransform();
    g.scale(4, 4);
    check(Graphics::currentImageFiltering() == GL_LINEAR, "scaled filtering is linear");
    image.draw(0, 0); // 12x8 on screen
    g.popTransform();
    expectScreen(0, 0, RED, "scaled image, corner");
    // Screen pixel 4 samples the texture at (4.5 / 4) = 1.125 texels: 5/8 of
    // the way from the red texel's centre (0.5) to the green one's (1.5)
    expectScreen(4, 1, {96, 159, 0}, "scaled image, linear between red and green", 2);
    // The bottom-right corner samples the transparent texel and the padding
    // beside it, a copy of it: nothing is drawn (no dark fringe)
    expectScreen(11, 7, BLACK, "scaled image, transparent corner and its padding");
    g.pushTransform();
    g.rotate(0, 0, 90);
    check(Graphics::currentImageFiltering() == GL_NEAREST, "rotated 1:1 filtering stays nearest");
    g.popTransform();

    // Pie slice of a 16x16 white image: 0 to 180 degrees is the top half
    Image square = TextureLoader::loadImage(context, rgbaPng(16, 16, std::vector<uint8_t>(16 * 16 * 4, 255)), "sq");
    g.clear(Colour::black);
    g.drawImagePieSlice(square, 40, 40, 0.0f, float(M_PI), Colour::white);
    expectScreen(48, 42, WHITE, "pie slice, top half drawn");
    expectScreen(48, 53, BLACK, "pie slice, bottom half not drawn");

    // Datafile.readImage
    auto dat = std::make_shared<MemoryDatafile>("img/test.png", rgbaPng(1, 1, {0, 0, 255, 255}));
    xftl::Datafile df(dat);
    Image fromDat = df.readImage(context, df["img/test.png"]);
    g.clear(Colour::black);
    fromDat.draw(5, 5);
    expectScreen(5, 5, BLUE, "Datafile.readImage");

    // Freeing
    GLuint name = 0;
    {
        // The texture's GL name is private: find it by binding
        image.texture->bind(GL_NEAREST);
        GLint bound = 0;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &bound);
        name = GLuint(bound);
    }
    check(glIsTexture(name), "texture exists");
    context.freeAll();
    check(image.texture->freed() && square.texture->freed(), "freeAll frees the textures");
    check(!glIsTexture(name), "freeAll deletes the GL texture");
    threw = false;
    try {
        context.registerResource(std::make_shared<Texture>(2, 2, 1, 1, 0));
    } catch (const std::invalid_argument &) {
        threw = true;
    }
    check(threw, "a freed context refuses new resources");

    check(glGetError() == GL_NO_ERROR, "no GL error");
}

} // namespace

int main(int argc, char **argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: rendering_test RESOURCES_DIR\n");
        return 2;
    }
    xftl::sys::XftlResources::opener = xftl::sys::XftlResources::directoryOpener(argv[1]);

    pngDecoding();
    textureData();

    if (!initGL()) {
        std::printf("FAIL: no OpenGL ES 3 context\n");
        return 1;
    }
    // With the shaders as GLSL ES 3.00 (the parent's), then as GLSL ES 1.00
    // (the Vita's)
    for (bool glsl100 : {false, true}) {
        ShaderProgramme::USE_GLSL_100 = glsl100;
        BulkColourRenderer::onContextRecreated();
        BulkImageRenderer::onContextRecreated();
        int before = failures;
        try {
            drawing();
        } catch (const std::exception &e) {
            std::printf("FAIL: %s\n", e.what());
            failures++;
        }
        if (failures != before)
            std::printf("(those failures with GLSL ES %s)\n", glsl100 ? "1.00" : "3.00");
    }
    return failures == 0 ? 0 : 1;
}
