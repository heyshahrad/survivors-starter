#include "SpriteRenderer.h"

#include <glm/gtc/matrix_transform.hpp>   // glm::translate, glm::rotate, glm::scale

bool SpriteRenderer::init()
{
    if (!m_shader.load(ASSETS_DIR "shaders/sprite.vert", ASSETS_DIR "shaders/sprite.frag"))
        return false;

    // ---------------------------------------------------------------------
    //  The unit quad: a 1x1 square centred on (0,0).
    //  Centred means rotation spins around the middle of the sprite and
    //  "position" in drawSprite() is the sprite's centre.
    //
    //      3 -------- 2        Each vertex has 4 floats:
    //      |        / |          x, y   = position
    //      |      /   |          u, v   = texture coordinate
    //      |    /     |
    //      |  /       |        Two triangles: (0,1,2) and (2,3,0)
    //      0 -------- 1
    // ---------------------------------------------------------------------
    float vertices[] = {
        //  x      y      u     v
        -0.5f, -0.5f,  0.0f, 0.0f,   // 0 bottom-left
         0.5f, -0.5f,  1.0f, 0.0f,   // 1 bottom-right
         0.5f,  0.5f,  1.0f, 1.0f,   // 2 top-right
        -0.5f,  0.5f,  0.0f, 1.0f,   // 3 top-left
    };
    unsigned int indices[] = { 0, 1, 2,   2, 3, 0 };

    // 1. Create the objects (we get back integer "names"/handles).
    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);
    glGenBuffers(1, &m_ebo);

    // 2. Bind the VAO first. From now on it RECORDS the buffer bindings and
    //    attribute layout below, so later one glBindVertexArray() restores all of it.
    glBindVertexArray(m_vao);

    // 3. Upload the vertices. GL_STATIC_DRAW = "set once, drawn many times".
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    // 4. Upload the indices. The EBO binding is stored inside the VAO.
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    // 5. Describe the layout of one vertex to the vertex shader.
    //    glVertexAttribPointer(location, how many components, type, normalize?,
    //                          stride = bytes from one vertex to the next,
    //                          offset of this attribute inside a vertex)
    const GLsizei stride = 4 * sizeof(float);
    // location 0 -> "aPos" in sprite.vert: 2 floats at offset 0
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride, (void*)0);
    glEnableVertexAttribArray(0);
    // location 1 -> "aUV" in sprite.vert: 2 floats starting after x,y
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride, (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // 6. Unbind the VAO so later buffer calls don't accidentally modify it.
    glBindVertexArray(0);

    // The sampler "uTexture" reads from texture unit 0. Set it once.
    m_shader.use();
    m_shader.setInt("uTexture", 0);
    return true;
}

void SpriteRenderer::begin(const glm::mat4& view, const glm::mat4& projection)
{
    m_shader.use();
    m_shader.setMat4("uView", view);
    m_shader.setMat4("uProjection", projection);
}

void SpriteRenderer::drawSprite(const Texture& texture, glm::vec2 position, glm::vec2 size,
                                float rotation, glm::vec4 tint, glm::vec2 uvScale)
{
    // ---------------------------------------------------------------------
    //  THE MODEL MATRIX: this is where the "geometric transformations" happen.
    //
    //  We want each corner of the unit quad to be:  scaled, then rotated,
    //  then moved to `position`. Matrices apply RIGHT-TO-LEFT to the vertex,
    //  so we build them in the reverse order: translate * rotate * scale.
    //
    //  Try swapping the order (e.g. rotate before translate) to see the
    //  sprite orbit around the world origin instead of spinning in place!
    // ---------------------------------------------------------------------
    glm::mat4 model(1.0f);                                                  // identity
    model = glm::translate(model, glm::vec3(position, 0.0f));               // 3. move
    model = glm::rotate(model, rotation, glm::vec3(0.0f, 0.0f, 1.0f));      // 2. spin around Z
    model = glm::scale(model, glm::vec3(size, 1.0f));                       // 1. resize

    m_shader.setMat4("uModel", model);
    m_shader.setVec4("uTint", tint);
    m_shader.setVec2("uUVScale", uvScale);

    texture.bind(0);
    glBindVertexArray(m_vao);
    // Draw 6 indices (2 triangles) from the bound EBO, starting at byte 0.
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}

void SpriteRenderer::destroy()
{
    glDeleteVertexArrays(1, &m_vao);
    glDeleteBuffers(1, &m_vbo);
    glDeleteBuffers(1, &m_ebo);
    m_shader.destroy();
}
