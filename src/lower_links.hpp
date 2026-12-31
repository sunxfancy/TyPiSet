#pragma once
#include <typiset/typiset.hpp>

namespace typiset {
// Requires isolated formulas. All spans in the resulting document use final byte offsets.
void lower_links(Document& doc);
} // namespace typiset
