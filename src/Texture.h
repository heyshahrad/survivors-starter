#pragma once
// =============================================================================
//  Texture: loads a PNG/JPG from disk with stb_image and uploads it to the GPU.
//  If the file can't be found, it creates a magenta/black checkerboard instead
//  so you immediately SEE that a texture is missing (instead of a crash).
// =============================================================================
#include <string>
#include <glad/glad.h>

class Texture {
public:
    // repeat = true lets UVs above 1.0 tile the image (used for the ground).
    bool load(const std::string& path, bool repeat = false);
    void bind(int unit = 0) const;   // make this the texture the shader samples
    void destroy();

    int width()  const { return m_width; }
    int height() const { return m_height; }

private:
    void upload(const unsigned char* pixels, int w, int h, bool repeat);
    GLuint m_id = 0;
    int m_width = 0, m_height = 0;
};
