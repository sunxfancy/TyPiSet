#include "block_layout.hpp"
#include "grid.hpp"
#include "paragraph.hpp"
#include "unicode_wrap.hpp"
#include "style_properties.hpp"
#include "article_layout.hpp"
#include <map>
#include "boxes.hpp"
#include "flow_internal.hpp"
#include "pagination.hpp"
#include <numeric>
#include <ranges>
#include "utf8.hpp"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <typiset/typiset.hpp>

namespace typiset {
namespace {
using namespace flow;

// Running heads are margin furniture. Derive them after pagination so they
// cannot change the flow, duplicate a destination or introduce a new outline.
std::string running_text(const Document& doc, std::string_view anchor) {
    for (const auto& block : doc.blocks) {
        if (block.component.anchor == anchor) {
            return block.text;
        }
    }
    return {};
}

void add_running_heads(Layout& result,
                       const Document& doc,
                       const PageGeometry& geometry,
                       int mode) {
    const auto& p = geometry.profile;
    if (!mode || p.margin < 12 || (mode < 3 && result.pages.size() < 2)) {
        return;
    }
    if (mode >= 3) {
        const auto left = running_text(doc, "run:left");
        const auto right = running_text(doc, "run:right");
        const int size = std::clamp(p.size - 2, 6, 9);
        for (size_t n = 0; n < result.pages.size(); ++n) {
            if (mode == 3 && !n) {
                continue;
            }
            auto& lines = result.pages[n];
            const int baseline = std::max(size + 2, p.margin / 2);
            const int origin = geometry.left(n + 1);
            if (!left.empty()) {
                Line head{origin, baseline, size, left, Face::roman};
                lines.insert(lines.begin(), std::move(head));
            }
            std::string tail = mode == 4 ? std::to_string(n + 1) : right;
            if (!tail.empty()) {
                int width = 0;
                for (unsigned char c : tail) {
                    if (c >= 32 && c <= 126) {
                        width += advance(Face::roman, static_cast<char>(c)) * size;
                    }
                }
                Line head{origin + geometry.content_width - (width + 999) / 1000,
                          baseline,
                          size,
                          std::move(tail),
                          Face::roman};
                lines.insert(lines.begin(), std::move(head));
            }
        }
        return;
    }
    size_t current = 0;
    size_t measured = doc.blocks.size();
    Line head{};
    bool fits = false;
    for (size_t n = 0; n < result.pages.size(); ++n) {
        auto& lines = result.pages[n];
        auto source = current;
        bool found = false;
        if (mode == 2) {
            for (const auto& line : lines) {
                if (line.headingLevel != 1) {
                    continue;
                }
                current = line.headingSource;
                if (!found) {
                    source = current;
                }
                found = true;
            }
        }
        if (!n) {
            continue;
        }
        if (measured != source) {
            measured = source;
            fits = false;
            Block label{};
            label.text = doc.blocks.at(source).text;
            label.formulas = doc.blocks[source].formulas;
            label.appearance.alignment = 2;
            // Keep the entire title legible. Leave a tight margin empty
            // instead of overlapping content or cutting a shaping cluster.
            for (int size = std::clamp(p.size - 2, 6, 10); size >= 6; --size) {
                label.appearance.size = size;
                auto rows = wrap(label, geometry.content_width, p.size, doc.fonts);
                if (rows.size() != 1 || rows.front().height + 2 > p.margin) {
                    continue;
                }
                auto& row = rows.front();
                head = std::move(row.line);
                head.y = (p.margin - row.height) / 2 + row.rise + size;
                fits = true;
                break;
            }
        }
        if (fits) {
            lines.insert(lines.begin(), head);
            lines.front().x += geometry.left(n + 1);
        }
    }
}

void add_page_numbers(Layout& result, const Profile& profile) {
    const auto [w, h] = profile.target;
    const int base = profile.size;
    const int margin = profile.bottom_margin();
    int number = 0;
    for (auto& page : result.pages) {
        auto label = std::to_string(++number);
        int size = std::max(6, base - 2);
        const auto offset = profile.left_margin() - profile.right_margin() +
                            (number % 2 ? profile.gutter : -profile.gutter);
        page.push_back({(w + offset - static_cast<int>(label.size()) * size / 2) / 2,
                        h - std::max(base / 2, margin / 2),
                        size,
                        label,
                        Face::roman});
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

// Labels and table cells can originate outside the body shaper. Preserve
// their measured width and column alignment when using an embedded face.
static void embed_labels(Layout& layout) {
    if (layout.fonts.empty()) {
        return;
    }
    auto select = [&](Run& run, Face base) {
        if (run.font >= 0 || run.scale != 0 || run.content.empty()) {
            return;
        }
        const auto face = run.face ? static_cast<Face>(run.face) : base;
        if (face < Face::mono || face > Face::boldItalic) {
            return;
        }
        // Listing keywords and comments paint styled spans on a mono line.
        // Courier/Helvetica base slots stay visibly bold or italic; embedded
        // regular Latin faces would ignore the span style in export.
        if (base == Face::mono && face != Face::mono) {
            return;
        }
        int64_t width = 0;
        for (unsigned char c : run.content) {
            if (c < 32 || c > 126) {
                return;
            }
            width += face == Face::mono ? 600 : advance(face, static_cast<char>(c));
        }
        if (width <= 0 || width > 1000000) {
            return;
        }
        for (int style : {int(face), 0}) {
            for (size_t i = 0; i < layout.fonts.size(); ++i) {
                auto& font = layout.fonts[i];
                if (font.style != style) {
                    continue;
                }
                int64_t natural = 0;
                for (unsigned char c : run.content) {
                    const auto* g = cjk::lookup_glyph(font, c);
                    if (!g) {
                        natural = 0;
                        break;
                    }
                    natural += g->advance;
                }
                if (natural > 0) {
                    run.font = static_cast<int>(i);
                    run.advance = static_cast<int>(width);
                    return;
                }
            }
        }
    };
    for (auto& page : layout.pages) {
        for (auto& line : page) {
            if (line.runs.empty() && !line.text.empty() && !line.drawWidth) {
                Run run{0, 0, line.text};
                select(run, line.face);
                if (run.font >= 0) {
                    line.runs.push_back(std::move(run));
                }
            } else {
                for (auto& run : line.runs) {
                    select(run, line.face);
                }
            }
        }
    }
}

// A return link must not silently move to a later citation when a page is
// opened in isolation. Distinguish local (@bib:) from remote (@@bib:)
// destinations in the page record. Compressed ranges may hide a number
// entirely, in which case the measured marker stays plain text.
static void bind_reference_returns(Layout& result) {
    std::map<std::string, size_t, std::less<>> first;
    for (size_t page = 0; page < result.pages.size(); ++page) {
        for (auto& line : result.pages[page]) {
            for (auto it = line.links.begin(); it != line.links.end();) {
                if (it->target.starts_with("bib:")) {
                    first.try_emplace(it->target, page);
                } else if (it->target.starts_with("@bib:")) {
                    const auto call = first.find(std::string_view(it->target).substr(1));
                    if (call == first.end()) {
                        it = line.links.erase(it);
                        continue;
                    }
                    if (call->second != page) {
                        it->target.insert(0, 1, '@');
                    }
                }
                ++it;
            }
        }
    }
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

// Append margin labels after column balancing. Neither the measurements nor
// the order of the original lines changes, including on cached reflows.
static void add_line_numbers(Layout& layout, const PageGeometry& page, int mode) {
    if (page.profile.columns > 2) {
        throw std::runtime_error("line numbers require one or two columns");
    }
    size_t number = 0;
    for (size_t i = 0; i < layout.pages.size(); ++i) {
        if (mode == 1) {
            number = 0;
        }
        auto& lines = layout.pages[i];
        const int left = page.left(i + 1);
        const int right = left + page.content_width;
        const auto count = lines.size();
        for (size_t j = 0; j < count; ++j) {
            const auto& row = lines[j];
            if (!row.numberedBodyLine) {
                continue;
            }
            const bool second =
                page.regions.size() == 2 && row.x >= left + page.regions[1].bounds.x;
            auto digits = std::to_string(++number);
            const int width = 4 * static_cast<int>(digits.size());
            const int x = second ? right + 4 : left - 4 - width;
            if (x < 0 || x + width > page.profile.target.width) {
                throw std::runtime_error("increase page margins for line numbers");
            }
            Line label{x, row.y, 6, std::move(digits), Face::mono};
            label.color = 0x666666;
            lines.push_back(std::move(label));
        }
    }
}

// A row number only has meaning at the width where it was measured.
static void
resume_paragraph(Block& block, size_t byte, std::map<std::string, const Block*>& notes) {
    const auto prefix = std::string_view(block.text).substr(0, byte);
    const auto formulas = std::ranges::count(prefix, char(1));
    block.formulas.erase(block.formulas.begin(), block.formulas.begin() + formulas);
    for (const auto& link : block.links)
        if (size_t(link.start) < byte)
            notes.erase(link.target);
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
    if (prepared)
        result.pages.emplace_back();
    const Target origin = profile.target;
    std::vector<Target> page_sizes{origin};
    std::vector<Profile> page_profiles{profile};
    std::vector<Profile> saved_profiles;
    auto sync_pages = [&] {
        while (page_sizes.size() < result.pages.size()) {
            page_sizes.push_back(profile.target);
        }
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
            body, geometry, result, top + gap, footer, cache ? &cache->pagination : nullptr);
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
            if (b.role == Role::footnote)
                notes.emplace(b.component.anchor, &b);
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
                         listed.component.command == "restoregeometry"))
            continue;
        if (prepared && prepared->resume_byte && index == prepared->resume_block)
            resume_paragraph(listed, prepared->resume_byte, notes);
        const Block& block = listed;
        if (block.role == Role::footnote) {
            continue;
        }
        if (block.component.command == "restoregeometry") {
            flush();
            if (!saved_profiles.empty()) {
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
                page_sizes.back() = profile.target;
            }
            top = profile.margin;
            continue;
        }
        if (block.component.command == "geometry") {
            flush();
            saved_profiles.push_back(profile);
            int uniform = -1, top_m = -1, right_m = -1, bottom_m = -1, left_m = -1, cols = 0,
                size = 0, page_w = -1, page_h = -1;
            std::istringstream spec(block.text);
            std::string tag;
            spec >> tag >> uniform >> top_m >> right_m >> bottom_m >> left_m >> cols >> size >>
                page_w >> page_h;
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
                page_sizes.back() = profile.target;
            }
            top = profile.margin;
            continue;
        }
        if (prepared)
            prepared->starts[body.size()] = index;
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
        if (prepared)
            front = false;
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
            const bool memoize = cache && cache->budget && is_paragraph(block);
            if (memoize) {
                if (auto hit = cache->entries.find(index); hit != cache->entries.end()) {
                    ++cache->reused;
                    return hit->second.lines;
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
    if (!prepared)
        flush();
    if (!prepared && !notes.empty()) {
        throw std::runtime_error("unplaced footnote");
    }
    if (prepared) {
        body.resolve_groups(page.available_height);
        prepared->boxes = std::move(body);
        return result;
    }
    if (title.lineNumbers) {
        add_line_numbers(result, page, title.lineNumbers);
    }
    add_running_heads(result, doc, page, title.runningHead);
    if (!title.folio) {
        add_page_numbers(result, profile);
    }
    const Appearance furniture =
        doc.blocks.empty() ? Appearance{} : doc.blocks.front().appearance.resolved(profile.target);
    const int page_color = engine::extra(
        furniture, engine::Extra::page_color, engine::extra(title, engine::Extra::page_color, -1));
    const int frame = engine::extra(
        furniture, engine::Extra::show_frame, engine::extra(title, engine::Extra::show_frame, 0));
    const int margin_notes = engine::extra(
        furniture, engine::Extra::margin_par, engine::extra(title, engine::Extra::margin_par, 0));
    const bool sided = engine::extra(furniture,
                                     engine::Extra::twoside,
                                     engine::extra(title, engine::Extra::twoside, 0)) != 0;
    sync_pages();
    for (size_t n = 0; n < result.pages.size(); ++n) {
        auto& lines = result.pages[n];
        const Profile& sheet = n < page_profiles.size() ? page_profiles[n] : profile;
        if (frame) {
            const int inset = 2;
            const int left =
                std::max(0, sheet.left_margin() + ((n + 1) % 2 ? sheet.gutter : 0) - inset);
            const int top = std::max(0, sheet.margin - inset);
            Line box{left, top, 0, "", Face::roman};
            box.anchor = "showframe";
            const int fw = std::min(sheet.target.width - left,
                                    sheet.target.width - sheet.left_margin() -
                                        sheet.right_margin() - sheet.gutter + inset * 2);
            const int fh =
                std::min(sheet.target.height - top,
                         sheet.target.height - sheet.margin - sheet.bottom_margin() + inset * 2);
            box.runs.push_back({0,
                                1,
                                "0.8 0.1 0.1 RG 0.6 w 0 0 " + std::to_string(fw) + " " +
                                    std::to_string(-fh) + " re S"});
            lines.insert(lines.begin(), std::move(box));
        }
        if (engine::extra(furniture,
                          engine::Extra::show_crop,
                          engine::extra(title, engine::Extra::show_crop, 0))) {
            const int mark = 14;
            const int w = sheet.target.width;
            const int h = sheet.target.height;
            Line crop{0, 0, 0, "", Face::roman};
            crop.anchor = "showframe";
            auto stroke = [&](int x1, int y1, int x2, int y2) {
                return std::to_string(x1) + " " + std::to_string(-y1) + " m " + std::to_string(x2) +
                       " " + std::to_string(-y2) + " l S ";
            };
            crop.runs.push_back({0,
                                 1,
                                 "0 0 0 RG 0.5 w " + stroke(0, 8, mark, 8) + stroke(8, 0, 8, mark) +
                                     stroke(w - mark, 8, w, 8) + stroke(w - 8, 0, w - 8, mark) +
                                     stroke(0, h - 8, mark, h - 8) + stroke(8, h - mark, 8, h) +
                                     stroke(w - mark, h - 8, w, h - 8) +
                                     stroke(w - 8, h - mark, w - 8, h)});
            lines.insert(lines.begin(), std::move(crop));
        }
        if (page_color >= 0) {
            Line fill{0, 0, 0, "", Face::roman};
            fill.anchor = "pagecolor";
            fill.color = page_color;
            lines.insert(lines.begin(), std::move(fill));
        }
        if (sided && n % 2 == 1) {
            const int shift = sheet.left_margin() - sheet.right_margin();
            for (auto& line : lines) {
                if (line.anchor != "pagecolor" && line.anchor != "showframe" &&
                    line.anchor != "marginpar") {
                    line.x -= shift;
                }
            }
        }
        const int note_width = std::max(margin_notes, 36);
        const int body_right = sheet.target.width - sheet.right_margin();
        for (auto& line : lines) {
            if (line.anchor != "marginpar") {
                continue;
            }
            line.face = Face::italic;
            int note_x = body_right + 8;
            if (engine::extra(furniture,
                              engine::Extra::reverse_notes,
                              engine::extra(title, engine::Extra::reverse_notes, 0)) ||
                (sided && n % 2 == 1)) {
                note_x = 2;
            }
            if (note_x + note_width > sheet.target.width - 2) {
                note_x = std::max(2, sheet.target.width - note_width - 2);
            }
            line.x = note_x;
            line.color = line.color < 0 ? 0x555555 : line.color;
            line.anchor.clear();
        }
        if (n < page_sizes.size() && page_sizes[n] != origin) {
            Line size_mark{page_sizes[n].width, page_sizes[n].height, 0, "", Face::roman};
            size_mark.anchor = "pagesize";
            lines.insert(lines.begin(), std::move(size_mark));
        }
    }
    flow::finish_story(result);
    align_framed_listing_lines(result);
    return result;
}

Layout typeset(const Document& doc, Profile profile) {
    return compose_article(doc, profile, nullptr);
}

void flow::finish_story(Layout& layout) {
    bind_reference_returns(layout);
    embed_labels(layout);
}

} // namespace typiset
