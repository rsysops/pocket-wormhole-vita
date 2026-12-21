#include "engine/rendering/BulkRenderer.h"

#include "engine/rendering/ShaderProgramme.h"

namespace xftl::rendering {

void BulkRenderer::close() {
    if (vao_ != 0) {
        glDeleteVertexArrays(1, &vao_);
        vao_ = 0;
    }
    if (ebo_ != 0) {
        glDeleteBuffers(1, &ebo_);
        ebo_ = 0;
    }
    if (vbo_ != 0) {
        glDeleteBuffers(1, &vbo_);
        vbo_ = 0;
    }
}

GLuint BulkRenderer::getOrCreateVBO() {
    if (vbo_ == 0)
        glGenBuffers(1, &vbo_);

    return vbo_;
}

GLuint BulkRenderer::getOrCreateEBO() {
    if (ebo_ == 0)
        glGenBuffers(1, &ebo_);

    return ebo_;
}

GLuint BulkRenderer::getOrCreateVAO() {
    if (vao_ == 0)
        glGenVertexArrays(1, &vao_);

    return vao_;
}

void BulkRenderer::updateTransformMatrix(GLint uniformLocation) {
    // We have to transform from pixel-space to NDC (normalised
    // device coordinates), which go from -1 to 1 in both x and y.
    // Also note that positive is up, instead of down, so we have
    // to flip that around.

    const ShaderProgramme::ScreenSize &size = ShaderProgramme::SHADER_SCREEN_SIZE;

    const float transformMatData[9] = {
        2.0f / size.x, 0.0f, 0.0f,

        0.0f, -2.0f / size.y, 0.0f,

        // Transform column, 1 is multiplied into this in the shader.
        -1.0f, 1.0f, 0.0f,
    };

    glUniformMatrix3fv(uniformLocation, 1, GL_FALSE, transformMatData);
}

void BulkRenderer::buildQuadIndices() {
    size_t numQuads = size_t(numVerts) / 4;

    // Re-use the previous data: only the quads it doesn't cover yet are added
    for (size_t i = indices.size() / 6; i < numQuads; i++) {
        uint32_t firstVert = uint32_t(i * 4);

        // Assume the vertices are added clockwise, as we build our CCW face.
        indices.push_back(firstVert + 0);
        indices.push_back(firstVert + 2);
        indices.push_back(firstVert + 1);

        indices.push_back(firstVert + 2);
        indices.push_back(firstVert + 0);
        indices.push_back(firstVert + 3);
    }

    indexCount = numQuads * 6;
}

} // namespace xftl::rendering
