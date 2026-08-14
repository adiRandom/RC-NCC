#pragma once

#include <limits>

#include "image.hpp"

// Best-match result returned by computeNCC().
struct NCCResult {
    int   x{0};
    int   y{0};
    float score{std::numeric_limits<float>::lowest()};  // NCC score in [-1, 1].
};

[[nodiscard]] NCCResult computeNCC(const Image& image, const Image& templ);
