#pragma once
#include <typiset/typiset.hpp>
#include <algorithm>

// The layout selector and the wire version selector must agree on the
// features that cannot be handled by a plain text document.
namespace typiset::features {
inline bool has_math(const Document& d) {
    return std::any_of(
        d.blocks.begin(), d.blocks.end(), [](auto& b) { return !b.formulas.empty(); });
}

inline bool needs_links(const Block& b) {
    return !b.links.empty() || (b.component.command.empty() && !b.component.anchor.empty());
}

inline bool extended(const Document& d) {
    if (!d.fonts.empty() || std::any_of(d.profiles.begin(), d.profiles.end(), [](auto& p) {
            return p.gutter != 0 || p.separate_edges() || p.column_gap != 16;
        })) {
        return true;
    }
    for (auto& b : d.blocks) {
        if (needs_links(b) || !b.component.command.empty() || b.appearance.active() ||
            b.role >= Role::table_head) {
            return true;
        }
        for (auto& f : b.formulas) {
            if (!f.breaks.empty()) {
                return true;
            }
        }
    }
    return false;
}

inline bool requires_composition(const Document& doc) {
    return doc.article || has_math(doc) || extended(doc);
}
} // namespace typiset::features
