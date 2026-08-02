// STB_IMAGE_IMPLEMENTATION must be defined in exactly one .cpp file.
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include "image.hpp"

#include <stdexcept>
#include <string>

Image loadImage(const std::string& path) {
    int w{}, h{}, channels{};
    // desired_channels = 1 converts any source format to 8-bit grayscale.
    unsigned char* pixels = stbi_load(path.c_str(), &w, &h, &channels, 1);
    if (!pixels)
        throw std::runtime_error(
            "Failed to load '" + path + "': " + stbi_failure_reason());

    Image img;
    img.width  = w;
    img.height = h;
    img.data.resize(static_cast<std::size_t>(w * h));
    for (int i = 0; i < w * h; ++i)
        img.data[i] = static_cast<float>(pixels[i]) / 255.0f;

    stbi_image_free(pixels);
    return img;
}
