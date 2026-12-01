#include "bmp_image.h"

#include <fstream>
#include <iostream>
#include <stdexcept>

BmpImage::BmpImage(int width, int height, Pixel fill) {
    if (width <= 0 || height <= 0) {
        throw std::invalid_argument("image size must be positive");
    }
    width_ = width;
    height_ = height;
    bit_depth_ = 24;
    pixels_.assign(width * height, fill);
}

// Каждая строка в файле должна занимать кратное 4 число байт,
// поэтому после пикселей дописываются нули
int BmpImage::row_padding() const {
    return (4 - (width_ * 3) % 4) % 4;
}

bool BmpImage::load(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Error: cannot open file " << filename << std::endl;
        return false;
    }

    BmpFileHeader file_header;
    BmpInfoHeader info_header;
    file.read(reinterpret_cast<char*>(&file_header), sizeof(file_header));
    file.read(reinterpret_cast<char*>(&info_header), sizeof(info_header));
    if (!file) {
        std::cerr << "Error: file " << filename << " is too small to be BMP" << std::endl;
        return false;
    }

    if (file_header.type != 0x4D42) {
        std::cerr << "Error: " << filename << " is not a BMP file" << std::endl;
        return false;
    }
    if (info_header.header_size < 40) {
        std::cerr << "Error: unsupported BMP header in " << filename << std::endl;
        return false;
    }
    if (info_header.bit_count != 24 || info_header.compression != 0) {
        std::cerr << "Error: only 24-bit uncompressed BMP is supported ("
                  << filename << " has " << info_header.bit_count << " bits)" << std::endl;
        return false;
    }
    if (info_header.width <= 0 || info_header.height == 0) {
        std::cerr << "Error: wrong image size in " << filename << std::endl;
        return false;
    }

    // Если высота отрицательная, строки уже идут сверху вниз
    bool bottom_up = info_header.height > 0;
    int width = info_header.width;
    int height = bottom_up ? info_header.height : -info_header.height;

    width_ = width;
    height_ = height;
    bit_depth_ = info_header.bit_count;
    pixels_.assign(width * height, Pixel());

    // Пиксели не обязательно идут сразу после заголовков, смещение берём из файла
    file.seekg(file_header.data_offset, std::ios::beg);

    int padding = row_padding();
    char skip[3];
    for (int i = 0; i < height; i++) {
        // в bottom-up файле первая строка данных - это нижняя строка картинки
        int y = bottom_up ? height - 1 - i : i;
        file.read(reinterpret_cast<char*>(&pixels_[y * width]), width * sizeof(Pixel));
        file.read(skip, padding);
        if (!file) {
            std::cerr << "Error: not enough pixel data in " << filename << std::endl;
            pixels_.clear();
            width_ = 0;
            height_ = 0;
            return false;
        }
    }

    return true;
}

bool BmpImage::save(const std::string& filename) const {
    if (is_empty()) {
        std::cerr << "Error: trying to save empty image" << std::endl;
        return false;
    }

    std::ofstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Error: cannot create file " << filename << std::endl;
        return false;
    }

    int padding = row_padding();
    uint32_t data_size = (width_ * 3 + padding) * height_;

    BmpFileHeader file_header = {};
    file_header.type = 0x4D42;
    file_header.data_offset = sizeof(BmpFileHeader) + sizeof(BmpInfoHeader); // 54
    file_header.file_size = file_header.data_offset + data_size;

    BmpInfoHeader info_header = {};
    info_header.header_size = sizeof(BmpInfoHeader);
    info_header.width = width_;
    info_header.height = height_; // пишем всегда bottom-up, как принято
    info_header.planes = 1;
    info_header.bit_count = 24;
    info_header.compression = 0;
    info_header.image_size = data_size;
    info_header.x_pixels_per_meter = 2835; // ~72 dpi
    info_header.y_pixels_per_meter = 2835;

    file.write(reinterpret_cast<const char*>(&file_header), sizeof(file_header));
    file.write(reinterpret_cast<const char*>(&info_header), sizeof(info_header));

    const char zeros[3] = {0, 0, 0};
    for (int i = 0; i < height_; i++) {
        int y = height_ - 1 - i;
        file.write(reinterpret_cast<const char*>(&pixels_[y * width_]), width_ * sizeof(Pixel));
        file.write(zeros, padding);
    }

    if (!file) {
        std::cerr << "Error: failed to write " << filename << std::endl;
        return false;
    }
    return true;
}

void BmpImage::check_coords(int x, int y) const {
    if (x < 0 || x >= width_ || y < 0 || y >= height_) {
        throw std::out_of_range("pixel coordinates out of image");
    }
}

Pixel BmpImage::get_pixel(int x, int y) const {
    check_coords(x, y);
    return pixels_[y * width_ + x];
}

void BmpImage::set_pixel(int x, int y, const Pixel& pixel) {
    check_coords(x, y);
    pixels_[y * width_ + x] = pixel;
}
