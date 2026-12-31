#pragma once
#include <typiset/book.hpp>

namespace typiset {
// Definitions stay outside package blocks. Only text-bearing nodes can
// carry calls, so equations, drawings and code keep their literal content.
inline bool package_note_prose(const Block& b) {
    return b.role == Role::normal && !b.level && !b.component.command.empty() &&
           (b.component.style == NodeStyle::text || b.component.style == NodeStyle::emphasis);
}

inline bool accepts_footnote_call(const Block& b) {
    return package_note_prose(b) || (b.role == Role::figure && !b.component.panel_count) ||
           (b.component.command.empty() &&
            ((b.role == Role::normal && (b.level == 0 || b.level >= 2)) ||
             (!b.level && (b.role == Role::author || b.role == Role::abstract))));
}
} // namespace typiset
