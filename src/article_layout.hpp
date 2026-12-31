#pragma once
#include "boxes.hpp"
#include <map>
#include <typiset/flow.hpp>

namespace typiset::flow {
inline bool is_paragraph(const Block& block) {
    return block.level == 0 && block.role == Role::normal && block.component.command.empty() &&
           block.component.style == NodeStyle::text && block.image.rgb.empty() &&
           !block.component.panel_count;
}

struct MeasureContext {
    Target target;
    int width, size, capacity;
    bool last;

    bool operator==(const MeasureContext&) const = default;
};

class Measurements;

struct PreparedBody {
    flow::VBox boxes;
    std::map<size_t, size_t> starts; // first row -> source block
    size_t resume_block = 0;
    size_t resume_byte = 0;
    size_t first = 0;
    size_t limit = 0;
    std::map<std::string, const Block*> notes;
};

Layout article_base(const Document& doc, Profile profile);
// Full pagination may reuse measurements. Region measurement only fills body.
Layout compose_article(const Document& doc, Profile profile, Measurements* cache = nullptr);
void measure_article_body(const Document& doc, Profile profile, Rect bounds, PreparedBody& body);

struct PageGeometry;

// Return the first unconsumed block. An unchanged index means ordinary block layout.
size_t append_grid(flow::VBox& body,
                   const Document& doc,
                   const PageGeometry& page,
                   const Block& block,
                   size_t index,
                   int track_width);
size_t append_composite(VBox& body,
                        const Document& doc,
                        const Block& block,
                        size_t index,
                        const PageGeometry& page,
                        int track_width,
                        size_t group_start,
                        size_t& deferred_panel_caption);

void finish_article(Layout& result,
                    const Document& doc,
                    const PageGeometry& page,
                    const Appearance& title,
                    Target origin,
                    std::span<const Profile> page_profiles);
} // namespace typiset::flow
