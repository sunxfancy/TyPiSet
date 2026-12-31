#pragma once
#include <typiset/typiset.hpp>

namespace typiset::pdf_detail {
std::vector<std::string> resolve_labels(Layout& resolved);
void emit_forms(const Layout& doc,
                std::vector<std::string>& objects,
                const std::vector<size_t>& page_objects);
} // namespace typiset::pdf_detail
