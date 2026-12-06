#include "watermark.h"
#include "bmp_image.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

uint8_t blend_channel(uint8_t orig, uint8_t mark, double alpha) {
    // Считаем в double: сумма двух байтов не поместилась бы в uint8_t
    double mixed = orig * (1.0 - alpha) + mark * alpha;
    int rounded = static_cast<int>(std::lround(mixed));
    return static_cast<uint8_t>(std::clamp(rounded, 0, 255));
}

Pixel blend_pixels(const Pixel& orig, const Pixel& mark, double alpha) {
    Pixel result;
    result.b = blend_channel(orig.b, mark.b, alpha);
    result.g = blend_channel(orig.g, mark.g, alpha);
    result.r = blend_channel(orig.r, mark.r, alpha);
    return result;
}

BmpImage apply_watermark(const BmpImage& base, const BmpImage& mark, double alpha) {
    if (alpha < 0.0 || alpha > 1.0) {
        throw std::invalid_argument("alpha must be in [0, 1]");
    }
    if (base.is_empty() || mark.is_empty()) {
        throw std::invalid_argument("cannot apply watermark to empty image");
    }

    BmpImage result = base;

    // Область наложения - пересечение размеров, чтобы не выйти за границы
    int w = std::min(base.width(), mark.width());
    int h = std::min(base.height(), mark.height());

    // Сдвиг в правый нижний угол. (0, 0) - левый верхний угол,
    // BmpImage уже хранит строки сверху вниз, переворачивать не нужно
    int off_x = base.width() - w;
    int off_y = base.height() - h;

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            Pixel orig = result.get_pixel(off_x + x, off_y + y);
            Pixel mixed = blend_pixels(orig, mark.get_pixel(x, y), alpha);
            result.set_pixel(off_x + x, off_y + y, mixed);
        }
    }
    return result;
}