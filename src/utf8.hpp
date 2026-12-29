#pragma once
#include <stdexcept>
#include <string_view>
namespace typiset {
// Decode one Unicode scalar. Offsets remain byte-based for source spans.
inline unsigned next_utf8(std::string_view text, size_t &pos) {
  if (pos >= text.size())
    throw std::runtime_error("missing UTF-8 character");
  unsigned lead = static_cast<unsigned char>(text[pos++]);
  if (lead < 128)
    return lead;
  if (lead < 0xc2 || lead > 0xf4)
    throw std::runtime_error("invalid UTF-8 lead byte");
  int more = lead < 0xe0 ? 1 : lead < 0xf0 ? 2 : 3;
  unsigned cp = lead & (0x7f >> (more + 1));
  for (int i = 0; i < more; ++i) {
    if (pos >= text.size())
      throw std::runtime_error("truncated UTF-8 character");
    unsigned ch = static_cast<unsigned char>(text[pos++]);
    if ((ch & 0xc0) != 0x80)
      throw std::runtime_error("invalid UTF-8 continuation");
    cp = (cp << 6) | (ch & 0x3f);
  }
  if ((more == 2 && cp < 0x800) || (more == 3 && cp < 0x10000) ||
      cp > 0x10ffff || (cp >= 0xd800 && cp <= 0xdfff))
    throw std::runtime_error("invalid Unicode scalar");
  return cp;
}
inline bool non_ascii(std::string_view s) {
  for (unsigned char c : s)
    if (c >= 128)
      return true;
  return false;
}
} // namespace typiset
