#pragma once
#include <filesystem>
#include <string>

namespace typiset {
inline std::string path_utf8(const std::filesystem::path& path) {
    auto bytes = path.u8string();
    return {reinterpret_cast<const char*>(bytes.data()), bytes.size()};
}

} // namespace typiset
