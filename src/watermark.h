#ifndef WATERMARK_H
#define WATERMARK_H

#include <cstdint>

#include "bmp_image.h"

// Прозрачность водяного знака по умолчанию
const double kDefaultAlpha = 0.4;

// Смешивает один цветовой канал: orig * (1 - alpha) + mark * alpha
uint8_t blend_channel(uint8_t orig, uint8_t mark, double alpha);

// Смешивает два пикселя (B, G, R)
Pixel blend_pixels(const Pixel& orig, const Pixel& mark, double alpha);

// Накладывает mark на base в правый нижний угол.
// Возвращает новое изображение, base не изменяется.
BmpImage apply_watermark(const BmpImage& base, const BmpImage& mark,
                         double alpha = kDefaultAlpha);

#endif