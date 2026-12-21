// Port of app/src/main/java/xyz/znix/xftl/rendering/Graphics.kt (Graphics),
// ported up to the parent's commit in UPSTREAM_PORTED.
#pragma once

#include <memory>
#include <vector>

#include "engine/math/Matrix3f.h"
#include "engine/rendering/BulkColourRenderer.h"
#include "engine/rendering/BulkImageRenderer.h"
#include "engine/rendering/Colour.h"
#include "engine/rendering/GL.h"
#include "engine/rendering/Image.h"

namespace xftl::rendering {

class ITooltipProvider; // not ported yet

/**
 * A custom graphics class, whose functions generally match that of [org.newdawn.slick.Graphics].
 *
 * See it's JavaDoc for descriptions of these methods.
 */
class Graphics {
public:
    Graphics() = default;
    Graphics(const Graphics &) = delete;
    Graphics &operator=(const Graphics &) = delete;
    ~Graphics();

    float lineWidth = 1;

    Colour colour = Colour::white;

    /**
     * The tooltip provider for whatever is currently moused over.
     *
     * It's a bit of a hack to put this in here, but every other option is worse.
     *
     * This isn't actually read by this class, instead whatever state (eg the
     * in-game or menu state) should read and render from it.
     */
    ITooltipProvider *tooltip = nullptr;

    void fillRect(int x, int y, int width, int height) { fillRect(float(x), float(y), float(width), float(height)); }

    void fillRect(float x, float y, float width, float height);

    void drawRect(int x, int y, int widthMinusOne, int heightMinusOne) {
        drawRect(float(x), float(y), float(widthMinusOne), float(heightMinusOne));
    }

    void drawRect(float x, float y, float widthMinusOne, float heightMinusOne);

    void drawLine(int x1, int y1, int x2, int y2) { drawLine(float(x1), float(y1), float(x2), float(y2)); }

    void drawLine(float x1, float y1, float x2, float y2);

    void fillOval(float x, float y, float width, float height) { fillArc(x, y, width, height, 50, 0.0f, 360.0f); }

    void drawOval(float x, float y, float width, float height) { drawArc(x, y, width, height, 50, 0.0f, 360.0f); }

    /**
     * Draw a 'pie slice' of an image, where any pixel between given angles
     * from the centre is drawn. The 'pie'-ness doesn't imply the outside
     * of the image is round, merely that the angles are set.
     *
     * This is used for rendering the system ion 'clock' (the blue ring around
     * the timer number of an ionised system), but mods can re-use it for
     * other stuff too.
     */
    void drawImagePieSlice(const Image &image, float x, float y, float startAngle, float endAngle,
                           const Colour &filter);

    template <typename Fn> void drawCustomQuads(Fn fn) {
        fn(quadRenderer());
        if (flushSuppression_ == 0)
            quadRenderer().flush();
    }

    /**
     * Run a function where the order of the draws don't matter.
     *
     * This can batch together most non-image draws into a single drawcall,
     * significantly improving efficiency.
     *
     * This function is reentrant: it can be called inside of itself, so
     * a function won't disrupt it's caller, like the following code would
     * if there was a simple on/off function:
     *
     * ```
     * enableBatching()
     *   // In subroutine
     *   enableBatching()
     *   fillRect()
     *   disableBatching()
     * // Batching is now disabled by the subroutine!
     * disableBatching()
     * ```
     */
    template <typename Fn> void drawBatched(Fn fn) {
        nestedEnableBatching();
        fn();
        nestedDisableBatching();
    }

    /**
     * Use [drawBatched] instead!
     */
    void nestedEnableBatching() { flushSuppression_++; }

    /**
     * Use [drawBatched] instead!
     */
    void nestedDisableBatching();

    void pushTransform() { transformStack_.push_back(transform_); }

    // Throws std::out_of_range if there's no transform pushed
    void popTransform();

    void translate(float x, float y);

    /**
     * Rotates subsequent drawing by [degrees], around the point at [pointX],[pointY].
     */
    void rotate(float pointX, float pointY, float degrees);

    void rotateRadians(float pointX, float pointY, float angle);

    void scale(float xScaling, float yScaling);

    void clear(const Colour &colour);

    // Throws std::invalid_argument if a transform is still pushed
    void checkNoPushedTransforms() const;

    /**
     * Drop any transforms left pushed by an aborted render pass: an exception
     * caught mid-render skips the matching popTransform calls, and without
     * this every subsequent frame fails checkNoPushedTransforms.
     */
    void recoverFromAbortedRender();

    void loadIdentityMatrix() { transform_ = math::Matrix3f(); }

    /**
     * Use this instance's transform matrix for image rendering.
     */
    void markCurrentImageTransformSource() { CURRENT = this; }

    // The current Graphics' transform. Like the functions below, it throws
    // std::logic_error if no Graphics is current (Kotlin's
    // NullPointerException).
    static const math::Matrix3f &getTextureTransformMatrix();

    /**
     * Choose the texture filtering mode for an image draw, based on the
     * current transform: draws at 1:1 (including rotated drones, whose
     * transform columns stay unit-length) keep vanilla's nearest-neighbour
     * filtering, while scaled draws use linear filtering so fractional
     * scales - like the touch UI's resized windows - come out smooth
     * instead of jagged/uneven. At exact integer scales linear and
     * nearest sample the same texels, so enlarged pixel art (eg the 2x
     * selected crew) is unaffected either way.
     */
    static GLint currentImageFiltering();

    /**
     * Called by [Image]'s draw function, should not be used elsewhere.
     */
    static void internalDrawImage(const Image &image, float x, float y, float x2, float y2, float srcX1, float srcY1,
                                  float srcX2, float srcY2, const Colour &filter, float alpha);

private:
    // These must be lazy-initialised, as the Graphics instance
    // is created before the OpenGL context is set.
    BulkColourRenderer &quadRenderer();
    BulkColourRenderer &triangleRenderer();
    BulkColourRenderer &lineRenderer();
    BulkImageRenderer &imageRenderer();

    void drawArc(float x1, float y1, float width, float height, int segments, float start, float end);

    void fillArc(float x1, float y1, float width, float height, int segments, float start, float end);

    template <typename Fn>
    void addArcVertices(float x1, float y1, float width, float height, int segments, float start, float end, Fn fn);

    void drawImage(const Image &image, float x, float y, float x2, float y2, float srcX1, float srcY1, float srcX2,
                   float srcY2, const Colour &filter, float alpha);

    static Graphics &current();

    // The stack of transforms from pushTransform/popTransform calls.
    std::vector<math::Matrix3f> transformStack_;

    // The 'live' transform that we're currently rendering with.
    // This is NOT on transformStack until pushTransform is called.
    math::Matrix3f transform_;

    std::unique_ptr<BulkColourRenderer> quadRenderer_;
    std::unique_ptr<BulkColourRenderer> triangleRenderer_;
    std::unique_ptr<BulkColourRenderer> lineRenderer_;
    std::unique_ptr<BulkImageRenderer> imageRenderer_;

    // When non-zero, the renderers shouldn't be flushed if possible
    int flushSuppression_ = 0;

    static Graphics *CURRENT;
};

} // namespace xftl::rendering
