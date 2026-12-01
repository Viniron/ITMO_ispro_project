#include <cstdio>
#include <iostream>

#include "../src/watermark.h"

static int failures = 0;

// assert не подходит: в Release-сборке он отключается
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::cerr << "FAIL: " #cond " (line " << __LINE__ << ")\n";    \
            failures++;                                                    \
        }                                                                  \
    } while (0)

static Pixel make_pixel(uint8_t r, uint8_t g, uint8_t b) {
    Pixel p;
    p.r = r;
    p.g = g;
    p.b = b;
    return p;
}

static void test_blend_channel() {
    CHECK(blend_channel(0, 255, 0.5) == 128);
    CHECK(blend_channel(200, 200, 0.4) == 200);  // одинаковые цвета не меняются
    CHECK(blend_channel(100, 50, 0.0) == 100);   // alpha = 0 -> оригинал
    CHECK(blend_channel(100, 50, 1.0) == 50);    // alpha = 1 -> знак
    CHECK(blend_channel(255, 255, 0.5) == 255);  // нет переполнения
}

static void test_same_size() {
    // Белый знак на чёрном с alpha 0.5 -> серый, размер не меняется
    BmpImage black(5, 5, make_pixel(0, 0, 0));
    BmpImage white(5, 5, make_pixel(255, 255, 255));
    BmpImage res = apply_watermark(black, white, 0.5);
    CHECK(res.width() == 5 && res.height() == 5);
    CHECK(res.get_pixel(0, 0).r == 128);
    CHECK(res.get_pixel(4, 4).b == 128);
}

static void test_small_mark_in_corner() {
    // Зелёный знак 2x2 на красной картинке 5x5 - меняется только правый нижний угол
    BmpImage red(5, 5, make_pixel(255, 0, 0));
    BmpImage green(2, 2, make_pixel(0, 255, 0));
    BmpImage res = apply_watermark(red, green, 0.5);
    CHECK(res.get_pixel(0, 0).g == 0);    // вне области - без изменений
    CHECK(res.get_pixel(2, 4).g == 0);    // сосед слева от области
    CHECK(res.get_pixel(4, 2).g == 0);    // сосед сверху от области
    CHECK(res.get_pixel(3, 3).g == 128);  // внутри области
    CHECK(res.get_pixel(4, 4).g == 128);
    CHECK(res.get_pixel(4, 4).r == 128);
}

static void test_big_mark_is_clipped() {
    // Знак больше картинки - не падаем, результат того же размера
    BmpImage base(3, 3, make_pixel(0, 0, 0));
    BmpImage mark(10, 10, make_pixel(255, 255, 255));
    BmpImage res = apply_watermark(base, mark, 0.5);
    CHECK(res.width() == 3 && res.height() == 3);
    CHECK(res.get_pixel(0, 0).r == 128);
}

static void test_base_not_modified() {
    BmpImage base(4, 4, make_pixel(10, 20, 30));
    BmpImage mark(4, 4, make_pixel(200, 200, 200));
    apply_watermark(base, mark, 0.5);
    CHECK(base.get_pixel(0, 0).r == 10);
}

static void test_save_and_load() {
    // Обратная проверка: сохранить результат, загрузить и сравнить
    BmpImage base(7, 5, make_pixel(0, 0, 255));
    BmpImage mark(3, 2, make_pixel(255, 255, 255));
    BmpImage res = apply_watermark(base, mark, 0.4);
    const char* path = "test_watermark_tmp.bmp";
    CHECK(res.save(path));
    BmpImage loaded;
    CHECK(loaded.load(path));
    CHECK(loaded.width() == 7 && loaded.height() == 5);
    CHECK(loaded.get_pixel(6, 4).r == res.get_pixel(6, 4).r);
    CHECK(loaded.get_pixel(0, 0).r == 0);
    std::remove(path);
}

int main() {
    test_blend_channel();
    test_same_size();
    test_small_mark_in_corner();
    test_big_mark_is_clipped();
    test_base_not_modified();
    test_save_and_load();

    if (failures == 0) {
        std::cout << "All watermark tests passed" << std::endl;
        return 0;
    }
    std::cout << failures << " test(s) failed" << std::endl;
    return 1;
}