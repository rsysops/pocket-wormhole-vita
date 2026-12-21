#include "engine/rendering/Graphics.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <stdexcept>

namespace xftl::rendering {

Graphics *Graphics::CURRENT = nullptr;

namespace {

// Java's Math.toRadians
double toRadians(double degrees) { return degrees * 0.017453292519943295; }

} // namespace

Graphics::~Graphics() {
    if (CURRENT == this)
        CURRENT = nullptr;
}

BulkColourRenderer &Graphics::quadRenderer() {
    if (!quadRenderer_)
        quadRenderer_ = std::make_unique<BulkColourRenderer>(GL_QUADS);
    return *quadRenderer_;
}

BulkColourRenderer &Graphics::triangleRenderer() {
    if (!triangleRenderer_)
        triangleRenderer_ = std::make_unique<BulkColourRenderer>(GL_TRIANGLES);
    return *triangleRenderer_;
}

BulkColourRenderer &Graphics::lineRenderer() {
    if (!lineRenderer_)
        lineRenderer_ = std::make_unique<BulkColourRenderer>(GL_LINES);
    return *lineRenderer_;
}

BulkImageRenderer &Graphics::imageRenderer() {
    if (!imageRenderer_)
        imageRenderer_ = std::make_unique<BulkImageRenderer>();
    return *imageRenderer_;
}

void Graphics::fillRect(float x, float y, float width, float height) {
    BulkColourRenderer &quads = quadRenderer();
    quads.pushVert(x, y, colour);
    quads.pushVert(x + width, y, colour);
    quads.pushVert(x + width, y + height, colour);
    quads.pushVert(x, y + height, colour);
    if (flushSuppression_ == 0)
        quads.flush();
}

void Graphics::drawRect(float x, float y, float widthMinusOne, float heightMinusOne) {
    drawBatched([&] {
        fillRect(x, y, widthMinusOne, 1.0f);
        fillRect(x, y, 1.0f, heightMinusOne);
        fillRect(x + widthMinusOne, y, 1.0f, heightMinusOne);
        fillRect(x, y + heightMinusOne, widthMinusOne + 1.0f, 1.0f);
    });
}

void Graphics::drawLine(float x1, float y1, float x2, float y2) {
    // Use rectangles to draw straight lines, copied from Slick's graphics class.
    // This ensures that the vast majority of lines won't vary between OpenGL
    // implementations, which can vary by upto one pixel.
    // Also, it means we won't have to change all our current line-rendering
    // stuff, since this works the same.
    float rectWidth = lineWidth - 1;
    if (x1 == x2) {
        float yMin = std::min(y1, y2);
        float height = std::abs(y1 - y2);
        float step = 1.0f;
        fillRect(x1 - (rectWidth / 2.0f), yMin - (rectWidth / 2.0f), rectWidth + step, height + rectWidth + step);
        return;
    } else if (y1 == y2) {
        float xMin = std::min(x1, x2);
        float width = std::abs(x1 - x2);
        float step = 1.0f;
        fillRect(xMin - (rectWidth / 2.0f), y1 - (rectWidth / 2.0f), width + rectWidth + step, rectWidth + step);
        return;
    }

    BulkColourRenderer &lines = lineRenderer();
    lines.pushVert(x1, y1, colour);
    lines.pushVert(x2, y2, colour);
    if (flushSuppression_ == 0)
        lines.flush();
}

void Graphics::drawImagePieSlice(const Image &image, float x, float y, float startAngle, float endAngle,
                                 const Colour &filter) {
    BulkImageRenderer &images = imageRenderer();

    auto point = [&](float px, float py) { images.pushVert(px + x, py + y, px, py, filter.r, filter.g, filter.b, filter.a); };

    auto pointByAngle = [&](float angle) {
        float px = (float(std::cos(double(angle))) * 0.5f + 0.5f) * image.width;
        float py = (-float(std::sin(double(angle))) * 0.5f + 0.5f) * image.height;
        point(px, py);
    };

    // Draw a bunch of triangles covering different parts of the image,
    // each one covering a specific angle.
    auto drawTriangle = [&](int offset, int minAngleDeg, int maxAngleDeg) {
        float minAngle = float(toRadians(double(offset + minAngleDeg)));
        float maxAngle = float(toRadians(double(offset + maxAngleDeg)));

        // If this triangle doesn't intersect the desired area, skip it
        if (endAngle < minAngle || maxAngle < startAngle)
            return;

        float thisStartAngle = std::max(minAngle, startAngle);
        float thisEndAngle = std::min(maxAngle, endAngle);

        point(image.width / 2.0f, image.height / 2.0f);
        pointByAngle(thisEndAngle);
        pointByAngle(thisStartAngle);
    };

    // Draw a bunch of triangles. The constraint with how
    // large they can each be is that the line between
    // their two points can't cut through the middle of the image.
    // Go around twice, to support sections that wrap almost all
    // the way around and end in their original section.
    drawTriangle(0, 0, 45);
    drawTriangle(0, 45, 135);
    drawTriangle(0, 135, 225);
    drawTriangle(0, 225, 270);
    drawTriangle(0, 270, 360);
    drawTriangle(360, 0, 45);
    drawTriangle(360, 45, 135);
    drawTriangle(360, 135, 225);
    drawTriangle(360, 225, 270);
    drawTriangle(360, 270, 360);

    images.imageFiltering = currentImageFiltering();
    images.flush(image);
}

void Graphics::nestedDisableBatching() {
    flushSuppression_--;

    if (flushSuppression_ == 0) {
        // Only the renderers already made can hold anything
        if (quadRenderer_)
            quadRenderer_->flush();
        if (triangleRenderer_)
            triangleRenderer_->flush();
        if (lineRenderer_)
            lineRenderer_->flush();
    }
}

void Graphics::popTransform() {
    if (transformStack_.empty())
        throw std::out_of_range("Index -1 out of bounds for length 0");
    transform_ = transformStack_.back();
    transformStack_.pop_back();
}

void Graphics::translate(float x, float y) {
    // Do transform = transform*translate which means we're effectively
    // using a translation matrix which is an identity matrix, aside from
    // its right-hand column. That then gets dot-product-ed into the
    // top and middle row of the transform matrix to get the new right-hand
    // column of the transform matrix.
    transform_.m02 = x * transform_.m00 + y * transform_.m01 + transform_.m02;
    transform_.m12 = x * transform_.m10 + y * transform_.m11 + transform_.m12;
}

void Graphics::rotate(float pointX, float pointY, float degrees) {
    float radians = float(toRadians(double(degrees)));
    rotateRadians(pointX, pointY, radians);
}

void Graphics::rotateRadians(float pointX, float pointY, float angle) {
    // Translate so the rotation point is at the origin
    translate(pointX, pointY);

    // Effectively, we build a 2x2 matrix to use for our rotations. We can
    // trivially expand it by assuming all but the bottom-right entries of
    // the 3rd row and column are zero, since we're not applying a translation.
    // In case you're not familiar with transform matrices, we're effectively
    // translating the x and y unit vectors in our post-rotation space
    // into the pre-rotation space.
    float cosA = float(std::cos(double(angle)));
    float sinA = float(std::sin(double(angle)));
    float m00 = cosA;  // X part of the x unit vector
    float m10 = sinA;  // Y part of the x unit vector
    float m01 = -sinA; // X part of the y unit vector
    float m11 = cosA;  // Y part of the y unit vector

    // Do current*rotate matrix multiply, which only affects the top-left 2x2.
    // The bottom row is always 0,0,1 and for the right column, our rotation
    // matrix's right column is implicitly 0,0,1 (as stated above) so it'll
    // just be multiplying the current values by one.
    float newM00 = m00 * transform_.m00 + m10 * transform_.m01;
    float newM10 = m00 * transform_.m10 + m10 * transform_.m11;
    float newM01 = m01 * transform_.m00 + m11 * transform_.m01;
    float newM11 = m01 * transform_.m10 + m11 * transform_.m11;

    transform_.m00 = newM00;
    transform_.m10 = newM10;
    transform_.m01 = newM01;
    transform_.m11 = newM11;

    // Undo the origin point translation we did at the start
    translate(-pointX, -pointY);
}

void Graphics::scale(float xScaling, float yScaling) {
    // Multiplying by a scaled identity matrix (where m00 and m11
    // come from the x and y scaling factors) results in scaling the
    // first two columns.
    transform_.m00 *= xScaling;
    transform_.m10 *= xScaling;
    transform_.m01 *= yScaling;
    transform_.m11 *= yScaling;
}

void Graphics::clear(const Colour &colour) {
    glClearColor(colour.r, colour.g, colour.b, colour.a);
    glClear(GL_COLOR_BUFFER_BIT);

    // In case something went horribly wrong last frame
    flushSuppression_ = 0;

    // We don't want the tooltip to stick around between frames.
    tooltip = nullptr;
}

void Graphics::checkNoPushedTransforms() const {
    if (!transformStack_.empty())
        throw std::invalid_argument("Failed requirement.");
}

void Graphics::recoverFromAbortedRender() {
    transformStack_.clear();
    loadIdentityMatrix();
}

void Graphics::drawArc(float x1, float y1, float width, float height, int segments, float start, float end) {
    BulkColourRenderer &lines = lineRenderer();
    addArcVertices(x1, y1, width, height, segments, start, end,
                   [&](float, float, float lastX, float lastY, float x, float y) {
                       lines.pushVert(lastX, lastY, colour);
                       lines.pushVert(x, y, colour);
                   });

    if (flushSuppression_ == 0)
        lines.flush();
}

void Graphics::fillArc(float x1, float y1, float width, float height, int segments, float start, float end) {
    BulkColourRenderer &triangles = triangleRenderer();
    addArcVertices(x1, y1, width, height, segments, start, end,
                   [&](float cx, float cy, float lastX, float lastY, float x, float y) {
                       triangles.pushVert(cx, cy, colour);
                       triangles.pushVert(x, y, colour);
                       triangles.pushVert(lastX, lastY, colour);
                   });

    if (flushSuppression_ == 0)
        triangles.flush();
}

template <typename Fn>
void Graphics::addArcVertices(float x1, float y1, float width, float height, int segments, float start, float end,
                              Fn fn) {
    // This was copied from Slick's graphics class, factored out
    // from drawing filled and non-filled arcs.

    if (!(end >= start))
        throw std::invalid_argument("Failed requirement.");

    float cx = x1 + width / 2.0f;
    float cy = y1 + height / 2.0f;
    int step = 360 / segments;
    int a = int(start);
    std::optional<float> lastX, lastY;
    while (a < int(end + step)) {
        float ang = float(a);
        if (ang > end)
            ang = end;
        // In double, as Kotlin computes it (cos() is a Double there)
        float x = float(cx + std::cos(toRadians(double(ang))) * width / 2.0f);
        float y = float(cy + std::sin(toRadians(double(ang))) * height / 2.0f);
        a += step;

        if (lastX && lastY)
            fn(cx, cy, *lastX, *lastY, x, y);

        lastX = x;
        lastY = y;
    }
}

void Graphics::drawImage(const Image &image, float x, float y, float x2, float y2, float srcX1, float srcY1,
                         float srcX2, float srcY2, const Colour &filter, float alpha) {
    BulkImageRenderer &images = imageRenderer();
    images.imageFiltering = currentImageFiltering();
    images.pushImage(x, y, x2, y2, srcX1, srcY1, srcX2, srcY2, filter.r, filter.g, filter.b, alpha);
    images.flush(image);
}

Graphics &Graphics::current() {
    if (!CURRENT)
        throw std::logic_error("No current Graphics: call markCurrentImageTransformSource()");
    return *CURRENT;
}

const math::Matrix3f &Graphics::getTextureTransformMatrix() { return current().transform_; }

GLint Graphics::currentImageFiltering() {
    const math::Matrix3f &m = current().transform_;
    float sx = std::sqrt(m.m00 * m.m00 + m.m10 * m.m10);
    float sy = std::sqrt(m.m01 * m.m01 + m.m11 * m.m11);
    if (std::abs(sx - 1.0f) > 0.001f || std::abs(sy - 1.0f) > 0.001f)
        return GL_LINEAR;
    else
        return Image::DEFAULT_TEXTURE_FILTERING;
}

void Graphics::internalDrawImage(const Image &image, float x, float y, float x2, float y2, float srcX1, float srcY1,
                                 float srcX2, float srcY2, const Colour &filter, float alpha) {
    current().drawImage(image, x, y, x2, y2, srcX1, srcY1, srcX2, srcY2, filter, alpha);
}

} // namespace xftl::rendering
