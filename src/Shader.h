#pragma once
// =============================================================================
//  Shader: loads a vertex + fragment shader from files, compiles them on the
//  GPU and links them into one "program". Also has helpers to set uniforms.
// =============================================================================
#include <string>
#include <glad/glad.h>
#include <glm/glm.hpp>

class Shader {
public:
    // Returns false (and prints the error) if a file is missing or GLSL fails to compile.
    bool load(const std::string& vertexPath, const std::string& fragmentPath);
    void use() const;           // glUseProgram: "draw the next things with this shader"
    void destroy();

    // Uniform setters. A uniform is a shader variable set from C++.
    void setInt (const char* name, int value) const;
    void setVec2(const char* name, const glm::vec2& v) const;
    void setVec4(const char* name, const glm::vec4& v) const;
    void setMat4(const char* name, const glm::mat4& m) const;

    GLuint id() const { return m_program; }

private:
    GLuint m_program = 0;
};
