// Test PNGs, written with libpng into memory.
#pragma once

#include <png.h>

#include <csetjmp>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace testpng {

struct PngSpec {
    int width, height;
    int colourType; // PNG_COLOR_TYPE_*
    int bitDepth;
    std::vector<uint8_t> pixels; // rows of packed samples, as libpng takes them
    std::vector<png_color> palette;
    std::vector<uint8_t> paletteAlpha; // tRNS of a palette image
    bool interlaced = false;
};

inline void writeToVector(png_structp png, png_bytep data, png_size_t length) {
    auto *out = static_cast<std::vector<uint8_t> *>(png_get_io_ptr(png));
    out->insert(out->end(), data, data + length);
}

inline std::vector<uint8_t> writePng(const PngSpec &spec) {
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
inline std::vector<uint8_t> rgbaPng(int w, int h, const std::vector<uint8_t> &pixels) {
    return writePng({w, h, PNG_COLOR_TYPE_RGBA, 8, pixels, {}, {}, false});
}

// A [w]x[h] PNG of one RGBA colour
inline std::vector<uint8_t> solidPng(int w, int h, uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255) {
    std::vector<uint8_t> pixels;
    for (int i = 0; i < w * h; i++)
        pixels.insert(pixels.end(), {r, g, b, a});
    return rgbaPng(w, h, pixels);
}

} // namespace testpng
