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
enum class Role {
  normal,
  author,
  affiliation,
  abstract,
  keywords,
  reference,
  tableHead,
  tableRow,
  figure
};
// Vector geometry in thousandths of an em, measured from the baseline.
struct MathBreak {
  int x;      // Original horizontal offset in thousandths of an em
  int offset; // Byte position of the next complete vector path
  int penalty;
};
struct Formula {
  int display, number, width, ascent, descent;
  std::string tex, paths;
  std::vector<MathBreak> breaks;
};
struct MathResult {
  Formula formula;
  std::string svg;
};
MathResult render_math(const std::string &source, bool display = false);
struct Raster {
  int width = 0, height = 0;
  std::string rgb;
};
struct Block {
  int level;
  std::string text;
  Role role = Role::normal;
  std::vector<Formula> formulas;
  Raster image;
};
struct Document {
  std::vector<Profile> profiles;
  std::vector<Block> blocks;
  bool article = false;
};
enum class Face { mono, roman, bold, italic };
struct Run {
  double offset, scale;
  std::string content; // scale == 0 denotes text, otherwise a vector outline
};
struct Line {
  int x, y, size;
  std::string text;
  Face face = Face::mono;
  double spacing = 0;
  std::vector<Run> runs;
  Raster image;
  int drawWidth = 0, drawHeight = 0;
};
struct Layout {
  Target target;
  std::vector<std::vector<Line>> pages;
};
std::vector<Profile> compile_styles(const std::filesystem::path &path);
Document compile(std::string markdown, const std::string &script = {},
                 const std::vector<Profile> &styles = {},
                 const std::filesystem::path &root = {});
void validate(const Document &);
std::string encode(const Document &);
Document decode(const std::string &);
Profile resolve(const Document &, Target);
Layout layout(const Document &, Target);
std::string pdf(const Layout &);
} // namespace typiset
