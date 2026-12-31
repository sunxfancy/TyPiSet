#pragma once
#include "boxes.hpp"
#include <map>
#include <typiset/flow.hpp>

namespace typiset::flow {
inline bool is_paragraph(const Block& block) {
    return block.level == 0 && block.role == Role::normal && block.component.command.empty() &&
           block.component.style == NodeStyle::text && block.image.rgb.empty() &&
           !block.component.panelCount;
}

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
Layout compose_article(const Document& doc,
                       Profile profile,
                       Measurements* cache,
                       PreparedBody* prepared = nullptr,
                       flow::Rect measure = {});
} // namespace typiset::flow
