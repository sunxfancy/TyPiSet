#include <typiset/error.hpp>
#include "article_layout.hpp"
#include "document_features.hpp"
#include "document_limits.hpp"
#include "page_units.hpp"
#include "paragraph_tail.hpp"
#include "flow_internal.hpp"
#include "paragraph_spacing.hpp"
#include "doi.hpp"
#include <set>
#include <queue>
#include <type_traits>
#include <algorithm>
#include <map>
#include <stdexcept>

namespace typiset {
Profile resolve(const Document& d, Target t) {
    if (!page_units::valid_dimension(t.width) || !page_units::valid_dimension(t.height)) {
        throw Error(ErrorCode::layout, "target outside 120..20000 pt");
    }
    for (auto p : d.profiles) {
        if (p.target == t) {
            return p;
        }
    }
    return {t, std::min({36, t.width / 12, t.height / 12}), 1, 12};
}

static bool plain_text(const Document& doc) {
    return !features::requires_composition(doc) &&
           std::ranges::all_of(doc.blocks, [](const Block& block) {
               return block.role == Role::normal &&
                      std::ranges::all_of(block.text, [](unsigned char c) { return c < 128; });
           });
}

LogicalView::LogicalView(Document document) {
    validate(document);
    sources.push_back(std::make_shared<const Document>(std::move(document)));
}

size_t LogicalView::source_block(size_t occurrence) const {
    return origin(occurrence).block;
}

BlockRef LogicalView::origin(size_t occurrence) const {
    if (occurrence >= size()) {
        throw Error(ErrorCode::range, "view occurrence out of range");
    }
    return original() ? BlockRef{0, occurrence} : order[occurrence];
}

LogicalView LogicalView::select(const std::vector<size_t>& blocks) const {
    if (sources.size() != 1 || blocks.size() > limits::kBlocks) {
        throw Error(ErrorCode::argument, "select requires at most 100000 blocks from one source");
    }
    std::vector<BlockRef> refs;
    refs.reserve(blocks.size());
    for (auto block : blocks) {
        refs.push_back({0, block});
    }
    return reorder(std::move(refs));
}

LogicalView LogicalView::select_occurrences(const std::vector<size_t>& positions) const {
    if (positions.size() > 100000) {
        throw Error(ErrorCode::argument, "invalid view block count");
    }
    std::vector<BlockRef> refs;
    refs.reserve(positions.size());
    for (auto position : positions) {
        refs.push_back(origin(position));
    }
    return reorder(std::move(refs));
}

LogicalView LogicalView::compose(const std::vector<LogicalView>& inputs,
                                 std::vector<BlockRef> blocks) {
    if (inputs.empty()) {
        throw Error(ErrorCode::argument, "missing view sources");
    }
    auto result = inputs.front();
    result.sources.clear();
    for (const auto& input : inputs) {
        if (!input.original()) {
            throw Error(ErrorCode::argument, "compose requires original views");
        }
        result.sources.push_back(input.sources.front());
    }
    return result.reorder(std::move(blocks));
}

LogicalView LogicalView::reorder(std::vector<BlockRef> blocks) const {
    for (const auto& source : sources) {
        if (!plain_text(*source)) {
            throw Error(ErrorCode::argument, "block selection requires plain text documents");
        }
    }
    if (blocks.empty() || blocks.size() > limits::kBlocks) {
        throw Error(ErrorCode::argument, "invalid view block count");
    }
    // Repetition must not amplify an otherwise valid input past the text budget.
    size_t remaining = 8 * 1024 * 1024;
    for (auto [source, block] : blocks) {
        const auto& content = document(source).blocks;
        if (block >= content.size()) {
            throw Error(ErrorCode::range, "view block out of range");
        }
        const auto bytes = content[block].text.size();
        if (bytes > remaining) {
            throw Error(ErrorCode::argument, "view exceeds text budget");
        }
        remaining -= bytes;
    }
    auto result = *this;
    result.order = std::move(blocks);
    return result;
}

static bool flow_text(const Document& doc) {
    if (doc.fonts.empty()) {
        return plain_text(doc);
    }
    return !doc.article && std::ranges::all_of(doc.blocks, [](const Block& b) {
        return b.role == Role::normal && b.formulas.empty() && b.links.empty() &&
               b.component.command.empty() && !b.appearance.active();
    });
}

// Read from one source cursor and commit only lines that fit the current region.
template <class Emit, class Before = std::nullptr_t>
static void fill_text(const Document& doc,
                      const LogicalView* view,
                      flow::Position& cursor,
                      flow::RegionCursor& area,
                      int base,
                      std::shared_ptr<const flow::ShapedParagraph>& cache,
                      Emit emit,
                      Before before = nullptr) {
    const size_t count = view ? view->size() : doc.blocks.size();
    while (cursor.occurrence < count) {
        const auto i = cursor.occurrence;
        if constexpr (!std::is_same_v<Before, std::nullptr_t>) {
            if (!cursor.byte && !before(i)) {
                return;
            }
        }
        const auto ref = view ? view->origin(i) : BlockRef{0, i};
        const auto& b = (view ? view->document(ref.source) : doc).blocks[ref.block];
        if (!doc.fonts.empty()) {
            if (!flow::fill_shaped(b, doc.fonts, cursor, ref, area, base, cache, emit)) {
                return;
            }
            continue;
        }
        const int size = b.level ? base + (7 - b.level) * base / 8 : base;
        const auto start = cursor.byte;
        const auto slot = area.take(size + size / 3, (size * 3 + 4) / 5, start ? 0 : base / 2);
        if (!slot) {
            return;
        }
        const size_t cap = static_cast<size_t>(slot->width * 5 / (size * 3));
        size_t end = std::min(start + cap, b.text.size());
        if (end < b.text.size()) {
            const auto space = std::string_view(b.text).substr(start, end - start + 1).rfind(' ');
            if (space != std::string::npos && space > 0) {
                end = start + space;
            }
        }
        Line line{slot->x, slot->y + size, size, b.text.substr(start, end - start)};
        line.source_line = b.source_line;
        cursor.byte = end;
        while (cursor.byte < b.text.size() && b.text[cursor.byte] == ' ') {
            ++cursor.byte;
        }
        if (cursor.byte == b.text.size()) {
            cursor = {i + 1, 0};
        }
        if (!emit(TextFragment{
                i, ref.block, start, end, slot->y, area.bottom(), std::move(line), ref.source})) {
            return;
        }
    }
}

flow::TextFlow::TextFlow(LogicalView source, int base_size)
    : view(std::move(source)), size(base_size) {
    if (size < 6 || size > 48 || !flow_text(view.document())) {
        throw Error(ErrorCode::argument, "text flow requires simple text and a size of 6..48 pt");
    }
}

std::vector<TextFragment> flow::TextFlow::fill(Region region) {
    RegionCursor area(std::move(region));
    std::vector<TextFragment> lines;
    auto cursor = next;
    auto cache = shaped;
    fill_text(view.document(), &view, cursor, area, size, cache, [&](TextFragment f) {
        lines.push_back(std::move(f));
        return true;
    });
    next = cursor;
    shaped = std::move(cache);
    return lines;
}

namespace {
using namespace flow;

struct Start {
    size_t page = 0;
    int top = 0;
    auto operator<=>(const Start&) const = default;
};

using Floors = std::map<size_t, Start>;
using Key = std::pair<size_t, size_t>;

struct Composer {
    Composition result;
    bool map_lines;
    std::map<Key, Start> anchors, ends;

    void ensure(size_t page) {
        if (page >= result.layout.pages.size()) {
            result.layout.pages.resize(page + 1);
            if (map_lines) {
                result.fragments.resize(page + 1);
            }
        }
    }

    void record(Key key, size_t page, int top, int bottom) {
        anchors.try_emplace(key, Start{page, top});
        ends[key] = Start{page, bottom};
    }

    Composer(Target target, bool record) : result{{target, {}}}, map_lines(record) {}

    void append(const Document& doc,
                const LogicalView* view,
                std::span<const Region> frames,
                int size,
                size_t story = 0,
                Start start = {},
                std::span<const Float> floats = {},
                const Floors& floors = {}) {
        if (frames.empty() || size < 6 || size > 48) {
            throw Error(ErrorCode::argument, "invalid flow template");
        }
        auto& out = result.layout;
        std::vector<RegionCursor> areas;
        for (const auto& frame : frames) {
            areas.emplace_back(frame);
            const auto& r = frame.bounds;
            if (r.x + r.width > out.target.width || r.y + r.height > out.target.height) {
                throw Error(ErrorCode::argument, "flow region outside page");
            }
        }
        const auto count = view ? view->size() : doc.blocks.size();
        for (size_t i = 0; i < floats.size(); ++i) {
            const auto& f = floats[i];
            if (f.occurrence >= count || (i && f.occurrence < floats[i - 1].occurrence) ||
                f.width <= 0 || f.width > 20000 || f.height <= 0 || f.height > 20000 ||
                f.padding < 0 || f.padding > 20000 || f.image.width <= 0 || f.image.height <= 0 ||
                f.image.width > 8192 || f.image.height > 8192 ||
                uint64_t(f.image.width) * f.image.height * 3 != f.image.rgb.size()) {
                throw Error(ErrorCode::argument, "invalid floating image or anchor order");
            }
        }
        const int font_base = static_cast<int>(out.fonts.size());
        out.fonts.insert(out.fonts.end(), doc.fonts.begin(), doc.fonts.end());
        Position cursor;
        std::shared_ptr<const ShapedParagraph> cache;
        size_t pending = 0;
        size_t ready = 0;
        for (size_t page = start.page; cursor.occurrence < count || pending < floats.size();
             ++page) {
            const auto before = cursor;
            const auto placed = pending;
            const int floor = page == start.page ? start.top : 0;
            ensure(page);
            bool waiting = false;
            auto& lines = out.pages[page];
            for (size_t region = 0; region < areas.size(); ++region) {
                auto area = areas[region];
                const auto& bounds = frames[region].bounds;
                if (floor > bounds.y) {
                    area.exclude({bounds.x, bounds.y, bounds.width, floor - bounds.y});
                }
                // A pending float blocks subsequent text until a later region fits.
                auto place_floats = [&] {
                    while (pending < ready) {
                        const auto& f = floats[pending];
                        const int w = f.width + 2 * f.padding;
                        const int h = f.height + 2 * f.padding;
                        auto slot = area.probe(h, w);
                        if (!slot) {
                            return false;
                        }
                        const int x = slot->x + (f.side == Side::right ? slot->width - w : 0);
                        area.exclude({x, slot->y, w, h});
                        Line image{x + f.padding, slot->y + f.padding, 1, {}};
                        image.image = f.image;
                        image.draw_width = f.width;
                        image.draw_height = f.height;
                        result.fragments[page].push_back({story,
                                                          region,
                                                          f.occurrence,
                                                          view->origin(f.occurrence),
                                                          0,
                                                          0,
                                                          image.y,
                                                          image.y + f.height,
                                                          pending});
                        lines.push_back(std::move(image));
                        ++pending;
                    }
                    return true;
                };
                if (!place_floats()) {
                    continue;
                }
                flow::ParagraphSpacing spacing;
                std::vector<std::pair<size_t, int>> gaps;
                int last_bottom = bounds.y;
                const auto first_line = lines.size();
                fill_text(
                    doc,
                    view,
                    cursor,
                    area,
                    size,
                    cache,
                    [&](TextFragment f) {
                        if (!map_lines && lines.size() > first_line && !f.begin &&
                            f.top > last_bottom) {
                            gaps.emplace_back(lines.size(), f.top - last_bottom);
                            spacing.add(f.top - last_bottom);
                        }
                        last_bottom = f.bottom;
                        if (map_lines) {
                            record({story, f.occurrence}, page, f.top, f.bottom);
                            result.fragments[page].push_back({story,
                                                              region,
                                                              f.occurrence,
                                                              {f.source, f.block},
                                                              f.begin,
                                                              f.end,
                                                              f.top,
                                                              f.bottom,
                                                              {}});
                        }
                        const auto& block = (view ? view->document(f.source) : doc).blocks[f.block];
                        if (!block.level && block.role == Role::normal) {
                            f.line.paragraph_row = true;
                            f.line.paragraph_start = f.begin == 0;
                            f.line.paragraph_end = f.end == block.text.size();
                            f.line.column_origin = bounds.x;
                            f.line.last_line_too_short =
                                f.line.paragraph_end && short_tail(f.line.text);
                        }
                        if (font_base) {
                            for (auto& run : f.line.runs) {
                                if (run.font >= 0) {
                                    run.font += font_base;
                                }
                            }
                        }
                        lines.push_back(std::move(f.line));
                        while (ready < floats.size() && floats[ready].occurrence == f.occurrence) {
                            ++ready;
                        }
                        return place_floats();
                    },
                    [&](size_t occurrence) {
                        auto it = floors.find(occurrence);
                        if (it == floors.end() || it->second.page < page) {
                            return true;
                        }
                        if (page < it->second.page) {
                            waiting = true;
                            return false;
                        }
                        if (it->second.top > bounds.y) {
                            area.exclude(
                                {bounds.x, bounds.y, bounds.width, it->second.top - bounds.y});
                            waiting = true;
                        }
                        return true;
                    });
                if (cursor.occurrence < count && !gaps.empty()) {
                    spacing.distribute(bounds.y + bounds.height - last_bottom);
                    size_t next = 0;
                    int shift = 0;
                    for (auto i = gaps.front().first; i < lines.size(); ++i) {
                        if (next < gaps.size() && gaps[next].first == i) {
                            shift = spacing.offset(gaps[next++].second);
                        }
                        lines[i].y += shift;
                    }
                }
                if (cursor.occurrence == count && pending == floats.size()) {
                    break;
                }
            }
            if (cursor == before && pending == placed && !floor && !waiting) {
                throw Error(ErrorCode::layout, "no region can fit the next flow item");
            }
        }
    }

    // Each story has its own document-local link and font namespace.
    void append_rich(
        const Story& story, size_t id, Start start, const Floors& floors, LayoutObject& object) {
        const auto target = result.layout.target;
        Layout local{target, {}, story.view.document().fonts};
        auto cursor = object.start();
        bool done = false;
        for (size_t page = start.page; !done; ++page) {
            ensure(page);
            local.pages.resize(page + 1);
            auto before = cursor;
            bool delayed = false;
            bool next_page = false;
            for (size_t i = 0; i < story.regions.size() && !done && !next_page; ++i) {
                const auto& region = story.regions[i];
                const auto r = region.bounds;
                int y = r.y;
                if (page == start.page && start.top > y) {
                    delayed = true;
                    y = start.top;
                }
                while (y < r.y + r.height) {
                    auto index = cursor.position().occurrence;
                    auto limit = floors.lower_bound(index);
                    if (limit != floors.end() && limit->first == index) {
                        const auto minimum = limit->second;
                        ++limit;
                        if (page < minimum.page) {
                            delayed = true;
                            break;
                        }
                        if (page == minimum.page && minimum.top > y) {
                            delayed = true;
                            y = minimum.top;
                            if (y >= r.y + r.height) {
                                break;
                            }
                        }
                    }
                    Constraints area{
                        {r.x, y, r.width, r.y + r.height - y}, true, region.exclusions};
                    if (limit != floors.end()) {
                        area.stop_before = limit->first;
                    }
                    auto part = object.layout(area, cursor);
                    for (const auto& mark : part.origins) {
                        if (!mark.auxiliary) {
                            record({id, mark.occurrence}, page, mark.top, mark.bottom);
                        }
                        result.fragments[page].push_back({id,
                                                          i,
                                                          mark.occurrence,
                                                          story.view.origin(mark.occurrence),
                                                          mark.begin,
                                                          mark.end,
                                                          mark.top,
                                                          mark.bottom,
                                                          {},
                                                          mark.auxiliary});
                    }
                    std::move(part.lines.begin(),
                              part.lines.end(),
                              std::back_inserter(local.pages[page]));
                    cursor = part.result.next;
                    done = part.result.status == SplitStatus::complete;
                    next_page = part.result.status == SplitStatus::next_page;
                    if (!part.result.paused) {
                        break;
                    }
                    y += part.result.height;
                }
            }
            if (!done && cursor == before && !delayed) {
                throw Error(ErrorCode::layout, "no region fits rich story");
            }
        }
        finish_story(local);
        auto& out = result.layout;
        const auto base = static_cast<int>(out.fonts.size());
        std::move(local.fonts.begin(), local.fonts.end(), std::back_inserter(out.fonts));
        auto qualify = [prefix = "story" + std::to_string(id) + "."](std::string& key) {
            if (key.empty() || reference_url(key)) {
                return;
            }
            size_t pos = 0;
            while (pos < key.size() && key[pos] == '@') {
                ++pos;
            }
            auto rest = std::string_view(key).substr(pos);
            if (rest.starts_with("fn:")) {
                pos += 3;
            } else if (rest.starts_with("bib:")) {
                pos += 4;
            }
            key.insert(pos, prefix);
        };
        for (size_t page = start.page; page < local.pages.size(); ++page) {
            for (auto& line : local.pages[page]) {
                for (auto& run : line.runs) {
                    if (run.font >= 0) {
                        run.font += base;
                    }
                }
                qualify(line.anchor);
                for (auto& link : line.links) {
                    qualify(link.target);
                }
                out.pages[page].push_back(std::move(line));
            }
        }
    }
};

std::vector<size_t> dependency_order(std::span<const Story> stories) {
    std::vector<std::vector<size_t>> children(stories.size());
    std::priority_queue<size_t, std::vector<size_t>, std::greater<>> ready;
    for (size_t id = 0; id < stories.size(); ++id) {
        const auto& a = stories[id].start;
        if (!a) {
            ready.push(id);
        } else {
            if (a->story >= stories.size() || a->occurrence >= stories[a->story].view.size() ||
                a->offset < 0 || a->offset > 20000) {
                throw Error(ErrorCode::argument, "invalid story anchor");
            }
            children[a->story].push_back(id);
        }
    }
    std::vector<size_t> order;
    while (!ready.empty()) {
        auto id = ready.top();
        ready.pop();
        order.push_back(id);
        for (auto next : children[id]) {
            ready.push(next);
        }
    }
    if (order.size() != stories.size()) {
        throw Error(ErrorCode::argument, "cyclic story anchors");
    }
    return order;
}
} // namespace

flow::Composition
flow::compose(Target target, std::span<const Story> stories, std::span<const SyncPoint> sync) {
    if (stories.empty()) {
        throw Error(ErrorCode::argument, "no stories");
    }
    const auto media = resolve(stories.front().view.document(), target).media;
    const auto order = dependency_order(stories);
    std::vector<Floors> floors(stories.size());
    std::vector<std::unique_ptr<LayoutObject>> objects(stories.size());
    for (const auto& point : sync) {
        if (point.members.size() < 2) {
            throw Error(ErrorCode::argument, "incomplete sync point");
        }
        std::set<size_t> participants;
        for (auto [id, occurrence] : point.members) {
            if (id >= stories.size() || occurrence >= stories[id].view.size() ||
                !participants.insert(id).second ||
                (!floors[id].empty() && occurrence <= floors[id].rbegin()->first)) {
                throw Error(ErrorCode::argument, "invalid or unordered sync point");
            }
            floors[id].emplace(occurrence, Start{});
        }
    }
    for (auto id : order) {
        const auto& s = stories[id];
        if (s.regions.empty()) {
            throw Error(ErrorCode::argument, "empty story template");
        }
        if (flow_text(s.view.document())) {
            continue;
        }
        if (!s.floats.empty()) {
            throw Error(ErrorCode::argument, "use figure blocks in rich stories");
        }
        int height = 0;
        for (auto& region : s.regions) {
            (void)RegionCursor(region);
            auto r = region.bounds;
            if (r.x + r.width > target.width || r.y + r.height > target.height) {
                throw Error(ErrorCode::argument, "region outside target");
            }
            height = std::max(height, r.height);
        }
        objects[id] = std::make_unique<LayoutObject>(s.view, target, std::nullopt, s.size, height);
        const auto& groups = objects[id]->tree().children;
        for (auto [index, floor] : floors[id]) {
            if (!std::ranges::binary_search(groups, index, {}, &LayoutNode::first)) {
                throw Error(ErrorCode::argument, "sync point splits a layout group");
            }
        }
    }
    auto render = [&] {
        Composer composer(target, true);
        composer.result.layout.media = media;
        for (auto id : order) {
            const auto& s = stories[id];
            Start start;
            if (s.start) {
                auto a = *s.start;
                const auto& positions =
                    a.edge == AnchorEdge::last_bottom ? composer.ends : composer.anchors;
                auto it = positions.find({a.story, a.occurrence});
                if (it == positions.end()) {
                    throw Error(ErrorCode::argument, "unresolved story anchor");
                }
                start = it->second;
                start.top += a.offset;
                start.page += start.top / target.height;
                start.top %= target.height;
            }
            if (objects[id]) {
                composer.append_rich(s, id, start, floors[id], *objects[id]);
            } else {
                composer.append(
                    s.view.document(), &s.view, s.regions, s.size, id, start, s.floats, floors[id]);
            }
        }
        return composer;
    };
    auto composer = render();
    for (const auto& point : sync) {
        // Align the first occupied bands. A floor can move a member onto the
        // next page, so retry until all actual tops agree or a template repeats.
        std::set<std::vector<Start>> seen;
        for (;;) {
            std::vector<Start> actual;
            for (auto [id, index] : point.members) {
                auto it = composer.anchors.find({id, index});
                if (it == composer.anchors.end()) {
                    throw Error(ErrorCode::argument, "unresolved sync point");
                }
                actual.push_back(it->second);
            }
            auto [low, high] = std::ranges::minmax(actual);
            if (low == high) {
                break;
            }
            for (auto& pos : actual) {
                pos.page -= low.page;
            }
            if (!seen.insert(actual).second) {
                throw Error(ErrorCode::layout, "no common position for synchronized stories");
            }
            for (auto [id, index] : point.members) {
                floors[id][index] = high;
            }
            composer = render();
        }
    }
    // Moving an anchor in a later barrier can shift an earlier dependent story.
    for (const auto& point : sync) {
        const auto first = point.members.front();
        const auto expected = composer.anchors.at({first.story, first.occurrence});
        for (auto [id, index] : point.members) {
            if (composer.anchors.at({id, index}) != expected) {
                throw Error(ErrorCode::layout, "conflicting anchor and sync constraints");
            }
        }
    }
    return std::move(composer.result);
}

static Layout repeat_frames(const Document& doc,
                            const LogicalView* view,
                            Target target,
                            std::span<const flow::Region> frames,
                            int size) {
    Composer composer(target, false);
    composer.append(doc, view, frames, size);
    return std::move(composer.result.layout);
}

Layout
flow::paginate(const LogicalView& view, Target target, std::span<const Region> frames, int size) {
    if (frames.empty()) {
        throw Error(ErrorCode::argument, "empty flow template");
    }
    int height = 0;
    for (const auto& frame : frames) {
        height = std::max(height, frame.bounds.height);
    }
    return flow::paginate(view,
                          target,
                          RegionProvider{height,
                                         [frames](size_t, Position) {
                                             return std::vector<Region>(frames.begin(),
                                                                        frames.end());
                                         }},
                          size);
}

Layout
flow::paginate(const LogicalView& view, Target target, const RegionProvider& provider, int size) {
    if (!flow_text(view.document())) {
        return LayoutObject(view, target, {}, size, provider.max_height).paginate(provider);
    }
    const auto profile = resolve(view.document(), target);
    Layout out{target, {}, view.document().fonts};
    out.media = profile.media;
    TextFlow text(view, size);
    schedule(
        out,
        provider,
        false,
        size,
        [&] { return text.position(); },
        [&](Region region, std::vector<Line>& lines) {
            auto fragments = text.fill(std::move(region));
            for (auto& f : fragments) {
                lines.push_back(std::move(f.line));
            }
            if (text.done()) {
                return SplitStatus::complete;
            }
            return fragments.empty() ? SplitStatus::no_fit : SplitStatus::next_region;
        });
    return out;
}

static Layout pages(const Document& d, const LogicalView* view, Target t) {
    auto p = resolve(d, t);
    if (features::requires_composition(d)) {
        return flow::compose_article(d, p);
    }
    const auto frames = flow::columns({{p.left_margin(),
                                        p.margin,
                                        t.width - p.left_margin() - p.right_margin() - p.gutter,
                                        t.height - p.margin - p.bottom_margin()},
                                       {}},
                                      p.columns,
                                      p.column_gap);
    auto out = repeat_frames(d, view, t, frames, p.size);
    out.media = p.media;
    return out;
}

Layout layout(const Document& d, Target t) {
    validate(d);
    return pages(d, nullptr, t);
}

Layout paginate(const LogicalView& view, Target target) {
    return pages(view.document(), &view, target);
}

template <class Emit>
static int compose_lines(const LogicalView& view, ContinuousRequest request, Emit emit) {
    if (!flow_text(view.document())) {
        throw Error(ErrorCode::argument, "continuous layout requires a plain text document");
    }
    const auto [width, margin, size] = request;
    if (!page_units::valid_continuous(width, margin, size)) {
        throw Error(ErrorCode::argument, "invalid continuous layout geometry");
    }
    flow::RegionCursor area(
        {{margin, margin, width - 2 * margin, page_units::kContinuousHeight - margin}, {}});
    flow::Position cursor;
    std::shared_ptr<const flow::ShapedParagraph> cache;
    fill_text(view.document(), &view, cursor, area, size, cache, emit);
    return area.bottom() + margin;
}

ContinuousLayout continuous(const LogicalView& view, ContinuousRequest request) {
    ContinuousLayout out{request.width, 0, {}};
    out.height = compose_lines(view, request, [&](TextFragment f) {
        out.fragments.push_back(std::move(f));
        return true;
    });
    return out;
}

std::vector<TextFragment>
viewport(const LogicalView& view, ContinuousRequest request, int top, int bottom) {
    std::vector<TextFragment> lines;
    if (top < bottom) {
        compose_lines(view, request, [&](TextFragment f) {
            const bool more = f.bottom < bottom;
            if (f.bottom > top && f.top < bottom) {
                lines.push_back(std::move(f));
            }
            return more;
        });
    }
    return lines;
}

std::span<const TextFragment> ContinuousLayout::visible(int top, int bottom) const& {
    if (top >= bottom) {
        return {};
    }
    auto first = std::partition_point(
        fragments.begin(), fragments.end(), [&](const auto& f) { return f.bottom <= top; });
    auto last =
        std::partition_point(first, fragments.end(), [&](const auto& f) { return f.top < bottom; });
    return {first, last};
}
} // namespace typiset
