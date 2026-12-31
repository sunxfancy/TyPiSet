#pragma once
#include <optional>
#include <typiset/typiset.hpp>

namespace typiset::pdf_detail {
struct ResolvedLabels {
    std::vector<std::string> styles;
    // Allocated only when labels or cross-references require rewritten lines.
    std::optional<Layout> rewritten;
};

ResolvedLabels resolve_labels(const Layout& input);
void emit_forms(const Layout& doc,
                std::vector<std::string>& objects,
                const std::vector<size_t>& page_objects);
} // namespace typiset::pdf_detail
