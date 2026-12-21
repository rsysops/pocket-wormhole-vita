// Port of app/src/main/java/xyz/znix/xftl/rendering/BulkRenderer.kt
// (BulkRenderer), ported up to the parent's commit in UPSTREAM_PORTED.
//
// The vertices and the indices are std::vectors (Kotlin: ByteBuffers, grown
// by checkSize and checkSizeIndices, which aren't needed here).
#pragma once

#include <cstdint>
#include <vector>

#include "engine/rendering/GL.h"

namespace xftl::rendering {

class BulkRenderer {
public:
    BulkRenderer() = default;
    BulkRenderer(const BulkRenderer &) = delete;
    BulkRenderer &operator=(const BulkRenderer &) = delete;
    virtual ~BulkRenderer() = default;

    // Kotlin's AutoCloseable.close(): deletes the GL objects. Not called on
    // destruction, which may come after the GL context is gone.
    void close();

protected:
    GLuint getOrCreateVBO();
    GLuint getOrCreateEBO();
    GLuint getOrCreateVAO();

    void updateTransformMatrix(GLint uniformLocation);

    /**
     * Fills the indices array with indexes that render the [numVerts] quads.
     *
     * This re-uses the previous indices data if possible.
     */
    void buildQuadIndices();

    std::vector<float> data;
    // How many of [indices] to draw, after buildQuadIndices
    size_t indexCount = 0;
    std::vector<uint32_t> indices;
    int numVerts = 0;

private:
    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    GLuint ebo_ = 0;
};

} // namespace xftl::rendering
