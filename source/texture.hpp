#pragma once

#include "./libs/stb_image/stb_image.h"

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

class Texture {
  protected:
    uint32_t width_{};
    uint32_t height_{};
    std::vector<uint8_t> pixels_{};
    std::string name_{};

  public:
    Texture() = default;

    Texture(uint32_t w, uint32_t h, std::vector<uint8_t> pixels, std::string name)
        : width_(w), height_(h), pixels_(std::move(pixels)), name_(std::move(name)) {}

    static Texture load_image(const std::string &path) {
        int width{ 0 };
        int height{ 0 };
        int channels{ 0 };

        unsigned char *data = stbi_load(path.c_str(), &width, &height, &channels, STBI_rgb_alpha);
        if (!data) {
            std::cerr << "Failed to load/decode image file: " << path
                      << " | Reason: " << stbi_failure_reason() << std::endl;
            return Texture();
        }
        size_t image_size = static_cast<size_t>(width) * height * 4;
        std::vector<uint8_t> pixels(data, data + image_size);
        stbi_image_free(data);
        return Texture(static_cast<uint32_t>(width), static_cast<uint32_t>(height),
                       std::move(pixels), path);
    }

    static Texture white_texture() {
        uint32_t width = 1;
        uint32_t height = 1;
        std::vector<uint8_t> pixels = { 255, 255, 255, 255 };
        return Texture(width, height, std::move(pixels), "White");
    }

    static Texture black_texture() {
        uint32_t width = 1;
        uint32_t height = 1;
        std::vector<uint8_t> pixels = { 0, 0, 0, 255 };
        return Texture(width, height, std::move(pixels), "Black");
    }

    uint32_t get_width() const { return width_; }
    uint32_t get_height() const { return height_; }
    const std::vector<uint8_t> &get_pixels() const { return pixels_; }
    const std::string &get_name() const { return name_; }
};