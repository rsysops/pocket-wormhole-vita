// Port of app/src/main/java/xyz/znix/xftl/rendering/Renderable.kt
// (Renderable), ported up to the parent's commit in UPSTREAM_PORTED.
#pragma once

#include "engine/rendering/Colour.h"

namespace xftl::rendering {

// Copied from Slick, changed to use XFTL's colour class.

/**
 * Description of anything that can be drawn
 *
 * @author kevin
 */
class Renderable {
public:
    virtual ~Renderable() = default;

    /**
     * Draw this artefact at the given location
     */
    virtual void draw(float x, float y) = 0;

    /**
     * Draw this artefact at the given location, with a colour filter
     */
    virtual void draw(float x, float y, const Colour &filter) = 0;

    /**
     * Draw this artefact at the given location with the specified size
     */
    virtual void draw(float x, float y, float width, float height) = 0;

    /**
     * Draw this artefact at the given location with the specified size,
     * with a colour filter
     */
    virtual void draw(float x, float y, float width, float height, const Colour &filter) = 0;
};

} // namespace xftl::rendering
