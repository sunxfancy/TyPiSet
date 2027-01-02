#include "article_layout.hpp"
#include "pagination.hpp"
#include "block_layout.hpp"
#include "grid.hpp"
#include "paragraph.hpp"
#include "unicode_wrap.hpp"
#include "style_properties.hpp"

namespace typiset::flow {
static std::vector<Box> continuation(const Block& block, int width, int size, const Fonts& fonts) {
    Block label{};
    label.text = block.component.continuation();
    if (label.text.empty()) {
        const int locale = engine::extra(block.appearance, engine::Extra::locale, 1);
        if (locale != 3 && locale != 4) {
            return {};
        }
        // Older archives may not include the generated caption glyphs.
        for (unsigned cp : {locale == 3 ? U'续' : U'續', U'表'}) {
            if (std::ranges::none_of(fonts,
                                     [&](const auto& f) { return cjk::lookup_glyph(f, cp); })) {
                return {};
            }
        }
        label.text = locale == 3 ? "续表" : "續表";
    } else {
        label.component.style = NodeStyle::emphasis;
    }
    return wrap(label, width, size, fonts);
}

size_t append_grid(flow::VBox& body,
                   const Document& doc,
                   const PageGeometry& page,
                   const Block& block,
                   size_t index,
                   int track_width) {
    const auto& style = block.appearance;
    size_t end = index + 1;
    while (end < doc.blocks.size() && doc.blocks[end].role == Role::table_row &&
           doc.blocks[end].component.command == block.component.command) {
        ++end;
    }
    const int left = left_inset(style, track_width);
    auto table = advanced_grid(doc.blocks,
                               index,
                               end,
                               content_width(style, track_width),
                               page.profile.size,
                               page.available_height,
                               doc.fonts,
                               page.profile.target);
    for (auto& row : table) {
        shift_box(row, left);
        decorate_box(row, style, track_width);
    }
    apply_block_spacing(table, style);
    if (!block.component.anchor.empty()) {
        auto& children = table.front().children;
        auto ink = std::ranges::find_if(children, ink_line);
        (ink == children.end() ? children.front() : *ink).anchor = block.component.anchor;
    }
    const int caption_size = std::max(6, page.profile.size - 2);
    auto caption = continuation(block, track_width, caption_size, doc.fonts);
    body.append_table(std::move(table), caption_size, page.available_height, caption);
    return end;
}

size_t append_composite(VBox& body,
                        const Document& doc,
                        const Block& block,
                        size_t index,
                        const PageGeometry& page,
                        int track_width,
                        size_t group_start,
                        size_t& deferred_panel_caption) {
    const auto& style = block.appearance;
    if (block.component.style == NodeStyle::aligned) {
        auto end = index + 1;
        while (end < doc.blocks.size() && doc.blocks[end].component.style == NodeStyle::aligned &&
               !doc.blocks[end].component.indent) {
            ++end;
        }
        aligned_boxes(body, doc.blocks, index, end, track_width, page.profile.size);
        return end;
    }
    if (block.role == Role::table_head && block.component.command.empty()) {
        const int base = style.size ? style.size + 1 : page.profile.size;
        const int left = left_inset(style, track_width);
        const int inner = content_width(style, track_width);
        const int split = plain_split(doc, index, inner, base);
        std::vector<Box> table;
        table.push_back(grid_row(
            block, inner, base, false, doc.fonts, block.component.grid, &block.appearance, split));
        size_t end = index + 1;
        while (end < doc.blocks.size() && doc.blocks[end].role == Role::table_row &&
               doc.blocks[end].component.command.empty()) {
            Block row_scratch{};
            const auto& row_block =
                resolve_style(doc.blocks[end++], page.profile.target, row_scratch);
            const int row_base =
                row_block.appearance.size ? row_block.appearance.size + 1 : page.profile.size;
            table.push_back(grid_row(row_block,
                                     inner,
                                     row_base,
                                     false,
                                     doc.fonts,
                                     block.component.grid,
                                     &row_block.appearance,
                                     split));
        }
        for (size_t i = 0; i < table.size(); ++i) {
            Block row_scratch{};
            const auto& row_block =
                resolve_style(doc.blocks[index + i], page.profile.target, row_scratch);
            Appearance look = row_block.appearance;
            if (i > 0) {
                if (look.table.row_padding < 0) {
                    look.table.row_padding = style.table.row_padding;
                }
                if (look.color < 0) {
                    look.color = style.color;
                }
                if (look.background < 0) {
                    look.background = style.background;
                }
                if (!look.decoration) {
                    look.decoration = style.decoration;
                }
                if (!look.font.letter_spacing) {
                    look.font.letter_spacing = style.font.letter_spacing;
                }
            }
            shift_box(table[i], left);
            decorate_box(table[i], look, track_width);
        }
        apply_block_spacing(table, style);
        if (table.size() == 1) {
            body.append(std::move(table.front()));
        } else {
            const int size = std::max(6, base - 1);
            body.append_table(std::move(table),
                              size,
                              page.available_height,
                              continuation(block, track_width, size, doc.fonts));
        }
        body.float_group(group_start, style.floating, page.available_height);
        return end;
    }
    if (block.role == Role::table_head && !block.component.command.empty()) {
        const auto end = append_grid(body, doc, page, block, index, track_width);
        body.float_group(group_start, block.appearance.floating, page.available_height);
        return end;
    }
    if (block.component.panel_count) {
        const size_t panel_start = body.size();
        auto rows = panel_rows(doc,
                               index,
                               track_width,
                               page.profile.size,
                               page.available_height,
                               page.profile.target,
                               block,
                               0);
        for (auto& row : rows) {
            body.append(std::move(row));
        }
        if (deferred_panel_caption < doc.blocks.size()) {
            Block caption_scratch{};
            const Block& caption_block = resolve_style(
                doc.blocks[deferred_panel_caption], page.profile.target, caption_scratch);
            auto caption_rows = block_boxes(caption_block,
                                            track_width,
                                            page.profile.size,
                                            page.available_height,
                                            true,
                                            doc.fonts);
            if (!caption_rows.empty() && !caption_block.component.anchor.empty()) {
                auto& first = caption_rows.front();
                auto& item = first.children.empty() ? first.line : first.children.front();
                item.anchor = caption_block.component.anchor;
            }
            // The heading is now below its panels. Its implicit keep
            // applies to the panels, not the next paragraph.
            if (!caption_rows.empty()) {
                caption_rows.back().avoid_after = caption_block.appearance.breaks.after == 1;
            }
            for (auto& row : caption_rows) {
                body.append(std::move(row));
            }
            deferred_panel_caption = doc.blocks.size();
        }
        body.float_group(panel_start, block.appearance.floating, page.available_height);
        return index + block.component.panel_count;
    }
    return index;
}
} // namespace typiset::flow
