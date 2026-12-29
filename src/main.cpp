#include <charconv>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <typiset/typiset.hpp>
namespace fs = std::filesystem;
std::string read(const char *path) {
  std::ifstream in(path, std::ios::binary | std::ios::ate);
  auto n = in.tellg();
  if (n < 0 || n > 16 * 1024 * 1024)
    throw std::runtime_error(std::string("cannot read or oversized: ") + path);
  std::string data(static_cast<size_t>(n), 0);
  if (!in.seekg(0).read(data.data(), n))
    throw std::runtime_error("read failed");
  return data;
}
int number(std::string_view s) {
  int v = 0;
  auto end = s.data() + s.size();
  auto [ptr, ec] = std::from_chars(s.data(), end, v);
  if (ec != std::errc{} || ptr != end)
    throw std::runtime_error("invalid dimension");
  return v;
}
int main(int argc, char **argv) try {
  using namespace typiset;
  std::string data;
#ifndef TYPISET_READER_ONLY
  if (argc >= 4 && std::string_view(argv[1]) == "build") {
    std::vector<PackageSource> packages;
    std::vector<fs::path> fonts;
    const char *script = nullptr, *style = nullptr;
    for (int i = 4; i < argc; i += 2) {
      std::string_view flag = argv[i];
      if (i + 1 == argc)
        throw std::runtime_error("missing option value");
      if (flag == "--font")
        fonts.emplace_back(argv[i + 1]);
      else if (flag == "--package")
        packages.push_back({argv[i + 1], read(argv[i + 1])});
      else if (flag == "--bib")
        packages.push_back({argv[i + 1], read(argv[i + 1]), true});
      else if (flag == "--style" && !style)
        style = argv[i + 1];
      else if (flag == "--script" && !script)
        script = argv[i + 1];
      else
        throw std::runtime_error("unknown or repeated build flag: " +
                                 std::string(flag));
      if (fs::exists(argv[3]) && fs::equivalent(argv[i + 1], argv[3]))
        throw std::runtime_error("refusing to overwrite build input");
    }
    data =
        encode(compile(read(argv[2]), script ? read(script) : "",
                       style ? compile_styles(style) : Stylesheet{},
                       fs::absolute(argv[2]).parent_path(), packages, fonts));
  } else
#endif
      if (argc == 8 && std::string_view(argv[1]) == "export" &&
          std::string_view(argv[4]) == "--target" &&
          std::string_view(argv[6]) == "--format" &&
          std::string_view(argv[7]) == "pdf") {
    std::string_view dims = argv[5];
    auto x = dims.find('x');
    if (x == dims.npos)
      throw std::runtime_error("expected WIDTHxHEIGHT");
    data = pdf(layout(decode(read(argv[2])),
                      {number(dims.substr(0, x)), number(dims.substr(x + 1))}));
  } else {
#ifndef TYPISET_READER_ONLY
    std::cerr << "typiset build INPUT.md OUTPUT.typs [--font face.ttf] "
                 "[--package parser.js] "
                 "[--bib references.bib] "
                 "[--script build.js] "
                 "[--style FILE.scss|FILE.sass]\n";
#endif
    std::cerr << "typiset export INPUT.typs OUTPUT.pdf --target WIDTHxHEIGHT "
                 "--format pdf\n";
    return 2;
  }
  if (fs::exists(argv[3]) && fs::equivalent(argv[2], argv[3]))
    throw std::runtime_error("refusing to overwrite input");
  std::ofstream out(argv[3], std::ios::binary);
  out.exceptions(std::ios::failbit | std::ios::badbit);
  out.write(data.data(), data.size());
  out.close();
  return 0;
} catch (const std::exception &e) {
  std::cerr << "typiset: " << e.what() << '\n';
  return 1;
}
