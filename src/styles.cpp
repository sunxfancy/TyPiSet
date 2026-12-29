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
    fs::remove(directory, ec);
  }
};

// Pass paths as arguments, never as shell code.
void run_sass(const fs::path &source, const fs::path &output) {
  auto helper = fs::path(TYPISET_STYLE_HELPER);
#ifdef _WIN32
  auto quote = [](const fs::path &p) { return L"\"" + p.wstring() + L"\""; };
  auto js = quote(helper), input = quote(source), result = quote(output);
  const wchar_t *args[] = {L"node", js.c_str(), input.c_str(), result.c_str(),
                           nullptr};
  auto status = _wspawnvp(_P_WAIT, L"node", args);
  if (status == -1)
    throw std::runtime_error("cannot start Node.js for Sass");
#else
  std::string node = "node", js = helper.string(), input = source.string(),
              result = output.string();
  char *args[] = {node.data(), js.data(), input.data(), result.data(), nullptr};
  pid_t child;
  if (posix_spawnp(&child, "node", nullptr, nullptr, args, environ) != 0)
    throw std::runtime_error("cannot start Node.js for Sass");
  int status;
  while (waitpid(child, &status, 0) < 0)
    if (errno != EINTR)
      throw std::runtime_error("cannot wait for Sass");
#endif
  if (status != 0)
    throw std::runtime_error("Sass compilation failed; check the stylesheet "
                             "and run npm ci in the source tree");
}
} // namespace

std::vector<Profile> compile_styles(const fs::path &path) {
  Scratch scratch;
  auto file = scratch.directory / "profiles";
  run_sass(fs::absolute(path), file);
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
