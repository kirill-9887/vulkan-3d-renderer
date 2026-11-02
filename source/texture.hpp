#pragma once

#include <FreeImage.h>
#include <cstdint>
#include <filesystem>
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
    Texture();

    Texture(uint32_t w, uint32_t h, std::vector<uint8_t> pixels, std::string name);

    static Texture load_image(const std::string &path);

    static Texture white_texture();

    static Texture black_texture();

    uint32_t get_width() const;
    uint32_t get_height() const;
    const std::vector<uint8_t> &get_pixels() const;
    const std::string &get_name() const;
};