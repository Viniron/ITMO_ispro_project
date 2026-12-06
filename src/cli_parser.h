#ifndef CLI_PARSER
#define CLI_PARSER

#include <filesystem>

class Args {
public:
    Args(int argc, char** argv);

    const std::filesystem::path& source_img() const { return source_img_; }
    const std::filesystem::path& watermark() const { return watermark_; }
    const std::filesystem::path& output_img() const { return output_img_; }

private:
    std::filesystem::path source_img_;
    std::filesystem::path watermark_;
    std::filesystem::path output_img_;
};

#endif