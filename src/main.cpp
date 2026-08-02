#include <cstdlib>
#include <iostream>
#include <string>

#include "image.hpp"
#include "ncc.hpp"

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr
            << "Normalized Cross-Correlation template matching\n\n"
            << "Usage: " << argv[0] << " <image> <template>\n\n"
            << "  image    – scene image to search in  (BMP, PGM/P5, PPM/P6)\n"
            << "  template – smaller patch to locate   (same formats)\n\n"
            << "The template must be smaller than or equal to the image in both "
               "dimensions.\n";
        return EXIT_FAILURE;
    }

    const std::string imagePath = argv[1];
    const std::string templPath = argv[2];

    try {
        std::cout << "Loading image    : " << imagePath << '\n';
        const Image image = loadImage(imagePath);
        std::cout << "  -> " << image.width << " x " << image.height << " px\n";

        std::cout << "Loading template : " << templPath << '\n';
        const Image templ = loadImage(templPath);
        std::cout << "  -> " << templ.width << " x " << templ.height << " px\n";

        std::cout << "\nRunning NCC template matching …\n";
        const NCCResult result = computeNCC(image, templ);

        std::cout
            << "\n=== Result ===\n"
            << "Best match top-left  : ("
            << result.x << ", " << result.y << ")\n"
            << "Best match center    : ("
            << result.x + templ.width  / 2 << ", "
            << result.y + templ.height / 2 << ")\n"
            << "NCC score            : " << result.score
            << "  (1.0 = perfect match)\n";

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
