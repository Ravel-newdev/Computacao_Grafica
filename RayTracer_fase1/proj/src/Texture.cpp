#include "Texture.h"

#include <cmath>
#include <stdexcept>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

// Sempre guardamos 3 canais (RGB), independente do formato do arquivo
static constexpr int CHANNELS = 3;

Texture::Texture(const std::string& filename)
{
    int w, h, nOriginal;
    // Forca 3 canais: PNG com alpha ou JPG em tons de cinza viram RGB
    unsigned char* data = stbi_load(filename.c_str(), &w, &h, &nOriginal, CHANNELS);
    if (!data)
    {
        throw std::runtime_error("Falha ao carregar textura '" + filename +
                                 "': " + stbi_failure_reason());
    }

    width_    = w;
    height_   = h;
    filename_ = filename;
    pixels_.assign(data, data + static_cast<size_t>(w) * h * CHANNELS);

    stbi_image_free(data);
}

// Le um texel (inteiro), com repeticao (wrap) nas bordas
static Color texel(const std::vector<std::uint8_t>& px, int w, int h, int x, int y)
{
        
    y = ((y % h) + h) % h;
    const size_t i = (static_cast<size_t>(y) * w + x) * CHANNELS;
    return Color(px[i]     / 255.0f,
                 px[i + 1] / 255.0f,
                 px[i + 2] / 255.0f);
}

// (u,v) em [0,1] (valores fora disso repetem a textura).
// v = 0 e a base da imagem, v = 1 o topo (a imagem e armazenada de cima p/ baixo).
// Usa interpolacao bilinear entre os 4 texels mais proximos.
Color Texture::sample(float u, float v) const
{
    if (empty())
        return Color(1.0f, 0.0f, 1.0f); // magenta = textura ausente

    // Repete: mantem so a parte fracionaria
    u = u - std::floor(u);
    v = v - std::floor(v);

    // Coordenadas continuas em pixels (centro do texel em +0.5)
    const float x = u * width_ - 0.5f;
    const float y = (1.0f - v) * height_ - 0.5f;

    const int   x0 = static_cast<int>(std::floor(x));
    const int   y0 = static_cast<int>(std::floor(y));
    const float fx = x - x0;
    const float fy = y - y0;

    const Color c00 = texel(pixels_, width_, height_, x0,     y0);
    const Color c10 = texel(pixels_, width_, height_, x0 + 1, y0);
    const Color c01 = texel(pixels_, width_, height_, x0,     y0 + 1);
    const Color c11 = texel(pixels_, width_, height_, x0 + 1, y0 + 1);

    const Color top    = c00 * (1.0f - fx) + c10 * fx;
    const Color bottom = c01 * (1.0f - fx) + c11 * fx;
    return top * (1.0f - fy) + bottom * fy;
}
