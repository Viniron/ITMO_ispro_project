add_library(bmp bmp_image.cpp bmp_image.h)
add_library(watermark watermark.cpp watermark.h)
add_library(cli_parser cli_parser.cpp cli_parser.h)

add_executable(bmpwatermark main.cpp)

target_link_libraries(watermark PRIVATE bmp)
target_link_libraries(bmpwatermark PRIVATE bmp watermark cli_parser)