#pragma once

#include <string>
#include <vector>

/// Single-channel (grayscale) floating-point image. Pixel values are in [0, 1].
struct Image {
    std::vector<float> data;
    int width{0};
    int height{0};

    [[nodiscard]] float at(int x, int y) const noexcept {
        return data[static_cast<std::size_t>(y) * width + x];
    }
    [[nodiscard]] int pixelCount() const noexcept { return width * height; }
};

/// Loads any format supported by stb_image (JPEG, PNG, BMP, PGM, PPM, TGA, …)
/// and returns a normalized single-channel grayscale Image.
/// Throws std::runtime_error on failure.
[[nodiscard]] Image loadImage(const std::string& path);
