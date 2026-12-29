#include <set>
#include <stdexcept>
#include <typiset/typiset.hpp>
namespace typiset {
void validate(const Document &d) {
  if (d.blocks.empty() || d.blocks.size() > 100000 || d.profiles.size() > 256)
    throw std::runtime_error("invalid block or profile count");
  std::set<std::pair<int, int>> seen;
  for (auto p : d.profiles) {
    auto [w, h] = p.target;
    if (w < 120 || h < 120 || w > 20000 || h > 20000 || p.margin < 0 ||
        p.margin > 10000 || p.size < 6 || p.size > 48 || p.columns < 1 ||
        p.columns > 4 ||
        (w - 2 * p.margin - 16 * (p.columns - 1)) / p.columns < 3 * p.size ||
        h - 2 * p.margin < 3 * p.size || !seen.emplace(w, h).second)
      throw std::runtime_error("invalid or duplicate page profile");
  }
  if (d.article && d.blocks.front().level != 1)
    throw std::runtime_error("article requires a title");
  size_t total = 0;
  for (auto &b : d.blocks) {
    if (static_cast<unsigned>(b.role) >
            static_cast<unsigned>(Role::reference) ||
        (b.role != Role::normal && (!d.article || b.level)))
      throw std::runtime_error("invalid role");
    total += b.text.size();
    if (b.level < 0 || b.level > 6 || b.text.empty() || total > 8 * 1024 * 1024)
      throw std::runtime_error("invalid block or text limit exceeded");
    for (unsigned char c : b.text)
      if (c < 32 || c > 126)
        throw std::runtime_error("prototype requires printable ASCII text");
  }
}
std::string encode(const Document &d) {
  validate(d);
  std::string out = "TYPS";
  auto put = [&](unsigned v) {
    for (int i = 0; i < 4; i++) {
      out.push_back(static_cast<char>(v & 255));
      v >>= 8;
    }
  };
  put(d.article ? 2 : 1);
  put(static_cast<unsigned>(d.profiles.size()));
  for (auto p : d.profiles) {
    put(p.target.width);
    put(p.target.height);
    put(p.margin);
    put(p.columns);
    put(p.size);
  }
  put(static_cast<unsigned>(d.blocks.size()));
  for (auto &b : d.blocks) {
    put(b.level);
    if (d.article)
      put(static_cast<unsigned>(b.role));
    put(static_cast<unsigned>(b.text.size()));
    out += b.text;
  }
  return out;
}
Document decode(const std::string &s) {
  size_t pos = 4;
  auto get = [&]() {
    if (s.size() - pos < 4)
      throw std::runtime_error("truncated TYPS");
    unsigned v = 0;
    for (int i = 0; i < 4; i++)
      v |= static_cast<unsigned>(static_cast<unsigned char>(s[pos++]))
           << (8 * i);
    if (v > 8388608)
      throw std::runtime_error("oversized field");
    return static_cast<int>(v);
  };
  int version = s.starts_with("TYPS") ? get() : 0;
  if (version != 1 && version != 2)
    throw std::runtime_error("unsupported TYPS file");
  Document d;
  d.article = version == 2;
  int n = get();
  if (n > 256)
    throw std::runtime_error("too many profiles");
  while (n--)
    d.profiles.push_back({{get(), get()}, get(), get(), get()});
  n = get();
  if (n > 100000)
    throw std::runtime_error("too many blocks");
  while (n--) {
    int level = get();
    auto role = d.article ? static_cast<Role>(get()) : Role::normal;
    size_t len = get();
    if (len > s.size() - pos)
      throw std::runtime_error("truncated block");
    d.blocks.push_back({level, s.substr(pos, len), role});
    pos += len;
  }
  if (pos != s.size())
    throw std::runtime_error("trailing data");
  validate(d);
  return d;
}
} // namespace typiset
