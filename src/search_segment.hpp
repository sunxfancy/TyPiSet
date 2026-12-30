#pragma once
#include <typiset/typiset.hpp>
#include <functional>

namespace typiset::search {
// Independent segment, in revision-local block order. Hits include overlapping
// occurrences and use half-open UTF-8 byte ranges within a single block.
std::string build(const Document& doc);
using Visitor = std::function<bool(unsigned, unsigned, unsigned)>;
void query(const std::string& index, std::string_view text, const Visitor& visit);
} // namespace typiset::search
