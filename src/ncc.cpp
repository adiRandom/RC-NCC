#include "ncc.hpp"

#include <cmath>
#include <stdexcept>
#include <string>

NCCResult computeNCC(const Image& image, const Image& templ) {
    if (templ.width  > image.width ||
        templ.height > image.height) {
        throw std::invalid_argument(
            "Template (" + std::to_string(templ.width)  + "×" +
                           std::to_string(templ.height) + ") is larger than "
            "image ("    + std::to_string(image.width)  + "×" +
                           std::to_string(image.height) + ").");
    }

    const int   N    = templ.pixelCount();
    const float invN = 1.0f / static_cast<float>(N);
    
    float tmean = 0.0f;
    for (float v : templ.data) tmean += v;
    tmean *= invN;

    float tSSD = 0.0f;
    for (float v : templ.data) {
        const float d = v - tmean;
        tSSD += d * d;
    }
    const float tNorm = std::sqrt(tSSD);


    const int searchW = image.width  - templ.width  + 1;
    const int searchH = image.height - templ.height + 1;

    NCCResult best;

    for (int y = 0; y < searchH; ++y) {
        for (int x = 0; x < searchW; ++x) {

            float pmean = 0.0f;
            for (int ty = 0; ty < templ.height; ++ty)
                for (int tx = 0; tx < templ.width; ++tx)
                    pmean += image.at(x + tx, y + ty);
            pmean *= invN;

            float numerator = 0.0f;
            float pSSD      = 0.0f;

            for (int ty = 0; ty < templ.height; ++ty) {
                for (int tx = 0; tx < templ.width; ++tx) {
                    const float fd = image.at(x + tx, y + ty) - pmean;
                    const float td = templ.at(tx, ty)          - tmean;
                    numerator += fd * td;
                    pSSD      += fd * fd;
                }
            }
            const float denom = std::sqrt(pSSD) * tNorm;

            // Guard: if either patch is constant (zero variance) NCC is undefined;
            // returning 0 is the standard convention.
            const float ncc = (denom > 1e-10f) ? (numerator / denom) : 0.0f;

            if (ncc > best.score) {
                best = {x, y, ncc};
            }
        }
    }

    return best;
}
