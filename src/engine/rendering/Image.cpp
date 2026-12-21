#include "engine/rendering/Image.h"

#include <cmath>

#include "engine/rendering/Graphics.h"

namespace xftl::rendering {

void Image::draw(float x, float y, const Colour &filter) {
    draw(x, y, x + width, y + height, 0.0f, 0.0f, float(width), float(height), 1.0f, filter);
}

void Image::draw(float x, float y, float alpha) {
    draw(x, y, x + width, y + height, 0.0f, 0.0f, float(width), float(height), alpha, Colour::white);
}

void Image::draw(float x, float y, float width, float height, const Colour &filter) {
    draw(x, y, x + width, y + height, 0.0f, 0.0f, float(this->width), float(this->height), 1.0f, filter);
}

void Image::draw(float x, float y, float x2, float y2, float srcX1, float srcY1, float srcX2, float srcY2, float alpha,
                 const Colour &filter) {
    float finalAlpha = alpha * filter.a;

    Graphics::internalDrawImage(*this, x, y, x2, y2, srcX1, srcY1, srcX2, srcY2, filter, finalAlpha);
}

void Image::drawAlignedCentred(int centreX, int centreY, float width, float height, const Colour &filter) {
    draw(centreX - std::floor(width / 2.0f), centreY - std::floor(height / 2.0f), width, height, filter);
}

void Image::drawSection(int x, int y, int width, int height, int offsetX, int offsetY, std::optional<int> stretchX,
                        std::optional<int> stretchY, std::optional<Colour> colour) {
    int screenWidth = stretchX.value_or(width);
    int screenHeight = stretchY.value_or(height);

    draw(float(x), float(y), float(x) + screenWidth, float(y) + screenHeight, float(offsetX), float(offsetY),
         offsetX + float(width), offsetY + float(height), 1.0f, colour.value_or(Colour::white));
}

Image Image::getSubImage(int x, int y, int width, int height) const {
    return Image(textureOffsetX + x, textureOffsetY + y, width, height, texture);
}

} // namespace xftl::rendering
