#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "Color.h"

class Texture
{
private:

    int width_ = 0;
    int height_ = 0;

    std::vector<std::uint8_t> pixels_;
    std::string filename_;          // caminho de onde a imagem foi carregada

public:
    Texture() = default;

    // Carrega uma imagem .png / .jpg do disco
    explicit Texture(const std::string& filename);

    int width() const
    {
        return width_;
    }

    int height() const
    {
        return height_;
    }

    bool empty() const
    {
        return pixels_.empty();
    }

    const std::string& filename() const
    {
        return filename_;
    }
    
    Color sample(float u, float v) const;
};