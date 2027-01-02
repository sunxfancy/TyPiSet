#include <typiset/error.hpp>
#include "page_units.hpp"
#include "measurements.hpp"
#include "block_layout.hpp"
#include "paragraph_tail.hpp"
#include "footnote_calls.hpp"
#include "paragraph.hpp"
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
    if (page_units::valid_dimension(page_w) && page_units::valid_dimension(page_h)) {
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
    // The byline grid is independent of the number of body columns.
    const auto byline = blocks[first].appearance.resolved(page.profile.target);
    const int requested =
        engine::extra(byline, engine::Extra::author_columns, page.profile.columns);
    const int measure =
        engine::extra(byline, engine::Extra::author_min_width, 18 * page.profile.size);
    const int count = std::clamp((page.content_width + gap) / (measure + gap), 1, requested);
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
            if (block.appearance.breaks.before || block.appearance.breaks.after >= 2 ||
                block.appearance.group.before || block.appearance.group.after >= 2) {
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
            note.appearance.paragraph.balance = 0;
            add_return_link(note);
            auto lines = wrap(note, width, size, doc.fonts);
            if (lines.empty()) {
                throw Error(ErrorCode::layout, "empty footnote");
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
                (row.note_height && total + row.note_height + row.height > page.available_height);
            const int occupied = queued ? 0 : row.note_height + row.height;
            const bool split =
                total > page.available_height / 3 || total + occupied > page.available_height;
            if (queued) {
                continuation.emplace_back();
            }
            auto& opening = queued ? continuation.back() : row;
            opening.note_height += size;
            const size_t count = split ? 1 : lines.size();
            for (size_t i = 0; i < count; ++i) {
                const auto& part = lines[i];
                if (opening.note_height + part.height + opening.height > page.available_height) {
                    throw flow::FrameFitError(
                        "footnote opening and reference exceed column height");
                }
                part.place(opening.notes, 0, opening.note_height);
                opening.note_height += part.height;
            }
            if (split && lines.size() > 2 && queued) {
                opening.avoid_after = true;
            }
            for (size_t i = count; i < lines.size(); ++i) {
                const auto& part = lines[i];
                if (size + part.height > page.available_height) {
                    throw Error(ErrorCode::layout, "footnote line exceeds column height");
                }
                Box fragment{};
                fragment.continuation_gap = size;
                fragment.note_height = part.height;
                fragment.avoid_after = i + 2 == lines.size() && lines.size() > 3;
                part.place(fragment.notes, 0, 0);
                continuation.push_back(std::move(fragment));
            }
        }
        if (!continuation.empty()) {
            continuation.back().after = row.after;
            row.after = 0;
            continuation.back().avoid_after = row.avoid_after;
            row.avoid_after = continuation.front().continuation_gap && continuation.size() > 1;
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
    block.appearance.paragraph.first_indent =
        std::max(0, block.appearance.paragraph.hanging_indent);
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

static std::vector<Box> measure_block(const Document& doc,
                                      size_t index,
                                      const Block& block,
                                      const PageGeometry& page,
                                      int width,
                                      Measurements* cache,
                                      bool caption_notes,
                                      std::map<std::string, const Block*>& notes) {
    const bool memoize = cache && cache->enabled() && is_paragraph(block);
    const int note_width = engine::extra(block.appearance, engine::Extra::margin_par, 0);
    const int box_width = block.component.anchor == "marginpar" && note_width > 0
                              ? std::min(width, note_width)
                              : (width);
    const int box_size = block.component.anchor == "marginpar" ? 7 : page.profile.size;
    const bool last =
        index + 1 == doc.blocks.size() || doc.blocks[index + 1].role != Role::table_row;
    MeasureContext context{page.profile.target, box_width, box_size, page.available_height, last};
    if (memoize) {
        if (const auto* hit = cache->lookup(index, context)) {
            return *hit;
        }
    }
    // Reserve the caption's notes before scaling the image. As with body
    // text, only the first callout owns the note and any continuation.
    std::vector<Box> note_rows;
    if (caption_notes) {
        note_rows.emplace_back();
        for (const auto& link : block.links) {
            note_rows.front().line.links.push_back({0, 0, link.target});
        }
        attach_footnotes(note_rows, notes, doc, page, box_width);
    }
    const int reserved = caption_notes ? note_rows.front().note_height : 0;
    auto rows =
        block_boxes(block, box_width, box_size, page.available_height - reserved, last, doc.fonts);
    if (caption_notes) {
        auto& figure = rows.front();
        figure.note_height = reserved;
        figure.notes = std::move(note_rows.front().notes);
        if (note_rows.size() > 1) {
            note_rows.back().after = std::exchange(figure.after, 0);
            figure.avoid_after = note_rows.front().avoid_after;
            std::move(note_rows.begin() + 1, note_rows.end(), std::back_inserter(rows));
        }
    }
    if (memoize) {
        cache->remember(index, context, rows);
    }
    return rows;
}

namespace {
struct PageFlow {
    Layout& result;
    PageGeometry& page;
    Profile& profile;
    PaginationMemo* memo;
    const Appearance& title;
    std::deque<WideFloat> pending;
    std::vector<Profile> page_profiles;
    std::vector<Profile> saved_profiles;
    int top;
    int after = 0;
    int body_gap;
    VBox body;
    PageGeometry wide;
    bool spanning = false;
    PageFooter footer;

    PageFlow(Layout& layout,
             PageGeometry& geometry,
             Profile& active,
             bool preparing,
             PaginationMemo* plans,
             const Appearance& settings)
        : result(layout), page(geometry), profile(active), memo(plans), title(settings),
          page_profiles{active}, top(active.margin), body_gap(active.size), wide(geometry),
          footer{geometry.bottom, {}} {
        if (!preparing) {
            auto single = active;
            single.columns = 1;
            wide = PageGeometry(single, 0);
        }
    }

    void sync_pages() {
        while (page_profiles.size() < result.pages.size()) {
            page_profiles.push_back(profile);
        }
    }

    // Balance the current columns before switching the available width.
    void flush() {
        if (!body.size()) {
            return;
        }
        const auto& geometry = spanning ? wide : page;
        const int alignment = engine::extra(title, engine::Extra::justify_columns, -1);
        body.justify_columns = alignment == 1;
        body.align_top = alignment == 0;
        body.sequential_columns = engine::extra(title, engine::Extra::sequential_columns, 0);
        body.top_float_limit = engine::extra(title, engine::Extra::top_float_limit, 0);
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
        top = paginate(body, geometry, result, top + gap, footer, memo, pending);
        sync_pages();
        body = flow::VBox{};
        after = 0;
        body_gap = profile.size;
    }

    void change_geometry(const Block& block, int gap) {
        flush();
        if (block.component.command == "geometry") {
            saved_profiles.push_back(profile);
            apply_geometry(profile, block.text);
        } else if (!saved_profiles.empty()) {
            profile = saved_profiles.back();
            saved_profiles.pop_back();
        }
        page = PageGeometry(profile, gap < 0 ? profile.column_gap : gap);
        auto wide_profile = profile;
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
    }

    void set_span(bool full_width) {
        if (full_width != spanning) {
            flush();
            spanning = full_width;
        }
    }

    int width() const {
        return spanning ? page.content_width : page.column_width;
    }

    void append(const Block& block, std::vector<Box>& rows, size_t group_start, int after_policy) {
        const auto& style = block.appearance;
        if (!rows.empty()) {
            if (is_paragraph(block)) {
                auto& first = rows.front();
                first.paragraph_start = true;
                first.bounded_before =
                    engine::extra(style, engine::Extra::min_margin_top, -1) >= 0 ||
                    engine::extra(style, engine::Extra::max_margin_top, -1) >= 0;
                rows.back().bounded_after =
                    engine::extra(style, engine::Extra::min_margin_bottom, -1) >= 0 ||
                    engine::extra(style, engine::Extra::max_margin_bottom, -1) >= 0;
                auto bounds = [&](int natural, int pad, engine::Extra low, engine::Extra high) {
                    pad = std::min(pad, natural);
                    const int margin = natural - pad;
                    int upper = engine::extra(style, high, 2 * margin);
                    int lower = engine::extra(style, low, std::min(margin, upper));
                    return std::pair{pad + lower, pad + std::max(lower, upper)};
                };
                const auto [low, high] = bounds(first.gap,
                                                std::max(0, style.padding.top),
                                                engine::Extra::min_margin_top,
                                                engine::Extra::max_margin_top);
                first.preferred_gap = std::clamp(first.gap, low, high);
                first.gap = low;
                first.gap_max = high;
                auto& last = rows.back();
                const auto [after_min, after_max] = bounds(last.after,
                                                           std::max(0, style.padding.bottom),
                                                           engine::Extra::min_margin_bottom,
                                                           engine::Extra::max_margin_bottom);
                last.after_min = after_min;
                last.after_max = after_max;
                last.after = std::clamp(last.after, after_min, after_max);
            }
            const bool keep_inside =
                block.appearance.breaks.inside &&
                (!is_paragraph(block) || flow::fits_fresh_column(rows, page.available_height));
            if (keep_inside) {
                for (size_t r = 1; r < rows.size(); ++r) {
                    rows[r - 1].avoid_after = true;
                }
            }
            if (after_policy == 1) {
                rows.back().avoid_after = true;
            }
        }
        if (!body.size() && !rows.empty() && block.appearance.paragraph.margin_top >= 0) {
            body_gap = block.appearance.paragraph.margin_top;
        }
        for (auto& row : rows) {
            body.append(std::move(row));
        }
        if (block.role == Role::figure || block.component.style == NodeStyle::drawing) {
            body.float_group(group_start, block.appearance.floating, page.available_height);
        }
        if (style.group.keep) {
            body.group_breaks(group_start, true, style.group.keep == 2, false);
        }
    }
};
} // namespace

static Layout compose_impl(const Document& doc,
                           Profile profile,
                           Measurements* cache,
                           PreparedBody* prepared,
                           flow::Rect measure) {
    // A paper has one title. Its resolved settings govern the entire page sequence.
    const auto title = doc.article && !doc.blocks.empty()
                           ? doc.blocks.front().appearance.resolved(profile.target)
                           : Appearance{};

    auto page =
        prepared
            ? PageGeometry(profile, measure)
            : PageGeometry(profile, title.column_gap < 0 ? profile.column_gap : title.column_gap);
    Layout result = prepared ? Layout{} : article_base(doc, profile);
    if (prepared) {
        result.pages.emplace_back();
    }
    const Target origin = profile.target;

    PageFlow pages{
        result, page, profile, prepared != nullptr, cache ? &cache->pagination() : nullptr, title};
    auto& body = pages.body;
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
        // Running heads are painted after pagination. Entering the body here
        // would close the front matter before the author grid.
        if (listed.component.anchor == "run:left" || listed.component.anchor == "run:right") {
            continue;
        }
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
            pages.change_geometry(block, title.column_gap);
            continue;
        }
        if (prepared) {
            prepared->starts[body.size()] = index;
        }
        // Carry forced breaks to the next visible block. A trailing request
        // creates no page, and a page request subsumes a column request.
        // At a shared boundary, page outranks column, then avoid and auto.
        const auto& style = block.appearance;
        const int boundary = std::max({previous_break, style.breaks.before, style.group.before});
        const int after_policy = std::max(style.breaks.after, style.group.after);
        previous_break = std::max(0, after_policy - 1);
        if (!prepared && block.role == Role::author && !body.size() && !boundary &&
            !previous_break) {
            const auto end =
                author_row(doc, index, page, result, pages.top, pages.after, pages.footer, notes);
            if (end != index) {
                index = end - 1;
                continue;
            }
        }
        bool front =
            block.level == 1 || (block.role > Role::normal && block.role < Role::reference);
        if (block.role == Role::abstract || block.role == Role::keywords) {
            if (block.appearance.column_span == 1) {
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
        bool full_width = !front && profile.columns > 1 && block.appearance.column_span == 2;
        // A heading immediately introducing a wide object belongs with it.
        // Measure it at that width before balancing the preceding columns.
        if (!front && profile.columns > 1 && !block.appearance.column_span &&
            (block.level || block.component.style == NodeStyle::heading) &&
            index + 1 < doc.blocks.size()) {
            const auto& next = doc.blocks[index + 1].appearance;
            full_width = (next.rules.empty() ? next.column_span
                                             : next.resolved(profile.target).column_span) == 2;
        }
        const bool caption_notes = block.role == Role::figure && !block.component.panel_count &&
                                   std::ranges::any_of(block.links, [&](const auto& link) {
                                       return notes.contains(link.target);
                                   });
        if (full_width && !pages.spanning && !prepared && body.size() && !boundary &&
            !after_policy && style.floating == 1 && block.role == Role::figure &&
            !block.component.panel_count && !style.group.keep && caption_command.empty()) {
            auto rows = block_boxes(block,
                                    page.content_width,
                                    page.profile.size,
                                    page.available_height,
                                    true,
                                    doc.fonts);
            // A short caption note travels below its spanning float. Trial
            // layout must not consume notes needed by the split-flow fallback.
            bool ready = rows.size() == 1 && rows.front().height <= page.available_height &&
                         !rows.front().note_height;
            if (ready && caption_notes) {
                auto remaining = notes;
                std::vector<Box> trial(1);
                for (const auto& link : block.links) {
                    trial.front().line.links.push_back({0, 0, link.target});
                }
                attach_footnotes(trial, remaining, doc, page, page.content_width);
                auto& box = rows.front();
                ready = !box.children.empty() && trial.size() == 1 &&
                        box.height + trial.front().note_height <= page.available_height;
                if (ready) {
                    for (auto& line : trial.front().notes) {
                        line.y += box.height;
                        box.children.push_back(std::move(line));
                    }
                    box.height += trial.front().note_height;
                    notes = std::move(remaining);
                }
            }
            if (ready) {
                auto& box = rows.front();
                if (!block.component.anchor.empty()) {
                    auto& first = box.children.empty() ? box.line : box.children.front();
                    first.anchor = block.component.anchor;
                }
                pages.pending.push_back({body.size(), std::move(box)});
                continue;
            }
        }
        // Pack a spanning panel set with its bottom caption before switching
        // flows. A split set still needs the ordinary full-width fallback.
        if (full_width && !pages.spanning && !prepared && body.size() && !boundary &&
            !after_policy && !style.group.keep && caption_command.empty() &&
            block.component.style == NodeStyle::heading && index + 1 < limit &&
            doc.blocks[index + 1].component.panel_count &&
            block.component.command == doc.blocks[index + 1].component.command &&
            std::ranges::none_of(block.links, [&](const auto& link) {
                return notes.contains(link.target);
            })) {
            Block scratch{};
            const auto& panels = resolve_style(doc.blocks[index + 1], profile.target, scratch);
            const auto& look = panels.appearance;
            if (look.column_span == 2 && look.floating == 1 && !look.breaks.before &&
                !look.breaks.after && !look.group.after && !look.group.keep &&
                panels.component.panel_count <= limit - index - 1) {
                flow::VBox candidate;
                auto heading = index;
                const auto end = append_composite(
                    candidate, doc, panels, index + 1, page, page.content_width, 0, heading);
                if (candidate.size() == 1 && heading == doc.blocks.size()) {
                    pages.pending.push_back(
                        {body.size(), std::move(candidate).take_single_float()});
                    index = end - 1;
                    continue;
                }
            }
        }
        // A caption and a short spanning table can share the same top queue
        // as figures. Measure separately so a split table keeps its normal
        // continuation headers and the preceding columns remain untouched.
        if (full_width && !pages.spanning && !prepared && body.size() && !boundary &&
            !after_policy && !style.group.keep && style.floating == 1 &&
            block.component.style == NodeStyle::heading && index + 1 < limit &&
            doc.blocks[index + 1].role == Role::table_head && !block.component.command.empty() &&
            doc.blocks[index + 1].component.command == block.component.command) {
            Block head_scratch{};
            const auto& head = resolve_style(doc.blocks[index + 1], profile.target, head_scratch);
            const auto& look = head.appearance;
            if (look.column_span == 2 && look.floating == 1 && !look.breaks.before &&
                !look.breaks.after && !look.group.after && !look.group.keep) {
                flow::VBox candidate;
                auto rows = block_boxes(block,
                                        page.content_width,
                                        page.profile.size,
                                        page.available_height,
                                        false,
                                        doc.fonts);
                if (!rows.empty() && !block.component.anchor.empty()) {
                    auto& first = rows.front();
                    (first.children.empty() ? first.line : first.children.front()).anchor =
                        block.component.anchor;
                }
                for (auto& row : rows) {
                    candidate.append(std::move(row));
                }
                const auto end =
                    append_grid(candidate, doc, page, head, index + 1, page.content_width);
                const auto tail = doc.blocks[end - 1].appearance.resolved(profile.target);
                if (!tail.breaks.after && !tail.group.after && !tail.group.keep) {
                    candidate.float_group(0, 1, page.available_height);
                    if (candidate.size() == 1) {
                        pages.pending.push_back(
                            {body.size(), std::move(candidate).take_single_float()});
                        index = end - 1;
                        caption_command = {};
                        continue;
                    }
                }
            }
        }
        pages.set_span(full_width);
        if (!front) {
            body.request_break(boundary);
        } else if (boundary && !result.pages.back().empty()) {
            result.pages.emplace_back();
            pages.top = profile.margin;
            pages.after = 0;
        }
        if (block.component.style == NodeStyle::heading && index + 1 < limit &&
            doc.blocks[index + 1].component.panel_count &&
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
            const int policy = std::max({after_policy, tail.breaks.after, tail.group.after});
            previous_break = std::max(0, policy - 1);
            body.group_breaks(group_start,
                              block.component.style == NodeStyle::aligned || style.group.keep != 0,
                              tail.group.keep == 2,
                              policy == 1);
            index = last;
        };
        const int track_width = pages.width();
        const auto end = append_composite(
            body, doc, block, index, page, track_width, group_start, deferred_panel_caption);
        if (end != index) {
            finish_group(end - 1);
            continue;
        }
        auto rows = measure_block(doc,
                                  index,
                                  block,
                                  page,
                                  front ? page.content_width : track_width,
                                  cache,
                                  caption_notes,
                                  notes);
        // A cached measurement can move in the manuscript without changing geometry.
        for (auto& row : rows) {
            row.line.source_line = block.source_line;
            for (auto& child : row.children) {
                child.source_line = block.source_line;
            }
        }
        if (is_paragraph(block) || package_note_prose(block) || block.role == Role::author ||
            block.role == Role::abstract || (block.role == Role::normal && block.level >= 2)) {
            if (is_paragraph(block) &&
                (block.formulas.empty() || !block.formulas.front().display)) {
                for (auto& row : rows) {
                    auto& line = row.children.empty() ? row.line : row.children.front();
                    line.numbered_body_line = title.line_numbers != 0;
                    line.paragraph_row = true;
                    line.paragraph_start = &row == &rows.front();
                    line.paragraph_end = &row == &rows.back();
                }
            }
            attach_footnotes(rows, notes, doc, page, track_width);
        }
        if (!rows.empty() && doc.article) {
            const auto display = [](const Block& b) {
                return !b.formulas.empty() && b.formulas.front().display;
            };
            // A standalone section number or a short introduction to a
            // display needs a following row, just like a run-in heading.
            if ((is_paragraph(block) || package_note_prose(block)) && !display(block) &&
                index + 1 < limit && !after_policy && !block.level) {
                const auto& next = doc.blocks[index + 1];
                const std::string_view text = block.text;
                const bool number = text.size() >= 2 && text.size() <= 5 &&
                                    text.back() == '.' &&
                                    text.find_first_not_of("0123456789") == text.size() - 1;
                const auto& last = rows.back();
                const auto& tail = last.children.empty() ? last.line.text : last.children.front().text;
                // Inline formulae and abbreviations can occur inside an introduction.
                // A terminal cue is still meaningful even on a wrapped final line.
                const bool cue = text.ends_with(" that") || text.ends_with(':') ||
                                 text.ends_with("：");
                const bool short_intro = tail.size() <= 24 &&
                                         (rows.size() == 1 || tail.find(' ') == tail.npos) &&
                                         tail.find_first_of(".!?") == tail.npos;
                const bool intro = display(next) && !tail.empty() && (cue || short_intro);
                if (intro || (number && (is_paragraph(next) || next.level ||
                                         next.component.style == NodeStyle::heading))) {
                    rows.back().avoid_after = true;
                }
            }
            auto& first = rows.front();
            if (block.level >= 2) {
                first.stretch_before = std::max(0, first.gap);
            } else if (index && is_paragraph(block) && !display(block) &&
                       is_paragraph(doc.blocks[index - 1]) && !display(doc.blocks[index - 1])) {
                first.stretch_before = std::max(1, page.profile.size / 3);
            }
        }
        if (doc.article && block.level >= 2 && !rows.empty()) {
            auto& first = rows.front();
            auto& line = first.children.empty() ? first.line : first.children.front();
            line.heading_level = block.level - 1;
            // PDF bookmarks are plain text. Preserve the TeX of each inline
            // formula, even when the heading wraps onto multiple lines.
            size_t start = 0;
            for (const auto& formula : block.formulas) {
                const auto pos = block.text.find('\x01', start);
                if (pos == std::string::npos) {
                    break;
                }
                line.heading_text.append(block.text, start, pos - start);
                line.heading_text += formula.tex;
                start = pos + 1;
            }
            line.heading_text.append(block.text, start);
            line.heading_source = index;
        }
        if (!block.component.anchor.empty()) {
            if (rows.empty()) {
                throw Error(ErrorCode::layout, "empty anchor destination");
            }
            auto& first = rows.front();
            auto& item = first.children.empty() ? first.line : first.children.front();
            item.anchor = block.component.anchor;
        }
        if (!front) {
            pages.append(block, rows, group_start, after_policy);
            continue;
        }
        auto& top = pages.top;
        auto& after = pages.after;
        // At a page boundary ordinary paragraph glue is discarded. An explicit
        // title offset is part of the first-page design and must still fit.
        const bool title_start =
            block.level == 1 && result.pages.size() == 1 && top == profile.margin && !rows.empty();
        if (title_start && style.paragraph.margin_top > 0 &&
            style.paragraph.margin_top <= page.bottom - top - rows.front().height) {
            top += style.paragraph.margin_top;
            rows.front().gap = 0;
        }
        const int above = engine::extra(title, engine::Extra::rule_above);
        const int below = engine::extra(title, engine::Extra::rule_below);
        const int before_gap = engine::extra(title, engine::Extra::rule_above_gap);
        const int after_gap = engine::extra(title, engine::Extra::rule_below_gap);
        auto rule = [&](int y, int thickness) {
            Line bar{page.left(result.pages.size()), y, 1, "", Face::roman};
            bar.runs.push_back({0,
                                1,
                                "0 0 " + std::to_string(page.content_width) + " " +
                                    std::to_string(thickness) + " re f"});
            result.pages.back().push_back(std::move(bar));
        };
        if (title_start && above && top >= above + before_gap) {
            rule(top - before_gap, above);
        }
        place_front_matter(rows, page, result, pages.top, pages.after, pages.footer);
        if (title_start && below && result.pages.size() == 1 &&
            top + after_gap + below <= page.bottom) {
            rule(top + after_gap + below, below);
            after = std::max(after_gap + below, after);
        }
    }
    if (!prepared) {
        pages.flush();
    }
    if (!prepared && !notes.empty()) {
        throw Error(ErrorCode::layout, "unplaced footnote");
    }
    if (prepared) {
        body.resolve_groups(page.available_height);
        prepared->boxes = std::move(body);
        return result;
    }
    pages.sync_pages();
    finish_article(result, doc, page, title, origin, pages.page_profiles);
    return result;
}

Layout flow::compose_article(const Document& doc, Profile profile, Measurements* cache) {
    return compose_impl(doc, profile, cache, nullptr, {});
}

void flow::measure_article_body(const Document& doc,
                                Profile profile,
                                Rect bounds,
                                PreparedBody& body) {
    compose_impl(doc, profile, nullptr, &body, bounds);
}

} // namespace typiset
