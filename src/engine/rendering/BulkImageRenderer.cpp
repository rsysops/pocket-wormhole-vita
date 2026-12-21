#include "engine/rendering/BulkImageRenderer.h"

#include "engine/rendering/Graphics.h"

namespace xftl::rendering {

std::unique_ptr<ShaderProgramme> BulkImageRenderer::shader;
GLint BulkImageRenderer::posAttrib = 0;
GLint BulkImageRenderer::uvAttrib = 0;
GLint BulkImageRenderer::colourAttrib = 0;
GLint BulkImageRenderer::posTransformLoc = 0;
GLint BulkImageRenderer::uvTransformLoc = 0;

BulkImageRenderer::BulkImageRenderer() {
    getShader(); // Make sure attribute locations are set up

    glBindVertexArray(getOrCreateVAO());

    // Packed as position then UV
    glEnableVertexAttribArray(posAttrib);
    glEnableVertexAttribArray(uvAttrib);
    glEnableVertexAttribArray(colourAttrib);

    glBindVertexArray(0);
}

void BulkImageRenderer::pushImage(float x1, float y1, float x2, float y2, float u1, float v1, float u2, float v2,
                                  float r, float g, float b, float a) {
    pushVert(x1, y1, u1, v1, r, g, b, a);
    pushVert(x2, y2, u2, v2, r, g, b, a);
    pushVert(x2, y1, u2, v1, r, g, b, a);

    pushVert(x1, y1, u1, v1, r, g, b, a);
    pushVert(x1, y2, u1, v2, r, g, b, a);
    pushVert(x2, y2, u2, v2, r, g, b, a);
}

void BulkImageRenderer::pushVert(float x, float y, float u, float v, float r, float g, float b, float a) {
    // Transform our position to reflect the Graphics translate calls.
    // 3x3 matrix multiply, with (baseX,baseY,1)
    const math::Matrix3f &m = Graphics::getTextureTransformMatrix();
    float transformedX = x * m.m00 + y * m.m01 + m.m02;
    float transformedY = x * m.m10 + y * m.m11 + m.m12;
    // Don't need to calculate a W value

    data.insert(data.end(), {transformedX, transformedY, u, v, r, g, b, a});

    numVerts++;
}

void BulkImageRenderer::flush(const Image &image) {
    if (numVerts == 0)
        return;

    ShaderProgramme &shader = getShader();

    image.texture->bind(imageFiltering); // Binds to GL_TEXTURE_2D

    glBindVertexArray(getOrCreateVAO());

    glBindBuffer(GL_ARRAY_BUFFER, getOrCreateVBO());
    glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(data.size() * sizeof(float)), data.data(), GL_STREAM_DRAW);

    glVertexAttribPointer(posAttrib, 2, GL_FLOAT, GL_FALSE, 32, (const void *)0);
    glVertexAttribPointer(uvAttrib, 2, GL_FLOAT, GL_FALSE, 32, (const void *)8);
    glVertexAttribPointer(colourAttrib, 4, GL_FLOAT, GL_FALSE, 32, (const void *)16);

    glUseProgram(shader.handle());

    // Set the transform uniforms
    updateTransformMatrix(posTransformLoc);
    updateUvTransformMatrix(image);

    glDrawArrays(GL_TRIANGLES, 0, numVerts);

    // Cleanup
    glUseProgram(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    // Clear out the buffer for subsequent renders
    data.clear();
    numVerts = 0;
}

void BulkImageRenderer::updateUvTransformMatrix(const Image &image) {
    // UVs are 0-1 in both axes.
    const Texture &texture = *image.texture;

    const float transformMatData[9] = {
        1.0f / texture.rawTextureWidth, 0.0f, 0.0f,

        0.0f, 1.0f / texture.rawTextureHeight, 0.0f,

        // Transform column, 1 is multiplied into this in the shader.
        float(image.textureOffsetX) / texture.rawTextureWidth, float(image.textureOffsetY) / texture.rawTextureHeight,
        0.0f,
    };

    glUniformMatrix3fv(uvTransformLoc, 1, GL_FALSE, transformMatData);
}

ShaderProgramme &BulkImageRenderer::getShader() {
    if (!shader) {
        auto s = std::make_unique<ShaderProgramme>("shaders/image_rect_vert.glsl", "shaders/image_rect_frag.glsl");
        posAttrib = s->getAttributeLocation("pos");
        uvAttrib = s->getAttributeLocation("uv");
        colourAttrib = s->getAttributeLocation("filterColour");
        posTransformLoc = s->getUniformLocation("posTransform");
        uvTransformLoc = s->getUniformLocation("uvTransform");
        shader = std::move(s);
    }
    return *shader;
}

void BulkImageRenderer::onContextRecreated() { shader.reset(); }

} // namespace xftl::rendering
