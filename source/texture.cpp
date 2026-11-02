#include "texture.hpp"

Texture::Texture() = default;

Texture::Texture(uint32_t w, uint32_t h, std::vector<uint8_t> pixels, std::string name)
    : width_(w), height_(h), pixels_(std::move(pixels)), name_(std::move(name)) {}

Texture Texture::load_image(const std::string &path) {
    FreeImage_Initialise();
    FREE_IMAGE_FORMAT fif = FreeImage_GetFileType(path.c_str(), 0);
    if (fif == FIF_UNKNOWN) {
        fif = FreeImage_GetFIFFromFilename(path.c_str());
    }
    if (fif == FIF_UNKNOWN) {
        std::cerr << "FreeImage: Unknown file format: " << path << std::endl;
        return Texture();
    }

    FIBITMAP *dib = FreeImage_Load(fif, path.c_str(), 0);
    if (!dib) {
        std::cerr << "FreeImage: Failed load/decode: " << path << std::endl;
        return Texture();
    }

    FIBITMAP *dib32 = FreeImage_ConvertTo32Bits(dib);
    FreeImage_Unload(dib);

    if (!dib32) {
        std::cerr << "FreeImage: Failed convert to 32-bit RGBA: " << path << std::endl;
        return Texture();
    }

    unsigned int width = FreeImage_GetWidth(dib32);
    unsigned int height = FreeImage_GetHeight(dib32);

    size_t image_size = static_cast<size_t>(width) * height * 4;
    std::vector<uint8_t> pixels(image_size);

    BYTE *bits = FreeImage_GetBits(dib32);

    std::memcpy(pixels.data(), bits, image_size);

    FreeImage_Unload(dib32);

    return Texture(width, height, std::move(pixels), path);
}

Texture Texture::white_texture() {
    uint32_t width = 1;
    uint32_t height = 1;
    std::vector<uint8_t> pixels = { 255, 255, 255, 255 };
    return Texture(width, height, std::move(pixels), "White");
}

Texture Texture::black_texture() {
    uint32_t width = 1;
    uint32_t height = 1;
    std::vector<uint8_t> pixels = { 0, 0, 0, 255 };
    return Texture(width, height, std::move(pixels), "Black");
}

uint32_t Texture::get_width() const { return width_; }
uint32_t Texture::get_height() const { return height_; }
const std::vector<uint8_t> &Texture::get_pixels() const { return pixels_; }
const std::string &Texture::get_name() const { return name_; }