#pragma once
#include <filesystem>
#include <string>
#include <vector>
namespace typiset {
struct Target {
  int width, height;
  bool operator==(const Target &) const = default;
};
struct Profile {
  Target target;
  int margin, columns, size;
};
struct Block {
  int level;
  std::string text;
};
struct Document {
  std::vector<Profile> profiles;
  std::vector<Block> blocks;
};
struct Line {
  int x, y, size;
  std::string text;
};
struct Layout {
  Target target;
  std::vector<std::vector<Line>> pages;
};
std::vector<Profile> compile_styles(const std::filesystem::path &path);
Document compile(std::string markdown, const std::string &script = {},
                 const std::vector<Profile> &styles = {});
void validate(const Document &);
std::string encode(const Document &);
Document decode(const std::string &);
Profile resolve(const Document &, Target);
Layout layout(const Document &, Target);
std::string pdf(const Layout &);
} // namespace typiset
