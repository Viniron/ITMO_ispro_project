#include "cli_parser.h"
#include <filesystem>
#include <stdexcept>

namespace fs = std::filesystem;

Args::Args(int argc, char** argv) {
    if (argc < 4) {
        throw std::invalid_argument("not enough arguments");
    } else if (argc > 4) {
        throw std::invalid_argument("too many arguments");
    }

    if (argv[1][0] == '\0') {
        throw std::invalid_argument("empty source image name");
    } else if (argv[2][0] == '\0') {
        throw std::invalid_argument("empty watermark name");
    } else if (argv[3][0] == '\0') {
        throw std::invalid_argument("empty output image name");
    }

    source_img_ = argv[1];
    if (!fs::exists(source_img_)) {
        throw std::runtime_error("source image doesn't exist");
    }
    watermark_ = argv[2];
    if (!fs::exists(watermark_)) {
        throw std::runtime_error("watermark image doesn't exist");
    }
    output_img_ = argv[3];
}