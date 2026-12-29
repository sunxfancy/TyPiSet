#include <fstream>
#include <memory>
#include <stdexcept>
#include "compiler_internal.hpp"
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#define STBI_MAX_DIMENSIONS 8192
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

namespace typiset {
Raster read_figure(const std::filesystem::path& root, const std::string& name, size_t& remaining) {
    namespace fs = std::filesystem;
    if (root.empty() || name.empty() || fs::path(name).has_root_path() ||
        name.find(':') != name.npos) {
        throw std::runtime_error("figure requires a relative path and document root");
    }
    auto base = fs::canonical(root);
    auto path = fs::canonical(base / name);
    auto relative = path.lexically_relative(base);
    if (relative.empty() || *relative.begin() == ".." || !fs::is_regular_file(path) ||
        fs::file_size(path) > 16 * 1024 * 1024) {
        throw std::runtime_error("invalid figure path or size");
    }
    std::ifstream in(path, std::ios::binary);
    std::vector<unsigned char> data(std::istreambuf_iterator<char>(in), {});
    int w;
    int h;
    int c;
    if (data.empty() || !stbi_info_from_memory(data.data(), int(data.size()), &w, &h, &c) ||
        3ULL * w * h > 8388608 || 3ULL * w * h > remaining) {
        throw std::runtime_error("invalid figure or RGB budget exceeded");
    }
    std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> rgba(
        stbi_load_from_memory(data.data(), int(data.size()), &w, &h, &c, 4), stbi_image_free);
    if (!rgba || 3ULL * w * h > 8388608 || 3ULL * w * h > remaining) {
        throw std::runtime_error("cannot decode figure");
    }
    Raster out{w, h, {}};
    remaining -= 3ULL * w * h;
    out.rgb.reserve(3ULL * w * h);
    for (int i = 0; i < w * h; i++) {
        auto pixel = rgba.get() + 4 * i;
        for (int k = 0; k < 3; k++) {
            out.rgb.push_back(char(255 - ((255 - pixel[k]) * pixel[3] + 127) / 255));
        }
    }
    return out;
}
} // namespace typiset
