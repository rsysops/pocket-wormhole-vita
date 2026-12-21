#include "engine/rendering/BulkColourRenderer.h"

#include "engine/rendering/Graphics.h"

namespace xftl::rendering {

std::unique_ptr<ShaderProgramme> BulkColourRenderer::shader;
GLint BulkColourRenderer::posAttrib = 0;
GLint BulkColourRenderer::colourAttrib = 0;
GLint BulkColourRenderer::posTransformLoc = 0;

BulkColourRenderer::BulkColourRenderer(GLenum drawType) : drawType(drawType) {
    getShader(); // Make sure attribute locations are set up

    glBindVertexArray(getOrCreateVAO());

    glEnableVertexAttribArray(posAttrib);
    glEnableVertexAttribArray(colourAttrib);

    glBindVertexArray(0);
}

void BulkColourRenderer::pushVert(float x, float y, float r, float g, float b, float a) {
    // Transform our position to reflect the Graphics translate calls.
    // 3x3 matrix multiply, with (baseX,baseY,1)
    const math::Matrix3f &m = Graphics::getTextureTransformMatrix();
    float transformedX = x * m.m00 + y * m.m01 + m.m02;
    float transformedY = x * m.m10 + y * m.m11 + m.m12;
    // Don't need to calculate a W value

    data.insert(data.end(), {transformedX, transformedY, r, g, b, a});

    numVerts++;
}

void BulkColourRenderer::flush() {
    if (numVerts == 0)
        return;

    ShaderProgramme &shader = getShader();
    glBindVertexArray(getOrCreateVAO());

    glBindBuffer(GL_ARRAY_BUFFER, getOrCreateVBO());
    glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(data.size() * sizeof(float)), data.data(), GL_STREAM_DRAW);

    // Packed as position then colour
    GLsizei stride = 4 * (2 + 4);
    glVertexAttribPointer(posAttrib, 2, GL_FLOAT, GL_FALSE, stride, (const void *)0);
    glVertexAttribPointer(colourAttrib, 4, GL_FLOAT, GL_FALSE, stride, (const void *)(2 * 4));

    glUseProgram(shader.handle());

    // Set the transform uniform
    updateTransformMatrix(posTransformLoc);

    if (drawType == GL_QUADS) {
        // Quads isn't supported in OpenGL core, so build
        // a quad-to-triangle indices buffer.
        buildQuadIndices();

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, getOrCreateEBO());
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, GLsizeiptr(indexCount * sizeof(uint32_t)), indices.data(),
                     GL_STREAM_DRAW);

        glDrawElements(GL_TRIANGLES, GLsizei(indexCount), GL_UNSIGNED_INT, (const void *)0);
    } else {
        glDrawArrays(drawType, 0, numVerts);
    }

    // Cleanup
    glUseProgram(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    // Clear out the buffer for subsequent renders
    data.clear();
    numVerts = 0;
}

ShaderProgramme &BulkColourRenderer::getShader() {
    if (!shader) {
        auto s = std::make_unique<ShaderProgramme>("shaders/colour_vert.glsl", "shaders/colour_frag.glsl");
        posAttrib = s->getAttributeLocation("pos");
        colourAttrib = s->getAttributeLocation("colour");
        posTransformLoc = s->getUniformLocation("posTransform");
        shader = std::move(s);
    }
    return *shader;
}

void BulkColourRenderer::onContextRecreated() { shader.reset(); }

} // namespace xftl::rendering
