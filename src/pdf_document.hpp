#pragma once
#include <optional>
#include <typiset/typiset.hpp>

namespace typiset::pdf_detail {
std::vector<std::string> resolve_labels(const Layout& input, std::optional<Layout>& copy);
void emit_forms(const Layout& doc,
                std::vector<std::string>& objects,
                const std::vector<size_t>& page_objects);
} // namespace typiset::pdf_detail
