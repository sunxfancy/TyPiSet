#include <filesystem>
#include <fstream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <typiset/typiset.hpp>
#ifdef _WIN32
#include <process.h>
#else
#include <cerrno>
#include <spawn.h>
#include <sys/wait.h>
extern char **environ;
#endif

namespace typiset {
namespace fs = std::filesystem;
namespace {
struct Scratch {
  fs::path directory;
  Scratch() {
    std::random_device random;
    for (int i = 0; i < 8; ++i) {
      directory =
          fs::temp_directory_path() / ("typiset-" + std::to_string(random()) +
                                       "-" + std::to_string(random()));
      if (fs::create_directory(directory))
        return;
    }
    throw std::runtime_error("cannot create style workspace");
  }
  ~Scratch() {
    std::error_code ec;
    fs::remove(directory / "profiles", ec);
    fs::remove(directory / "input", ec);
    fs::remove(directory, ec);
  }
};

// Pass paths as arguments, never as shell code.
void run_node(const fs::path &source, const fs::path &output,
              bool math = false) {
  auto helper = fs::path(TYPISET_STYLE_HELPER);
  if (math)
    helper.replace_filename("equations.mjs");
#ifdef _WIN32
  auto quote = [](const fs::path &p) { return L"\"" + p.wstring() + L"\""; };
  auto js = quote(helper), input = quote(source), result = quote(output);
  const wchar_t *args[] = {L"node", js.c_str(), input.c_str(), result.c_str(),
                           nullptr};
  auto status = _wspawnvp(_P_WAIT, L"node", args);
  if (status == -1)
    throw std::runtime_error("cannot start Node.js (check PATH)");
#else
  std::string node = "node", js = helper.string(), input = source.string(),
              result = output.string();
  char *args[] = {node.data(), js.data(), input.data(), result.data(), nullptr};
  pid_t child;
  if (posix_spawnp(&child, "node", nullptr, nullptr, args, environ) != 0)
    throw std::runtime_error("cannot start Node.js (check PATH)");
  int status;
  while (waitpid(child, &status, 0) < 0)
    if (errno != EINTR)
      throw std::runtime_error("cannot wait for Sass");
#endif
  if (status != 0)
    throw std::runtime_error(
        math ? "math compilation failed; check TeX and npm ci"
             : "Sass compilation failed; check the stylesheet "
               "and run npm ci in the source tree");
}
} // namespace

std::string render_math_json(const std::string &request) {
  Scratch scratch;
  auto source = scratch.directory / "input",
       result = scratch.directory / "profiles";
  std::ofstream out(source, std::ios::binary);
  out.exceptions(std::ios::failbit | std::ios::badbit);
  out << '\0' << request;
  out.close();
  run_node(source, result, true);
  std::ifstream in(result, std::ios::binary);
  if (!in || fs::file_size(result) > 8388608)
    throw std::runtime_error("invalid math response");
  return std::string(std::istreambuf_iterator<char>(in), {});
}

void prepare_math(Document &doc) {
  bool needed = false;
  for (auto &b : doc.blocks) {
    if (b.text.find('\x01') != std::string::npos)
      throw std::runtime_error("reserved math token");
    if (b.text.find('$') != std::string::npos ||
        b.text.find("\\(") != std::string::npos || b.text.starts_with("\\[") ||
        b.text.find("\\eqref{") != std::string::npos)
      needed = true;
  }
  if (!needed)
    return;
  Scratch scratch;
  auto source = scratch.directory / "input",
       result = scratch.directory / "profiles";
  {
    std::ofstream out(source, std::ios::binary);
    out.exceptions(std::ios::failbit | std::ios::badbit);
    bool first = true;
    for (auto &b : doc.blocks) {
      if (!first)
        out << '\n';
      first = false;
      out << b.text;
    }
    out.close();
  }
  run_node(source, result, true);
  std::ifstream in(result);
  for (auto &b : doc.blocks) {
    if (!std::getline(in, b.text))
      throw std::runtime_error("missing math block");
    for (char c : b.text)
      if (c == 1) {
        Formula f{};
        std::string header;
        if (!std::getline(in, header) ||
            !(std::istringstream(header) >> f.display >> f.number >> f.width >>
              f.ascent >> f.descent) ||
            !std::getline(in, f.tex) || !std::getline(in, f.paths))
          throw std::runtime_error("invalid math data");
        b.formulas.push_back(std::move(f));
      }
  }
}
std::vector<Profile> compile_styles(const fs::path &path) {
  Scratch scratch;
  auto file = scratch.directory / "profiles";
  run_node(fs::absolute(path), file);
  std::ifstream in(file);
  std::vector<Profile> profiles;
  std::string line;
  while (std::getline(in, line)) {
    Profile p{};
    std::istringstream fields(line);
    std::string extra;
    if (!(fields >> p.target.width >> p.target.height >> p.margin >>
          p.columns >> p.size) ||
        fields >> extra || profiles.size() == 256)
      throw std::runtime_error("invalid Sass profile data");
    profiles.push_back(p);
  }
  if (!in.eof() || profiles.empty())
    throw std::runtime_error("cannot read Sass profiles");
  return profiles;
}
} // namespace typiset
