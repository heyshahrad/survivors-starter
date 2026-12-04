#include "Shader.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <glm/gtc/type_ptr.hpp>   // glm::value_ptr: gives a float* to a matrix

static bool readFile(const std::string& path, std::string& out)
{
    std::ifstream file(path);
    if (!file) { std::cerr << "Could not open " << path << "\n"; return false; }
    std::stringstream ss;
    ss << file.rdbuf();
    out = ss.str();
    return true;
}

// Compile one shader stage (vertex OR fragment). Returns 0 on failure.
static GLuint compileStage(GLenum type, const std::string& source, const std::string& path)
{
    // 1. Ask OpenGL for a new, empty shader object of the given type.
    GLuint shader = glCreateShader(type);
    // 2. Give it the GLSL source code (1 string, null-terminated).
    const char* src = source.c_str();
    glShaderSource(shader, 1, &src, nullptr);
    // 3. Compile it. This happens in the graphics driver.
    glCompileShader(shader);

    // 4. Check for errors. ALWAYS do this: GLSL typos fail silently otherwise.
    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        std::cerr << "Shader compile error in " << path << ":\n" << log << "\n";
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

bool Shader::load(const std::string& vertexPath, const std::string& fragmentPath)
{
    std::string vsSrc, fsSrc;
    if (!readFile(vertexPath, vsSrc) || !readFile(fragmentPath, fsSrc)) return false;

    GLuint vs = compileStage(GL_VERTEX_SHADER, vsSrc, vertexPath);
    GLuint fs = compileStage(GL_FRAGMENT_SHADER, fsSrc, fragmentPath);
    if (!vs || !fs) return false;

    // A "program" = the stages linked together, ready to run on the GPU.
    m_program = glCreateProgram();
    glAttachShader(m_program, vs);
    glAttachShader(m_program, fs);
    glLinkProgram(m_program);

    GLint ok = 0;
    glGetProgramiv(m_program, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetProgramInfoLog(m_program, sizeof(log), nullptr, log);
        std::cerr << "Shader link error:\n" << log << "\n";
        return false;
    }

    // After linking, the individual stage objects are no longer needed.
    glDeleteShader(vs);
    glDeleteShader(fs);
    return true;
}

void Shader::use() const { glUseProgram(m_program); }

void Shader::destroy()
{
    if (m_program) glDeleteProgram(m_program);
    m_program = 0;
}

// glGetUniformLocation finds the "address" of a uniform by its name in the GLSL.
// It returns -1 if the name doesn't exist (or the compiler removed it because
// it was unused); glUniform* calls with -1 are silently ignored.
// NOTE: these setters only work on the program that is currently in use().
void Shader::setInt(const char* name, int value) const
{
    glUniform1i(glGetUniformLocation(m_program, name), value);
}
void Shader::setVec2(const char* name, const glm::vec2& v) const
{
    glUniform2f(glGetUniformLocation(m_program, name), v.x, v.y);
}
void Shader::setVec4(const char* name, const glm::vec4& v) const
{
    glUniform4f(glGetUniformLocation(m_program, name), v.x, v.y, v.z, v.w);
}
void Shader::setMat4(const char* name, const glm::mat4& m) const
{
    // 1 matrix, GL_FALSE = don't transpose (GLM is already column-major like OpenGL).
    glUniformMatrix4fv(glGetUniformLocation(m_program, name), 1, GL_FALSE, glm::value_ptr(m));
}
