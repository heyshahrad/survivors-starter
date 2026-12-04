#pragma once
// =============================================================================
//  SpriteRenderer: owns ONE unit quad on the GPU and draws it many times with
//  different textures and model matrices. That's the whole trick of 2D games:
//  every sprite is the same square, just moved / rotated / scaled differently.
// =============================================================================
#include <glad/glad.h>
#include <glm/glm.hpp>
#include "Shader.h"
#include "Texture.h"

class SpriteRenderer {
public:
    bool init();      // creates the quad (VAO/VBO/EBO) and loads the sprite shader
    void destroy();

    // Call once per frame before drawing sprites: uploads the camera matrices.
    void begin(const glm::mat4& view, const glm::mat4& projection);

    // Draw a textured rectangle.
    //   position : centre of the sprite in world units
    //   size     : width/height in world units
    //   rotation : in radians, counter-clockwise, around the centre
    //   tint     : colour multiplier (1,1,1,1 = unchanged)
    //   uvScale  : how many times the texture repeats across the sprite
    void drawSprite(const Texture& texture,
                    glm::vec2 position,
                    glm::vec2 size,
                    float rotation = 0.0f,
                    glm::vec4 tint = glm::vec4(1.0f),
                    glm::vec2 uvScale = glm::vec2(1.0f));

private:
    Shader m_shader;
    GLuint m_vao = 0;   // Vertex Array Object: remembers HOW to read the vertex data
    GLuint m_vbo = 0;   // Vertex Buffer Object: the vertex data itself (on the GPU)
    GLuint m_ebo = 0;   // Element Buffer Object: indices, so 4 corners make 2 triangles
};
