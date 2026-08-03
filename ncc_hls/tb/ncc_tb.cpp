#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "image.hpp"
#include "ncc.hpp"
#include "ncc_kernel.hpp"

// ─────────────────────────────────────────────────────────────────────────────
// NCC HLS benchmark
//
// For every subfolder in the given directory the testbench:
//   1. Loads source.bmp + template.bmp
//   2. Times the software-reference computeNCC()
//   3. Times the HLS kernel ncc_kernel()
//   4. Compares results and reports PASS / FAIL
//
// When run from Vitis HLS csim_design the working directory is the solution
// root, so pass an absolute path or a path relative to that directory.
// ─────────────────────────────────────────────────────────────────────────────

namespace fs = std::filesystem;
using Clock  = std::chrono::steady_clock;
using Ms     = std::chrono::duration<double, std::milli>;

static constexpr float SCORE_TOL = 1e-4f;

// Flat pixel buffers for the kernel — static to avoid an ~8 MB stack frame.
static pixel_t img_flat [MAX_IMG_ROWS  * MAX_IMG_COLS];
static pixel_t tmpl_flat[MAX_TMPL_ROWS * MAX_TMPL_COLS];

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr
            << "NCC HLS benchmark (SW reference vs HLS kernel)\n\n"
            << "Usage: " << argv[0] << " <benchmark_dir>\n\n"
            << "  benchmark_dir/\n"
            << "    case_01/\n"
            << "      source.bmp\n"
            << "      template.bmp\n"
            << "    case_02/ ...\n";
        return EXIT_FAILURE;
    }

    const fs::path root{argv[1]};
    if (!fs::is_directory(root)) {
        std::cerr << "Error: '" << root.string() << "' is not a directory.\n";
        return EXIT_FAILURE;
    }

    std::vector<fs::path> cases;
    for (const auto& e : fs::directory_iterator(root))
        if (e.is_directory())
            cases.push_back(e.path());
    std::sort(cases.begin(), cases.end());

    if (cases.empty()) {
        std::cerr << "No subdirectories found in '" << root.string() << "'.\n";
        return EXIT_FAILURE;
    }

    // ── Table layout ──────────────────────────────────────────────────────────
    constexpr int W_IDX  =  4;
    constexpr int W_CASE = 20;
    constexpr int W_SW   = 11;
    constexpr int W_HLS  = 11;
    constexpr int W_STAT =  7;
    constexpr int W_POS  = 14;
    constexpr int W_SCO  =  9;
    const std::string rule(W_IDX + W_CASE + W_SW + W_HLS + W_STAT + W_POS + W_SCO, '-');

    std::cout << "Benchmark : " << fs::absolute(root).string() << '\n'
              << "Cases     : " << cases.size() << "\n\n"
              << std::left
              << std::setw(W_IDX)  << "#"
              << std::setw(W_CASE) << "Case"
              << std::right
              << std::setw(W_SW)   << "SW (ms)"
              << std::setw(W_HLS)  << "HLS (ms)"
              << std::setw(W_STAT) << "Match"
              << std::setw(W_POS)  << "Position"
              << std::setw(W_SCO)  << "Score"
              << '\n' << rule << '\n';

    double total_sw_ms  = 0.0;
    double total_hls_ms = 0.0;
    int    n_ok   = 0;
    int    n_fail = 0;
    int    n_err  = 0;

    for (int i = 0; i < static_cast<int>(cases.size()); ++i) {
        const auto& dir       = cases[i];
        const auto  src_path  = dir / "source.bmp";
        const auto  tmpl_path = dir / "template.bmp";

        std::cout << std::left  << std::setw(W_IDX)  << (i + 1)
                  << std::left  << std::setw(W_CASE) << dir.filename().string();
        std::cout.flush();

        if (!fs::exists(src_path) || !fs::exists(tmpl_path)) {
            std::cout << "  SKIP – missing source.bmp or template.bmp\n";
            ++n_err;
            continue;
        }

        try {
            const Image image = loadImage(src_path.string());
            const Image templ = loadImage(tmpl_path.string());

            if (image.width  > MAX_IMG_COLS  || image.height > MAX_IMG_ROWS ||
                templ.width  > MAX_TMPL_COLS || templ.height > MAX_TMPL_ROWS) {
                std::cout << "  SKIP – exceeds kernel limits ("
                          << MAX_IMG_COLS  << 'x' << MAX_IMG_ROWS  << " / "
                          << MAX_TMPL_COLS << 'x' << MAX_TMPL_ROWS << ")\n";
                ++n_err;
                continue;
            }

            // ── SW reference ──────────────────────────────────────────────────
            const auto   sw_t0 = Clock::now();
            const NCCResult ref = computeNCC(image, templ);
            const double sw_ms  = Ms(Clock::now() - sw_t0).count();
            total_sw_ms += sw_ms;

            // ── HLS kernel ────────────────────────────────────────────────────
            std::memcpy(img_flat,  image.data.data(), image.data.size()  * sizeof(pixel_t));
            std::memcpy(tmpl_flat, templ.data.data(), templ.data.size()  * sizeof(pixel_t));

            int   hls_x{}, hls_y{};
            float hls_score{};

            const auto hls_t0 = Clock::now();
            ncc_kernel(img_flat,  image.height, image.width,
                       tmpl_flat, templ.height, templ.width,
                       &hls_x, &hls_y, &hls_score);
            const double hls_ms = Ms(Clock::now() - hls_t0).count();
            total_hls_ms += hls_ms;

            const bool match =
                (hls_x == ref.x) && (hls_y == ref.y) &&
                std::abs(hls_score - ref.score) <= SCORE_TOL;

            if (match) ++n_ok; else ++n_fail;

            std::ostringstream pos;
            pos << '(' << ref.x << ',' << ref.y << ')';

            std::cout << std::right << std::fixed
                      << std::setw(W_SW)   << std::setprecision(3) << sw_ms
                      << std::setw(W_HLS)  << hls_ms
                      << std::setw(W_STAT) << (match ? "PASS" : "FAIL")
                      << std::setw(W_POS)  << pos.str()
                      << std::setw(W_SCO)  << std::setprecision(5) << ref.score
                      << '\n';

        } catch (const std::exception& e) {
            std::cout << "  ERROR – " << e.what() << '\n';
            ++n_err;
        }
    }

    std::cout << rule << '\n'
              << std::left  << std::setw(W_IDX + W_CASE) << "TOTAL"
              << std::right << std::fixed << std::setprecision(3)
              << std::setw(W_SW)  << total_sw_ms
              << std::setw(W_HLS) << total_hls_ms
              << "  (" << n_ok << " pass";
    if (n_fail) std::cout << ", " << n_fail << " fail";
    if (n_err)  std::cout << ", " << n_err  << " skip/err";
    std::cout << ")\n";

    return (n_fail || n_err) ? EXIT_FAILURE : EXIT_SUCCESS;
}
