#include "slick/opengl/PNGImageData.h"

#include <csetjmp>
#include <cstring>
#include <stdexcept>
#include <string>

#include <png.h>

namespace slick::opengl {

namespace {

// The PNG file in memory, which libpng reads from
struct MemoryReader {
    const uint8_t *data;
    size_t size;
    size_t pos;
};

void readFromMemory(png_structp png, png_bytep out, png_size_t length) {
    auto *reader = static_cast<MemoryReader *>(png_get_io_ptr(png));
    if (length > reader->size - reader->pos)
        png_error(png, "unexpected end of file");
    std::memcpy(out, reader->data + reader->pos, length);
    reader->pos += length;
}

// libpng's errors end in a longjmp to decode(), with the message here
struct ErrorState {
    char message[256];
};

void onError(png_structp png, png_const_charp message) {
    auto *state = static_cast<ErrorState *>(png_get_error_ptr(png));
    std::strncpy(state->message, message, sizeof state->message - 1);
    state->message[sizeof state->message - 1] = '\0';
    png_longjmp(png, 1);
}

void onWarning(png_structp, png_const_charp) {}

// Decodes [data] into [packed] as width*height RGBA, rows top-down. Returns
// false with [error] set if libpng fails. No C++ object is created between
// setjmp and the end, so the longjmp skips no destructor: [packed] is sized
// before it, and the row pointers live in it.
bool decode(const std::vector<uint8_t> &data, std::vector<uint8_t> &packed, std::vector<png_bytep> &rows,
            int &width, int &height, ErrorState &error) {
    MemoryReader reader{data.data(), data.size(), 0};
    png_structp png = png_create_read_struct(PNG_LIBPNG_VER_STRING, &error, onError, onWarning);
    if (!png) {
        std::strcpy(error.message, "out of memory");
        return false;
    }
    png_infop info = png_create_info_struct(png);
    if (!info) {
        png_destroy_read_struct(&png, nullptr, nullptr);
        std::strcpy(error.message, "out of memory");
        return false;
    }

    if (setjmp(png_jmpbuf(png))) {
        png_destroy_read_struct(&png, &info, nullptr);
        return false;
    }

    png_set_read_fn(png, &reader, readFromMemory);
    png_read_info(png, info);

    png_uint_32 w = png_get_image_width(png, info);
    png_uint_32 h = png_get_image_height(png, info);
    int colourType = png_get_color_type(png, info);
    int bitDepth = png_get_bit_depth(png, info);

    // Everything to 8-bit RGBA
    if (colourType == PNG_COLOR_TYPE_PALETTE)
        png_set_palette_to_rgb(png);
    if (colourType == PNG_COLOR_TYPE_GRAY && bitDepth < 8)
        png_set_expand_gray_1_2_4_to_8(png);
    if (png_get_valid(png, info, PNG_INFO_tRNS))
        png_set_tRNS_to_alpha(png);
    if (bitDepth == 16)
        png_set_strip_16(png);
    if (colourType == PNG_COLOR_TYPE_GRAY || colourType == PNG_COLOR_TYPE_GRAY_ALPHA)
        png_set_gray_to_rgb(png);
    png_set_filler(png, 0xff, PNG_FILLER_AFTER);
    png_set_interlace_handling(png);
    png_read_update_info(png, info);

    if (png_get_rowbytes(png, info) != size_t(w) * 4)
        png_error(png, "unexpected row size after the conversion to RGBA");
    // A picture over 16384 pixels a side can't be a texture anyway
    if (w == 0 || h == 0 || w > 16384 || h > 16384)
        png_error(png, "image too large");

    packed.resize(size_t(w) * h * 4);
    rows.resize(h);
    for (png_uint_32 y = 0; y < h; y++)
        rows[y] = packed.data() + size_t(y) * w * 4;
    png_read_image(png, rows.data());
    png_read_end(png, nullptr);

    png_destroy_read_struct(&png, &info, nullptr);
    width = int(w);
    height = int(h);
    return true;
}

} // namespace

std::vector<uint8_t> &PNGImageData::loadImage(const std::vector<uint8_t> &fis, bool, bool forceAlpha,
                                              const int *) {
    if (isPng(fis))
        loadPng(fis);
    else
        // AndroidImageData's BitmapFactory path: no such decoder here
        throw std::runtime_error("Could not decode image");

    if (forceAlpha && !hasAlpha_) {
        hasAlpha_ = true;
        // Data is stored as RGBA bytes anyway; just fix up the reported depth
    }
    return imageData_;
}

bool PNGImageData::isPng(const std::vector<uint8_t> &data) {
    static const uint8_t SIGNATURE[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    return data.size() >= 8 && std::memcmp(data.data(), SIGNATURE, 8) == 0;
}

void PNGImageData::loadPng(const std::vector<uint8_t> &data) {
    std::vector<uint8_t> packed;
    std::vector<png_bytep> rows;
    ErrorState error{};
    int w = 0, h = 0;
    if (!decode(data, packed, rows, w, h, error))
        throw std::runtime_error(std::string("Could not decode PNG: ") + error.message);

    width_ = w;
    height_ = h;
    // As AndroidImageData: PNGDecoder's RGBA format has alpha, whatever the
    // file
    hasAlpha_ = true;

    fromPackedRgba(packed, w, h);
}

void PNGImageData::fromPackedRgba(const std::vector<uint8_t> &packed, int w, int h) {
    texWidth_ = InternalTextureLoader::get2Fold(w);
    texHeight_ = InternalTextureLoader::get2Fold(h);

    // The padding (the rest of each row, and the remaining rows) stays zero:
    // transparent
    imageData_.assign(size_t(texWidth_) * texHeight_ * 4, 0);

    for (int y = 0; y < h; y++)
        std::memcpy(imageData_.data() + size_t(y) * texWidth_ * 4, packed.data() + size_t(y) * w * 4, size_t(w) * 4);
}

} // namespace slick::opengl
