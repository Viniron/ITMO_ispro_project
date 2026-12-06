#include "bmp_image.h"
#include "cli_parser.h"
#include "watermark.h"
#include <iostream>
#include <optional>
#include <stdexcept>

int main(int argc, char** argv) {
    std::optional<Args> args_opt;
    try {
        args_opt.emplace(argc, argv);
    } catch (const std::invalid_argument& e) {
        std::cerr << "Failed to parse arguments: " << e.what() << "\n";
        std::cerr << "Usage: ./bmpwatermark <source> <watermark> <output>\n";
        return 1;
    } catch (const std::runtime_error& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    const Args args = args_opt.value();

    std::cout << args.source_img() << " " << args.watermark() << " " << args.output_img() << "\n";

    return 0;
}
