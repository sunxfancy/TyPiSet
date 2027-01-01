#pragma once
#include <typiset/typiset.hpp>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace typiset {
void serve_preview(const std::vector<std::filesystem::path>& inputs,
                   int port,
                   const std::filesystem::path& directory,
                   const std::function<Layout()>& render);
}
