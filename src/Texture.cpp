#include "Texture.h"

#include <iostream>
#include <vector>
#include "stb_image.h"

bool Texture::load(const std::string& path, bool repeat)
{
    // Images are stored top row first, but OpenGL expects the bottom row first
    // (UV (0,0) is bottom-left). This flips the image while loading.
    stbi_set_flip_vertically_on_load(true);

    int w, h, channels;
    // Force 4 channels (RGBA) so every texture has the same format.
    unsigned char* pixels = stbi_load(path.c_str(), &w, &h, &channels, 4);
    if (!pixels) {
        std::cerr << "Could not load texture " << path << " (" << stbi_failure_reason()
                  << "), using a checkerboard instead.\n";
        // Build an 8x8 magenta/black "missing texture" pattern in memory.
        std::vector<unsigned char> fallback(8 * 8 * 4);
        for (int y = 0; y < 8; ++y)
            for (int x = 0; x < 8; ++x) {
                unsigned char* p = &fallback[(y * 8 + x) * 4];
                bool magenta = (x + y) % 2 == 0;
                p[0] = magenta ? 255 : 0; p[1] = 0; p[2] = magenta ? 255 : 0; p[3] = 255;
            }
        upload(fallback.data(), 8, 8, repeat);
        return false;
    }
    upload(pixels, w, h, repeat);
    stbi_image_free(pixels);   // the GPU has its own copy now
    return true;
}

void Texture::upload(const unsigned char* pixels, int w, int h, bool repeat)
{
    m_width = w; m_height = h;

    // 1. Create a texture object and bind it to the GL_TEXTURE_2D "slot".
    //    Every following glTex* call affects whatever texture is bound there.
    glGenTextures(1, &m_id);
    glBindTexture(GL_TEXTURE_2D, m_id);

    // 2. Wrapping: what happens for UVs outside 0..1.
    //    GL_REPEAT tiles the image, GL_CLAMP_TO_EDGE stretches the border pixel.
    GLint wrap = repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);   // S = horizontal (u)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);   // T = vertical   (v)

    // 3. Filtering: how to pick a colour when a texel doesn't line up with a pixel.
    //    GL_NEAREST = crisp pixel-art look, GL_LINEAR = smooth/blurry.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_LINEAR); // shrinking
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);               // enlarging

    // 4. Copy the pixels to the GPU.
    //    (target, mip level 0, format stored on GPU, width, height, border must be 0,
    //     format of OUR data, type of each channel, pointer to the data)
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);

    // 5. Mipmaps are pre-shrunk copies used when the texture is drawn small
    //    (e.g. when you zoom out). They prevent shimmering.
    glGenerateMipmap(GL_TEXTURE_2D);

    glBindTexture(GL_TEXTURE_2D, 0);   // unbind so we don't change it by accident
}

void Texture::bind(int unit) const
{
    // A shader can read from several textures at once via "texture units".
    // We pick unit N, then bind our texture to it. The sampler uniform in
    // the shader (uTexture) is set to the same number N.
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, m_id);
}

void Texture::destroy()
{
    if (m_id) glDeleteTextures(1, &m_id);
    m_id = 0;
}
