#include "measurements.hpp"
#include "block_layout.hpp"
#include "grid.hpp"
#include "paragraph.hpp"
#include "page_decoration.hpp"
#include "style_properties.hpp"
#include "article_layout.hpp"
#include <map>
#include "boxes.hpp"
#include "pagination.hpp"
#include <ranges>
#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <typiset/typiset.hpp>

namespace typiset {
using namespace flow;

namespace {
void apply_geometry(Profile& profile, const std::string& text) {
    int uniform = -1;
    int top_m = -1;
    int right_m = -1;
    int bottom_m = -1;
    int left_m = -1;
    int cols = 0;
    int size = 0;
    int page_w = -1;
    int page_h = -1;
    std::istringstream spec(text);
    std::string tag;
    spec >> tag >> uniform >> top_m >> right_m >> bottom_m >> left_m >> cols >> size >> page_w >>
        page_h;
    if (uniform >= 0) {
        profile.margin = uniform;
        profile.left = profile.right = profile.bottom = -1;
    }
    if (top_m >= 0) {
        profile.margin = top_m;
    }
    if (right_m >= 0) {
        profile.right = right_m;
    }
    if (bottom_m >= 0) {
        profile.bottom = bottom_m;
    }
    if (left_m >= 0) {
        profile.left = left_m;
    }
    if (cols >= 1 && cols <= 4) {
        profile.columns = cols;
    }
    if (size >= 6 && size <= 48) {
        profile.size = size;
    }
    if (page_w >= 120 && page_h >= 120 && page_w <= 20000 && page_h <= 20000) {
        profile.target = {page_w, page_h};
        profile.media = {};
    }
}

} // namespace

static void attach_footnotes(std::vector<Box>& rows,
                             std::map<std::string, const Block*>& notes,
                             const Document& doc,
                             const PageGeometry& page,
                             int width);

// A byline owns the affiliations up to the next author. Keep each group
// intact, using another column only when both groups have room.
static size_t author_row(const Document& doc,
                         size_t first,
                         const PageGeometry& page,
                         Layout& result,
                         int& top,
                         int& after,
                         flow::PageFooter& footer,
                         std::map<std::string, const Block*>& notes) {
    const auto& blocks = doc.blocks;
    const int gap = page.column_gap;
    const int count =
        std::max(1,
                 std::min(page.profile.columns,
                          (page.content_width + gap) / (18 * page.profile.size + gap)));
    size_t end = first;
    std::vector<size_t> starts;
    while (end < blocks.size() && blocks[end].role == Role::author &&
           starts.size() < static_cast<size_t>(count)) {
        starts.push_back(end++);
        while (end < blocks.size() && blocks[end].role == Role::affiliation) {
            ++end;
        }
    }
    if (end == first + 1) {
        return first;
    }
    const int columns = static_cast<int>(starts.size());
    const int width = (page.content_width + gap) / columns - gap;
    starts.push_back(end);
    Box group{};
    for (int col = 0; col < columns; ++col) {
        int y = 0;
        int previous = 0;
        for (size_t i = starts[col]; i < starts[col + 1]; ++i) {
            Block scratch{};
            const auto& block = resolve_style(blocks[i], page.profile.target, scratch);
            // A grouped byline cannot express an internal forced boundary.
            if (block.appearance.breakBefore || block.appearance.breakAfter >= 2 ||
                block.appearance.groupBefore || block.appearance.groupAfter >= 2) {
                return first;
            }
            auto rows = block_boxes(
                block, width, page.profile.size, page.available_height, true, doc.fonts);
            for (auto& row : rows) {
                if (y == 0) {
                    group.gap = std::max(group.gap, row.gap);
                } else {
                    y += std::max(previous, row.gap);
                }
                if (y + row.height > page.available_height) {
                    return first;
                }
                row.place(group.children, col * (width + gap), y);
                y += row.height;
                previous = row.after;
            }
        }
        group.height = std::max(group.height, y);
        group.after = std::max(group.after, previous);
    }
    std::vector<Box> rows;
    rows.push_back(std::move(group));
    attach_footnotes(rows, notes, doc, page, page.content_width);
    place_front_matter(rows, page, result, top, after, footer);
    return end;
}

// Measure only the first use of each note, at its actual column width.
static void attach_footnotes(std::vector<Box>& rows,
                             std::map<std::string, const Block*>& notes,
                             const Document& doc,
                             const PageGeometry& page,
                             int width) {
    if (notes.empty()) {
        return;
    }
    std::vector<Box> expanded;
    size_t copied = 0;
    for (size_t index = 0; index < rows.size(); ++index) {
        auto& row = rows[index];
        std::vector<Box> continuation;
        std::vector<LinkArea> areas = row.line.links;
        for (const auto& child : row.children) {
            areas.insert(areas.end(), child.links.begin(), child.links.end());
        }
        for (const auto& area : areas) {
            auto found = notes.find(area.target);
            if (found == notes.end()) {
                continue;
            }
            Block note = *found->second;
            notes.erase(found);
            note.appearance = note.appearance.resolved(page.profile.target);
            const auto size =
                note.appearance.size ? note.appearance.size : std::max(6, page.profile.size - 2);
            note.appearance.size = size;
            note.appearance.balance = 0;
            add_return_link(note);
            auto lines = wrap(note, width, size, doc.fonts);
            if (lines.empty()) {
                throw std::runtime_error("empty footnote");
            }
            lines.front().line.anchor = area.target;
            // Keep short notes atomic. For longer notes, expose measured line
            // boundaries to the same fitter that accounts for floats and keeps.
            int64_t total = size;
            for (const auto& line : lines) {
                total += line.height;
            }
            // After a split, later notes on the same callout line must follow
            // every continuation, including their opening lines. A queued
            // opening already reserves its separator gap in noteHeight.
            const bool queued =
                !continuation.empty() ||
                (row.noteHeight && total + row.noteHeight + row.height > page.available_height);
            const int occupied = queued ? 0 : row.noteHeight + row.height;
            const bool split =
                total > page.available_height / 3 || total + occupied > page.available_height;
            if (queued) {
                continuation.emplace_back();
            }
            auto& opening = queued ? continuation.back() : row;
            opening.noteHeight += size;
            const size_t count = split ? 1 : lines.size();
            for (size_t i = 0; i < count; ++i) {
                const auto& part = lines[i];
                if (opening.noteHeight + part.height + opening.height > page.available_height) {
                    throw flow::FrameFitError(
                        "footnote opening and reference exceed column height");
                }
                part.place(opening.notes, 0, opening.noteHeight);
                opening.noteHeight += part.height;
            }
            if (split && lines.size() > 2 && queued) {
                opening.avoidAfter = true;
            }
            for (size_t i = count; i < lines.size(); ++i) {
                const auto& part = lines[i];
                if (size + part.height > page.available_height) {
                    throw std::runtime_error("footnote line exceeds column height");
                }
                Box fragment{};
                fragment.continuationGap = size;
                fragment.noteHeight = part.height;
                fragment.avoidAfter = i + 2 == lines.size() && lines.size() > 3;
                part.place(fragment.notes, 0, 0);
                continuation.push_back(std::move(fragment));
            }
        }
        if (!continuation.empty()) {
            continuation.back().after = row.after;
            row.after = 0;
            continuation.back().avoidAfter = row.avoidAfter;
            row.avoidAfter = continuation.front().continuationGap && continuation.size() > 1;
            while (copied <= index) {
                expanded.push_back(std::move(rows[copied++]));
            }
            for (auto& part : continuation) {
                expanded.push_back(std::move(part));
            }
        }
    }
    if (copied) {
        while (copied < rows.size()) {
            expanded.push_back(std::move(rows[copied++]));
        }
        rows = std::move(expanded);
    }
}

// A row number only has meaning at the width where it was measured.
static void
resume_paragraph(Block& block, size_t byte, std::map<std::string, const Block*>& notes) {
    const auto prefix = std::string_view(block.text).substr(0, byte);
    const auto formulas = std::ranges::count(prefix, char(1));
    block.formulas.erase(block.formulas.begin(), block.formulas.begin() + formulas);
    for (const auto& link : block.links) {
        if (size_t(link.start) < byte) {
            notes.erase(link.target);
        }
    }
    auto trim = [cut = static_cast<int>(byte)](auto& spans) {
        std::erase_if(spans, [cut](const auto& span) { return span.end <= cut; });
        for (auto& span : spans) {
            span.start = std::max(0, span.start - cut);
            span.end -= cut;
        }
    };
    trim(block.links);
    trim(block.appearance.spans);
    block.text.erase(0, byte);
    block.component.anchor.clear();
    block.appearance.firstIndent = std::max(0, block.appearance.hangingIndent);
}

Layout flow::article_base(const Document& doc, Profile profile) {
    Layout result{profile.target, {{}}, doc.fonts};
    result.media = profile.media;
    if (doc.article) {
        auto& paper = result.paper;
        for (const auto& block : doc.blocks) {
            if (block.level == 1) {
                paper.title = block.text;
            } else if (block.role == Role::author) {
                paper.authors.push_back(block.text);
            } else if (block.role == Role::abstract || block.role == Role::keywords) {
                auto& field = block.role == Role::abstract ? paper.summary : paper.keywords;
                auto value = std::string_view(block.text);
                for (auto prefix : {"Abstract.  ",
                                    "Abstract  ",
                                    "Abstract—",
                                    "Keywords: ",
                                    "Keywords  ",
                                    "Index Terms—",
                                    "\xe6\x91\x98\xe8\xa6\x81\xef\xbc\x9a",
                                    "\xe5\x85\xb3\xe9\x94\xae\xe8\xaf\x8d\xef\xbc\x9a"}) {
                    if (value.starts_with(prefix)) {
                        value.remove_prefix(std::string_view(prefix).size());
                        break;
                    }
                }
                if (!field.empty()) {
                    field += "; ";
                }
                field += value;
            }
        }
    }
    return result;
}

Layout flow::compose_article(const Document& doc,
                             Profile profile,
                             Measurements* cache,
                             PreparedBody* prepared,
                             flow::Rect measure) {
    // A paper has one title. Its resolved settings govern the entire page sequence.
    const auto title = doc.article && !doc.blocks.empty()
                           ? doc.blocks.front().appearance.resolved(profile.target)
                           : Appearance{};

    auto page =
        prepared ? PageGeometry(profile, measure)
                 : PageGeometry(profile, title.columnGap < 0 ? profile.columnGap : title.columnGap);
    Layout result = prepared ? Layout{} : article_base(doc, profile);
    if (prepared) {
        result.pages.emplace_back();
    }
    const Target origin = profile.target;

    std::vector<Profile> page_profiles{profile};
    std::vector<Profile> saved_profiles;
    auto sync_pages = [&] {
        while (page_profiles.size() < result.pages.size()) {
            page_profiles.push_back(profile);
        }
    };
    int top = profile.margin;
    int after = 0;
    int body_gap = profile.size;
    flow::VBox body;
    auto wide_profile = profile;
    wide_profile.columns = 1;
    auto wide = prepared ? page : PageGeometry(wide_profile, 0);
    bool spanning = false;
    // Spanning transitions can reuse the gap above an existing footer.
    flow::PageFooter footer{page.bottom, {}};
    // Close and balance the preceding columns before changing the available
    // width. Consecutive spanning captions and figures stay in the same flow.
    auto flush = [&] {
        if (!body.size()) {
            return;
        }
        const auto& geometry = spanning ? wide : page;
        body.resolve_groups(geometry.available_height);
        if (body.page_start(0) && !result.pages.back().empty()) {
            footer = {page.bottom, {}};
            result.pages.emplace_back();
            top = profile.margin;
            body_gap = after = 0;
        }
        int gap = std::max(body_gap, after);
        if (top == profile.margin && body.fit(0, geometry.available_height - gap, false) == 0) {
            gap = 0;
        }
        top = paginate(
            body, geometry, result, top + gap, footer, cache ? &cache->pagination() : nullptr);
        sync_pages();
        body = flow::VBox{};
        after = 0;
        body_gap = profile.size;
    };
    std::map<std::string, const Block*> notes;
    if (prepared) {
        notes = std::move(prepared->notes);
    } else {
        for (const auto& b : doc.blocks) {
            if (b.role == Role::footnote) {
                notes.emplace(b.component.anchor, &b);
            }
        }
    }
    size_t caption = 0;
    std::string_view caption_command;
    size_t deferred_panel_caption = doc.blocks.size();
    int previous_break = 0;
    const auto limit = prepared ? prepared->limit : doc.blocks.size();
    for (size_t index = prepared ? prepared->first : 0; index < limit; ++index) {
        Block scratch{};
        Block listed = resolve_style(doc.blocks[index], profile.target, scratch);
        if (listed.text.starts_with("[margin]") &&
            engine::extra(listed.appearance, engine::Extra::no_margin_par, 0)) {
            continue;
        }
        if (listed.text.starts_with("[margin]")) {
            listed.text.erase(0, 8);
            while (!listed.text.empty() && listed.text.front() == ' ') {
                listed.text.erase(listed.text.begin());
            }
            if (listed.text.empty()) {
                listed.text = "note";
            }
            listed.component.anchor = "marginpar";
            listed.appearance.size = 7;
        }
        if (prepared && (listed.component.command == "geometry" ||
                         listed.component.command == "restoregeometry")) {
            continue;
        }
        if (prepared && prepared->resume_byte && index == prepared->resume_block) {
            resume_paragraph(listed, prepared->resume_byte, notes);
        }
        const Block& block = listed;
        if (block.role == Role::footnote) {
            continue;
        }
        if (block.component.command == "geometry" || block.component.command == "restoregeometry") {
            flush();
            if (block.component.command == "geometry") {
                saved_profiles.push_back(profile);
                apply_geometry(profile, block.text);
            } else if (!saved_profiles.empty()) {
                profile = saved_profiles.back();
                saved_profiles.pop_back();
            }
            page = PageGeometry(profile, title.columnGap < 0 ? profile.columnGap : title.columnGap);
            wide_profile = profile;
            wide_profile.columns = 1;
            wide = PageGeometry(wide_profile, 0);
            if (!result.pages.back().empty()) {
                result.pages.emplace_back();
            }
            sync_pages();
            if (result.pages.back().empty()) {
                page_profiles.back() = profile;
            }
            top = profile.margin;
            continue;
        }
        if (prepared) {
            prepared->starts[body.size()] = index;
        }
        // Carry forced breaks to the next visible block. A trailing request
        // creates no page, and a page request subsumes a column request.
        // At a shared boundary, page outranks column, then avoid and auto.
        const auto& style = block.appearance;
        const int boundary = std::max({previous_break, style.breakBefore, style.groupBefore});
        const int after_policy = std::max(style.breakAfter, style.groupAfter);
        previous_break = std::max(0, after_policy - 1);
        if (!prepared && block.role == Role::author && !body.size() && !boundary &&
            !previous_break) {
            const auto end = author_row(doc, index, page, result, top, after, footer, notes);
            if (end != index) {
                index = end - 1;
                continue;
            }
        }
        bool front =
            block.level == 1 || (block.role > Role::normal && block.role < Role::reference);
        if (block.role == Role::abstract || block.role == Role::keywords) {
            if (block.appearance.columnSpan == 1) {
                front = false;
            }
            // Never reorder a full-width keyword line ahead of an in-column abstract.
            if (body.size()) {
                front = false;
            }
        }
        if (prepared) {
            front = false;
        }
        bool full_width = !front && profile.columns > 1 && block.appearance.columnSpan == 2;
        // A heading immediately introducing a wide object belongs with it.
        // Measure it at that width before balancing the preceding columns.
        if (!front && profile.columns > 1 && !block.appearance.columnSpan &&
            (block.level || block.component.style == NodeStyle::heading) &&
            index + 1 < doc.blocks.size()) {
            const auto& next = doc.blocks[index + 1].appearance;
            full_width = (next.rules.empty() ? next.columnSpan
                                             : next.resolved(profile.target).columnSpan) == 2;
        }
        if (full_width != spanning) {
            flush();
            spanning = full_width;
        }
        if (!front) {
            body.request_break(boundary);
        } else if (boundary && !result.pages.back().empty()) {
            result.pages.emplace_back();
            top = profile.margin;
            after = 0;
        }
        if (block.component.style == NodeStyle::heading && index + 1 < limit &&
            doc.blocks[index + 1].component.panelCount &&
            block.component.command == doc.blocks[index + 1].component.command) {
            deferred_panel_caption = index;
            caption = body.size();
            caption_command = block.component.command;
            continue;
        }
        const size_t group_start = !caption_command.empty() &&
                                           caption_command == block.component.command &&
                                           caption < body.size()
                                       ? caption
                                       : body.size();
        caption_command = {};
        if (block.component.style == NodeStyle::heading) {
            caption = body.size();
            caption_command = doc.blocks[index].component.command;
        }
        // Composite renderers consume several source blocks at once. The
        // environment boundary lives on the last one, even after packing.
        auto finish_group = [&](size_t last) {
            Block tail_scratch{};
            const auto& tail =
                resolve_style(doc.blocks[last], profile.target, tail_scratch).appearance;
            const int policy = std::max({after_policy, tail.breakAfter, tail.groupAfter});
            previous_break = std::max(0, policy - 1);
            body.group_breaks(group_start, style.groupKeep != 0, tail.groupKeep == 2, policy == 1);
            index = last;
        };
        const int track_width = spanning ? page.content_width : page.column_width;
        if (block.component.style == NodeStyle::aligned) {
            auto end = index + 1;
            while (end < doc.blocks.size() &&
                   doc.blocks[end].component.style == NodeStyle::aligned &&
                   !doc.blocks[end].component.indent) {
                ++end;
            }
            aligned_boxes(body, doc.blocks, index, end, track_width, page.profile.size);
            {
                Block tail_scratch{};
                const auto& tail =
                    resolve_style(doc.blocks[end - 1], profile.target, tail_scratch).appearance;
                const int policy = std::max({after_policy, tail.breakAfter, tail.groupAfter});
                previous_break = std::max(0, policy - 1);
                body.group_breaks(group_start, true, tail.groupKeep == 2, policy == 1);
                index = end - 1;
            }
            continue;
        }
        if (block.role == Role::tableHead && block.component.command.empty()) {
            const int base = style.size ? style.size + 1 : page.profile.size;
            const int left = left_inset(style, track_width);
            const int inner = content_width(style, track_width);
            std::vector<Box> table;
            table.push_back(grid_row(
                block, inner, base, false, doc.fonts, block.component.grid, &block.appearance));
            size_t end = index + 1;
            while (end < doc.blocks.size() && doc.blocks[end].role == Role::tableRow &&
                   doc.blocks[end].component.command.empty()) {
                Block row_scratch{};
                const auto& row_block =
                    resolve_style(doc.blocks[end++], profile.target, row_scratch);
                const int row_base =
                    row_block.appearance.size ? row_block.appearance.size + 1 : page.profile.size;
                table.push_back(grid_row(row_block,
                                         inner,
                                         row_base,
                                         false,
                                         doc.fonts,
                                         block.component.grid,
                                         &row_block.appearance));
            }
            for (size_t i = 0; i < table.size(); ++i) {
                Block row_scratch{};
                const auto& row_block =
                    resolve_style(doc.blocks[index + i], profile.target, row_scratch);
                Appearance look = row_block.appearance;
                if (i > 0) {
                    if (look.tableRowPadding < 0) {
                        look.tableRowPadding = style.tableRowPadding;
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
                    if (!look.letterSpacing) {
                        look.letterSpacing = style.letterSpacing;
                    }
                }
                shift_box(table[i], left);
                decorate_box(table[i], look, track_width);
            }
            apply_block_spacing(table, style);
            if (table.size() == 1) {
                body.append(std::move(table.front()));
            } else {
                body.append_table(std::move(table), std::max(6, base - 1), page.available_height);
            }
            body.float_group(group_start, style.floating, page.available_height);
            finish_group(end - 1);
            continue;
        }
        if (block.role == Role::tableHead && !block.component.command.empty()) {
            size_t end = index + 1;
            while (end < doc.blocks.size() && doc.blocks[end].role == Role::tableRow &&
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
            std::vector<Box> caption;
            if (!block.component.continuation().empty()) {
                Block label{};
                label.text = block.component.continuation();
                label.component.style = NodeStyle::emphasis;
                caption = wrap(label, track_width, caption_size, doc.fonts);
            }
            body.append_table(std::move(table), caption_size, page.available_height, caption);
            body.float_group(group_start, block.appearance.floating, page.available_height);
            finish_group(end - 1);
            continue;
        }
        if (block.component.panelCount) {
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
                    doc.blocks[deferred_panel_caption], profile.target, caption_scratch);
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
                for (auto& row : caption_rows) {
                    body.append(std::move(row));
                }
                deferred_panel_caption = doc.blocks.size();
            }
            body.float_group(panel_start, block.appearance.floating, page.available_height);
            finish_group(index + block.component.panelCount - 1);
            continue;
        }
        auto measure = [&] {
            const bool memoize = cache && cache->enabled() && is_paragraph(block);
            if (memoize) {
                if (const auto* hit = cache->lookup(index)) {
                    return *hit;
                }
            }
            const int note_width = engine::extra(block.appearance, engine::Extra::margin_par, 0);
            const int box_width =
                block.component.anchor == "marginpar" && note_width > 0
                    ? std::min(front ? page.content_width : track_width, note_width)
                    : (front ? page.content_width : track_width);
            const int box_size = block.component.anchor == "marginpar" ? 7 : page.profile.size;
            auto rows = block_boxes(block,
                                    box_width,
                                    box_size,
                                    page.available_height,
                                    index + 1 == doc.blocks.size() ||
                                        doc.blocks[index + 1].role != Role::tableRow,
                                    doc.fonts);
            if (memoize) {
                cache->remember(index, rows);
            }
            return rows;
        };
        auto rows = measure();
        if (is_paragraph(block) || block.role == Role::author) {
            if (title.lineNumbers && is_paragraph(block) &&
                (block.formulas.empty() || !block.formulas.front().display)) {
                for (auto& row : rows) {
                    auto& line = row.children.empty() ? row.line : row.children.front();
                    line.numberedBodyLine = true;
                }
            }
            attach_footnotes(rows, notes, doc, page, track_width);
        }
        if (doc.article && block.level >= 2 && !rows.empty()) {
            auto& first = rows.front();
            auto& line = first.children.empty() ? first.line : first.children.front();
            line.headingLevel = block.level - 1;
            line.headingText = block.text;
            line.headingSource = index;
        }
        if (!block.component.anchor.empty()) {
            if (rows.empty()) {
                throw std::runtime_error("empty anchor destination");
            }
            auto& first = rows.front();
            auto& item = first.children.empty() ? first.line : first.children.front();
            item.anchor = block.component.anchor;
        }
        if (!front) {
            if (!rows.empty()) {
                const bool keep_inside =
                    block.appearance.breakInside &&
                    (!is_paragraph(block) || flow::fits_fresh_column(rows, page.available_height));
                if (keep_inside) {
                    for (size_t r = 1; r < rows.size(); ++r) {
                        rows[r - 1].avoidAfter = true;
                    }
                }
                if (after_policy == 1) {
                    rows.back().avoidAfter = true;
                }
            }
            if (!body.size() && !rows.empty() && block.appearance.marginTop >= 0) {
                body_gap = block.appearance.marginTop;
            }
            for (auto& row : rows) {
                body.append(std::move(row));
            }
            if (block.role == Role::figure || block.component.style == NodeStyle::drawing) {
                body.float_group(group_start, block.appearance.floating, page.available_height);
            }
            if (style.groupKeep) {
                body.group_breaks(group_start, true, style.groupKeep == 2, false);
            }
            continue;
        }
        place_front_matter(rows, page, result, top, after, footer);
    }
    if (!prepared) {
        flush();
    }
    if (!prepared && !notes.empty()) {
        throw std::runtime_error("unplaced footnote");
    }
    if (prepared) {
        body.resolve_groups(page.available_height);
        prepared->boxes = std::move(body);
        return result;
    }
    sync_pages();
    finish_article(result, doc, page, title, origin, page_profiles);
    return result;
}

Layout typeset(const Document& doc, Profile profile) {
    return compose_article(doc, profile, nullptr);
}

} // namespace typiset
