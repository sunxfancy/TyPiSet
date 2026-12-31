#pragma once
#include <cstddef>
#include <string_view>
#include <vector>

namespace typiset {
struct FontResource;

struct ShapingOptions {
    const char* language = "und";
    bool disable_ligatures = false;
    bool small_caps = false;
};

// Advances and offsets are thousandths of an em, positive y points up.
struct ShapedGlyph {
    unsigned gid;
    int advance, x, y;
};

struct Cluster {
    std::size_t byte, end;
    std::vector<ShapedGlyph> glyphs;
};

// Each call covers one direction and one font. Clusters are in source order
// with half-open UTF-8 ranges. Glyphs inside a cluster stay in drawing order.
std::vector<Cluster>
shape_text(const FontResource& font, std::string_view text, bool rtl, ShapingOptions options);
} // namespace typiset
