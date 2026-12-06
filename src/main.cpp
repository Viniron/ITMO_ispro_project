#include "bmp_image.h"
#include "cli_parser.h"
#include "watermark.h"
#include <iostream>
#include <optional>
#include <stdexcept>

int main(int argc, char** argv) {
    std::optional<Args> args; // Надо, чтобы перехватить исключение, которое бросает конструктор
    try {
        args.emplace(argc, argv); // Настоящий вызов конструктора
    } catch (const std::invalid_argument& e) {
        std::cerr << "Failed to parse: " << e.what() << "\n";
        std::cerr << "Usage: ./bmpwatermark <source> <watermark> <output>\n";
        return 1;
    } catch (const std::runtime_error& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    BmpImage source, watermark;
    bool ok = source.load(args->source_img());
    if (!ok) {
        return 1;  // BmpImage.load() сам пишет сообщение об ошибке
    }
    ok = watermark.load(args->watermark());
    if (!ok) {
        return 1;
    }

    BmpImage result;
    try {
        result = apply_watermark(source, watermark);
    } catch (const std::invalid_argument& e) {
        std::cerr << "Failed to apply the watermark: " << e.what() << "\n";
        return 1;
    }

    ok = result.save(args->output_img()); // BmpImage.load() сам пишет сообщение об ошибке
    return !ok;
}
