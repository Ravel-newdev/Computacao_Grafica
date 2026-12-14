#pragma once

#include <vector>
#include <cstdint>
#include <string>

#include "Color.h"


class Framebuffer
{
private:

    int width_;
    int height_;

    std::vector<std::uint8_t> pixels_;

public:

    Framebuffer(int width, int height);

    int width() const
    {
        return width_;
    }

    int height() const
    {
        return height_;
    }


    void setPixel(int x, int y, const Color& color
    );

    const std::uint8_t* data() const
    {
        return pixels_.data();
    }


    std::uint8_t* data()
    {
        return pixels_.data();
    }

    // Salva a imagem como PNG (stb_image_write). Devolve false se falhar.
    bool savePNG(const std::string& filename) const;
};
