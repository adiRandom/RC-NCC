#include <algorithm>
#include <chrono>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "image.hpp"
#include "ncc.hpp"

namespace fs = std::filesystem;
using Clock  = std::chrono::steady_clock;
using Ms     = std::chrono::duration<double, std::milli>;

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr
            << "NCC benchmark\n\n"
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
    constexpr int W_CASE = 24;
    constexpr int W_TIME = 12;
    constexpr int W_POS  = 14;
    constexpr int W_SCO  =  9;
    const std::string rule(W_IDX + W_CASE + W_TIME + W_POS + W_SCO, '-');

    std::cout << "Benchmark : " << fs::absolute(root).string() << '\n'
              << "Cases     : " << cases.size() << "\n\n"
              << std::left
              << std::setw(W_IDX)  << "#"
              << std::setw(W_CASE) << "Case"
              << std::right
              << std::setw(W_TIME) << "NCC (ms)"
              << std::setw(W_POS)  << "Position"
              << std::setw(W_SCO)  << "Score"
              << '\n' << rule << '\n';

    double total_ms = 0.0;
    int    n_ok = 0, n_err = 0;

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

            const auto t0     = Clock::now();
            const NCCResult r = computeNCC(image, templ);
            const double ms   = Ms(Clock::now() - t0).count();

            total_ms += ms;
            ++n_ok;

            std::ostringstream pos;
            pos << '(' << r.x << ',' << r.y << ')';

            std::cout << std::right
                      << std::setw(W_TIME) << std::fixed << std::setprecision(3) << ms
                      << std::setw(W_POS)  << pos.str()
                      << std::setw(W_SCO)  << std::setprecision(5) << r.score
                      << '\n';
        } catch (const std::exception& e) {
            std::cout << "  ERROR – " << e.what() << '\n';
            ++n_err;
        }
    }

    std::cout << rule << '\n'
              << std::left  << std::setw(W_IDX + W_CASE) << "TOTAL"
              << std::right << std::setw(W_TIME)
              << std::fixed << std::setprecision(3) << total_ms
              << "  (" << n_ok << " ok";
    if (n_err) std::cout << ", " << n_err << " skipped/errors";
    std::cout << ")\n";

    return n_err ? EXIT_FAILURE : EXIT_SUCCESS;
}
