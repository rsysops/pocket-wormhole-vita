// Port of app/src/main/java/xyz/znix/xftl/rendering/Image.kt (Image), ported
// up to the parent's commit in UPSTREAM_PORTED.
#pragma once

#include <memory>
#include <optional>

#include "engine/math/ConstPoint.h"
#include "engine/rendering/Colour.h"
#include "engine/rendering/GL.h"
#include "engine/rendering/Renderable.h"
#include "engine/rendering/Texture.h"

namespace xftl::rendering {

/**
 * A custom image class, whose functions generally match that of [org.newdawn.slick.Image].
 *
 * See it's JavaDoc for descriptions of these methods.
 *
 * Images of the same texture (getSubImage) share it.
 */
class Image : public Renderable {
public:
    Image(int textureOffsetX, int textureOffsetY, int width, int height, std::shared_ptr<Texture> texture)
        : textureOffsetX(textureOffsetX), textureOffsetY(textureOffsetY), width(width), height(height),
          texture(std::move(texture)) {}

    // Read-only in Kotlin (val)

    // This is in pixels, relative to the texture pixel size.
    int textureOffsetX;
    int textureOffsetY;

    int width;
    int height;

    std::shared_ptr<Texture> texture;

    math::ConstPoint imageSize() const { return math::ConstPoint(width, height); }

    void draw() { draw(0, 0); }

    void draw(const math::IPoint &pos, const Colour &filter = Colour::white) { draw(pos.x, pos.y, filter); }

    void draw(int x, int y, const Colour &filter = Colour::white) { draw(float(x), float(y), filter); }

    void draw(int x, int y, float alpha) { draw(float(x), float(y), alpha); }

    void draw(float x, float y) override { draw(x, y, 1.0f); }

    void draw(float x, float y, const Colour &filter) override;

    void draw(float x, float y, float alpha);

    void draw(float x, float y, float width, float height) override { draw(x, y, width, height, Colour::white); }

    void draw(float x, float y, float width, float height, const Colour &filter) override;

    void draw(float x, float y, float x2, float y2, float srcx, float srcy, float srcx2, float srcy2) {
        draw(x, y, x2, y2, srcx, srcy, srcx2, srcy2, 1.0f, Colour::white);
    }

    void draw(float x, float y, float x2, float y2, float srcX1, float srcY1, float srcX2, float srcY2, float alpha,
              const Colour &filter);

    void drawAlignedCentred(int centreX, int centreY, const Colour &filter = Colour::white) {
        drawAlignedCentred(centreX, centreY, float(width), float(height), filter);
    }

    void drawAlignedCentred(int centreX, int centreY, float width, float height,
                            const Colour &filter = Colour::white);

    void drawSection(int x, int y, int width, int height, int offsetX = 0, int offsetY = 0,
                     std::optional<int> stretchX = std::nullopt, std::optional<int> stretchY = std::nullopt,
                     std::optional<Colour> colour = std::nullopt);

    Image getSubImage(int x, int y, int width, int height) const;

    // While nearest filtering kinda sucks for rotation, it's what vanilla
    // uses for that - anything else looks terrible because the images have
    // arbitrary colours on transparent regions, so artefacts appear around
    // edges.
    // Linear scaling also looks bad on high-DPI displays, as the game goes
    // from being pixel art to a blurry mess.
    static constexpr GLint DEFAULT_TEXTURE_FILTERING = GL_NEAREST;
};

} // namespace xftl::rendering
