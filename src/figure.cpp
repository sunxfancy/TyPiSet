#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>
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
    if (data.size() >= 5 && data[0] == '%' && data[1] == 'P' && data[2] == 'D' && data[3] == 'F') {
        const auto stamp = std::to_string(std::hash<std::string>{}(path.string()));
        const auto pdf = fs::temp_directory_path() / ("typiset-" + stamp + ".pdf");
        const auto png = fs::temp_directory_path() / ("typiset-" + stamp + ".png");
        {
            std::ofstream out(pdf, std::ios::binary);
            out.write(reinterpret_cast<const char*>(data.data()),
                      static_cast<std::streamsize>(data.size()));
        }
        const auto prefix = fs::temp_directory_path() / ("typiset-" + stamp);
        const std::string command = "pdftoppm -png -cropbox -r 144 -f 1 -l 1 -singlefile \"" +
                                    pdf.string() + "\" \"" + prefix.string() + "\"";
        if (std::system(command.c_str()) != 0) {
            fs::remove(pdf);
            throw std::runtime_error("cannot rasterize PDF figure");
        }
        std::ifstream rendered(png, std::ios::binary);
        data.assign(std::istreambuf_iterator<char>(rendered), {});
        fs::remove(pdf);
        fs::remove(png);
        if (data.empty()) {
            throw std::runtime_error("cannot rasterize PDF figure");
        }
    }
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
