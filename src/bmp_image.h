#ifndef BMP_IMAGE_H
#define BMP_IMAGE_H

#include <cstdint>
#include <string>
#include <vector>

// Структуры заголовков BMP. pack(1) нужен, чтобы компилятор не добавлял
// выравнивание между полями, иначе размер структур не совпадёт с файлом.
#pragma pack(push, 1)
struct BmpFileHeader {
    uint16_t type;        // сигнатура "BM" (0x4D42)
    uint32_t file_size;   // размер всего файла в байтах
    uint16_t reserved1;
    uint16_t reserved2;
    uint32_t data_offset; // откуда начинаются пиксели
};

struct BmpInfoHeader {
    uint32_t header_size; // 40 для BITMAPINFOHEADER
    int32_t width;
    int32_t height;       // > 0 - строки снизу вверх, < 0 - сверху вниз
    uint16_t planes;      // всегда 1
    uint16_t bit_count;   // бит на пиксель, у нас 24
    uint32_t compression; // 0 = BI_RGB, без сжатия
    uint32_t image_size;
    int32_t x_pixels_per_meter;
    int32_t y_pixels_per_meter;
    uint32_t colors_used;
    uint32_t colors_important;
};
#pragma pack(pop)

// Один пиксель. В файле порядок именно такой: синий, зелёный, красный
struct Pixel {
    uint8_t b = 0;
    uint8_t g = 0;
    uint8_t r = 0;
};

// строку пикселей читаем из файла одним read, так что размер должен быть ровно 3 байта
static_assert(sizeof(Pixel) == 3, "Pixel must be 3 bytes");

class BmpImage {
public:
    BmpImage() = default;
    BmpImage(int width, int height, Pixel fill = Pixel());

    bool load(const std::string& filename);
    bool save(const std::string& filename) const;

    int width() const { return width_; }
    int height() const { return height_; }
    int bit_depth() const { return bit_depth_; }
    bool is_empty() const { return pixels_.empty(); }

    // (0, 0) - левый верхний угол
    Pixel get_pixel(int x, int y) const;
    void set_pixel(int x, int y, const Pixel& pixel);

    std::vector<Pixel>& pixels() { return pixels_; }
    const std::vector<Pixel>& pixels() const { return pixels_; }

private:
    int row_padding() const;
    void check_coords(int x, int y) const;

    int width_ = 0;
    int height_ = 0;
    int bit_depth_ = 24;
    // пиксели хранятся построчно сверху вниз, независимо от порядка в файле
    std::vector<Pixel> pixels_;
};

#endif
