#pragma once
#include "./libs/lodepng/lodepng.h"

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

class Texture {
  protected:
    uint32_t width_{};
    uint32_t height_{};
    std::vector<uint8_t> pixels_{};

  public:
    Texture() = default;

    Texture(uint32_t w, uint32_t h, std::vector<uint8_t> pixels)
        : width_(w), height_(h), pixels_(std::move(pixels)) {}

    static Texture load_png(const std::string &path) {
        uint32_t w;
        uint32_t h;
        std::vector<uint8_t> pixels;
        if (const auto res = lodepng::decode(pixels, w, h, path.c_str()); res != 0) {
            std::cerr << "Failed to decode PNG image file" << std::endl;
            return Texture();
        }
        return Texture(w, h, std::move(pixels));
    }

    uint32_t get_width() const { return width_; }
    uint32_t get_height() const { return height_; }
    const std::vector<uint8_t> &get_pixels() const { return pixels_; }
};