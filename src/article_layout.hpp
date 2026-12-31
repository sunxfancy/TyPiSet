#pragma once
#include "pagination_memo.hpp"
#include <typiset/flow.hpp>
#include <optional>

namespace typiset::flow {
inline bool is_paragraph(const Block& block) {
    return block.level == 0 && block.role == Role::normal && block.component.command.empty() &&
           block.component.style == NodeStyle::text && block.image.rgb.empty() &&
           !block.component.panelCount;
}

struct MeasuredParagraph {
    std::vector<flow::Box> lines;
    size_t bytes;
};

struct Measurements {
    size_t budget, retained = 0, reused = 0;
    std::optional<Target> target;
    std::map<size_t, MeasuredParagraph> entries;
    flow::PaginationMemo pagination;

    void erase(size_t index) {
        if (auto it = entries.find(index); it != entries.end()) {
            retained -= it->second.bytes;
            entries.erase(it);
        }
    }

    void remember(size_t index, const std::vector<flow::Box>& rows) {
        // Count logical payload including shaped runs, outlines and links.
        size_t bytes = sizeof(MeasuredParagraph) + sizeof(flow::Box) * rows.size();
        for (const auto& row : rows) {
            if (!row.children.empty()) {
                return;
            }
            const auto& l = row.line;
            bytes += l.text.size() + l.anchor.size() + l.headingText.size() + l.image.rgb.size();
            for (const auto& run : l.runs) {
                bytes += sizeof(Run) + run.content.size() + run.mathSource.size();
            }
            for (const auto& link : l.links) {
                bytes += sizeof(LinkArea) + link.target.size();
            }
            if (bytes > (budget - budget / 4) - retained) {
                return;
            }
        }
        if (bytes <= (budget - budget / 4) - retained &&
            entries.emplace(index, MeasuredParagraph{rows, bytes}).second) {
            retained += bytes;
        }
    }
};

struct PreparedBody {
    flow::VBox boxes;
    std::map<size_t, size_t> starts; // first row -> source block
    size_t resume_block = 0, resume_byte = 0;
    size_t first = 0, limit = 0;
    std::map<std::string, const Block*> notes;
};

Layout article_base(const Document& doc, Profile profile);
Layout compose_article(const Document& doc,
                       Profile profile,
                       Measurements* cache,
                       PreparedBody* prepared = nullptr,
                       flow::Rect measure = {});
} // namespace typiset::flow
