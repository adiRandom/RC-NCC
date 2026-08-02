#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>

#include "image.hpp"       // host-side image loader (std::vector, std::ifstream)
#include "ncc.hpp"         // software reference implementation
#include "ncc_kernel.hpp"  // HLS kernel declaration

// ─────────────────────────────────────────────────────────────────────────────
// Testbench
//
// Runs both the software reference (computeNCC) and the HLS kernel
// (ncc_kernel) on the same input, then checks that the results match within
// a small floating-point tolerance.
//
// When invoked from Vitis HLS csim_design the working directory is the
// project root, so the default paths below resolve correctly.
// ─────────────────────────────────────────────────────────────────────────────

static constexpr float SCORE_TOL = 1e-4f;  // max acceptable score delta

int main(int argc, char* argv[]) {
    const char* img_path  = (argc >= 2) ? argv[1] : "tb/test_scene.pgm";
    const char* tmpl_path = (argc >= 3) ? argv[2] : "tb/test_template.pgm";

    // ── Load images ───────────────────────────────────────────────────────────
    Image image, templ;
    try {
        image = loadImage(img_path);
        templ = loadImage(tmpl_path);
    } catch (const std::exception& e) {
        std::cerr << "Failed to load images: " << e.what() << '\n';
        return EXIT_FAILURE;
    }

    std::cout << "Scene    : " << image.width << " x " << image.height << " px\n"
              << "Template : " << templ.width << " x " << templ.height << " px\n\n";

    // Guard against images that exceed the kernel's compile-time limits.
    if (image.width  > MAX_IMG_COLS || image.height > MAX_IMG_ROWS) {
        std::cerr << "Error: scene exceeds MAX_IMG ("
                  << MAX_IMG_COLS << " x " << MAX_IMG_ROWS << ")\n";
        return EXIT_FAILURE;
    }
    if (templ.width  > MAX_TMPL_COLS || templ.height > MAX_TMPL_ROWS) {
        std::cerr << "Error: template exceeds MAX_TMPL ("
                  << MAX_TMPL_COLS << " x " << MAX_TMPL_ROWS << ")\n";
        return EXIT_FAILURE;
    }

    // ── Software reference ────────────────────────────────────────────────────
    const NCCResult ref = computeNCC(image, templ);
    std::cout << "Software reference:\n"
              << "  Position : (" << ref.x << ", " << ref.y << ")\n"
              << "  Score    : " << ref.score << "\n\n";

    // ── Prepare flat arrays for the HLS kernel ────────────────────────────────
    // Allocated statically to avoid large stack frames.
    static pixel_t img_flat [MAX_IMG_ROWS  * MAX_IMG_COLS];
    static pixel_t tmpl_flat[MAX_TMPL_ROWS * MAX_TMPL_COLS];

    std::memcpy(img_flat,  image.data.data(), image.data.size()  * sizeof(pixel_t));
    std::memcpy(tmpl_flat, templ.data.data(), templ.data.size()  * sizeof(pixel_t));

    // ── HLS kernel ────────────────────────────────────────────────────────────
    int   hls_x{}, hls_y{};
    float hls_score{};

    ncc_kernel(
        img_flat,  image.height, image.width,
        tmpl_flat, templ.height, templ.width,
        &hls_x, &hls_y, &hls_score
    );

    std::cout << "HLS kernel:\n"
              << "  Position : (" << hls_x << ", " << hls_y << ")\n"
              << "  Score    : " << hls_score << "\n\n";

    // ── Verify ────────────────────────────────────────────────────────────────
    const bool pos_ok   = (hls_x == ref.x) && (hls_y == ref.y);
    const bool score_ok = std::abs(hls_score - ref.score) <= SCORE_TOL;

    if (pos_ok && score_ok) {
        std::cout << "PASS  HLS result matches software reference.\n";
        return EXIT_SUCCESS;
    }

    std::cerr << "FAIL\n";
    if (!pos_ok)
        std::cerr << "  Position : HLS (" << hls_x << ", " << hls_y
                  << ")  ref (" << ref.x  << ", " << ref.y << ")\n";
    if (!score_ok)
        std::cerr << "  Score    : HLS " << hls_score
                  << "  ref " << ref.score
                  << "  delta " << std::abs(hls_score - ref.score) << '\n';
    return EXIT_FAILURE;
}
