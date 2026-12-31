#include <typiset/error.hpp>
#include "search_segment.hpp"
#include "page_units.hpp"
#include <typiset/view_plan.hpp>
#include <typiset/reading.hpp>
#include <typiset/flow.hpp>
#include "boxes.hpp"
#include "utf8.hpp"
#include <algorithm>
#include <map>
#include <set>
#include <stdexcept>

namespace typiset {
namespace {
// Labels use base fonts, even when source IDs contain characters outside a font subset.
std::string label_id(std::string_view id) {
    std::string out;
    constexpr char digits[] = "0123456789ABCDEF";
    for (unsigned char c : id) {
        if (c > 32 && c < 127 && c != '%') {
            out += char(c);
        } else {
            out += '%';
            out += digits[c >> 4];
            out += digits[c & 15];
        }
    }
    return out;
}

struct ReadingBudget {
    size_t remaining = 8 * 1024 * 1024, assets = 128 * 1024 * 1024;

    void account(size_t bytes) {
        if (bytes > assets) {
            throw Error(ErrorCode::limit, "reading asset budget exceeded");
        }
        assets -= bytes;
    }

    void fonts(const std::vector<FontResource>& fonts) {
        for (const auto& f : fonts) {
            account(f.data.size() + f.glyphs.size() * sizeof(FontGlyph));
        }
    }

    void passage(const ContentRef& ref, const Block& block, bool has_fonts) {
        if (block.text.size() > remaining) {
            throw Error(ErrorCode::limit, "reading text budget exceeded");
        }
        remaining -= block.text.size();
        if (non_ascii(block.text) && !has_fonts) {
            throw Error(ErrorCode::reading, "missing fonts for query passage");
        }
        account(ref.document.size() + ref.revision.size() + ref.node.size());
        for (const auto& link : block.links) {
            account(link.target.size());
        }
        account(block.image.rgb.size());
        for (const auto& f : block.formulas) {
            account(f.paths.size() + f.tex.size());
        }
    }
};
} // namespace

QueryView::QueryView(PublicationReader& reader, std::string_view query) {
    ReadingBudget budget;
    size_t hits = 0;
    reader.visit_hits(query, [&](const SearchHit& hit) {
        if (++hits > search::kMaxHits) {
            throw Error(ErrorCode::limit, "too many matches for a reading view");
        }
        if (selected.empty() || selected.back().ref != hit.ref) {
            if (selected.empty() || selected.back().ref.document != hit.ref.document ||
                selected.back().ref.revision != hit.ref.revision) {
                resources.push_back(reader.fonts({hit.ref.document, hit.ref.revision}));
                budget.fonts(resources.back());
            }
            auto block = reader.block(hit.ref);
            budget.passage(hit.ref, block, !resources.back().empty());
            selected.push_back({hit.ref, resources.size() - 1, std::move(block), {}});
        }
        auto& p = selected.back();
        if (hit.end > p.block.text.size() || hit.end - hit.begin != query.size() ||
            hit.begin >= hit.end ||
            !search::matches(std::string_view(p.block.text).substr(hit.begin, hit.end - hit.begin),
                             query)) {
            throw Error(ErrorCode::reading, "search result does not match source");
        }
        p.matches.push_back({hit.begin, hit.end});
        return true;
    });
}

QueryView::QueryView(const PlannedView& plan) {
    ReadingBudget budget;
    std::map<std::string, size_t> last;
    for (const auto& entry : plan.occurrences()) {
        const auto [source, block] = entry.origin;
        const auto& doc = plan.document(source);
        if (source == resources.size()) {
            budget.fonts(doc.fonts);
            resources.push_back(doc.fonts);
        }
        auto ref = plan.reference(selected.size());
        const auto& content = doc.blocks.at(block);
        budget.passage(ref, content, !doc.fonts.empty());
        const auto& item = plan.items().at(entry.item);
        if (last.contains(item.id)) {
            precedence.emplace_back(last.at(item.id), selected.size());
        } else {
            for (const auto& id : item.prerequisites) {
                if (last.contains(id)) {
                    precedence.emplace_back(last.at(id), selected.size());
                }
            }
        }
        last[item.id] = selected.size();
        groups.push_back(entry.root ? item.group : "");
        std::string label;
        if (!plan.confirmed(entry.item)) {
            label = "Unconfirmed | ";
        }
        label += label_id(item.id);
        if (!entry.context.empty()) {
            label += " / " + label_id(entry.context);
        }
        budget.account(label.size() + groups.back().size());
        annotations.push_back(std::move(label));
        selected.push_back({std::move(ref), source, content, {}});
    }
}

std::vector<ReadingRow> QueryView::rows(ReadingMode mode) const {
    const auto passages = this->passages();
    std::vector<ReadingRow> rows;
    std::map<std::string, size_t> aligned;
    std::map<std::pair<std::string, size_t>, size_t> repeats;
    size_t ordinal = 0;
    for (size_t i = 0; i < passages.size(); ++i) {
        const auto& p = passages[i];
        if (mode != ReadingMode::compare) {
            rows.push_back({{}, {i}});
            continue;
        }
        if (!i || passages[i - 1].source != p.source) {
            ordinal = 0;
        }
        const auto& anchor = p.block.component.anchor;
        auto key =
            anchor.empty() ? "Match " + std::to_string(++ordinal) : "Anchor " + label_id(anchor);
        if (!groups.empty()) {
            if (groups[i].empty()) {
                rows.push_back({"Item " + std::to_string(i + 1), {i}});
                continue;
            }
            key = "Group " + label_id(groups[i]);
        }
        // Each source occupies at most one cell per row.
        auto repeat = ++repeats[{key, p.source}];
        if (repeat > 1) {
            key += " #" + std::to_string(repeat);
        }
        auto [it, added] = aligned.emplace(key, rows.size());
        if (added) {
            rows.push_back({key, {}});
        }
        rows[it->second].passages.push_back(i);
    }
    if (mode != ReadingMode::compare || precedence.empty()) {
        return rows;
    }

    // Pairing can move a later source ahead of its context. Order the merged
    // rows by the original constraints, keeping first appearance as tie-break.
    std::vector<size_t> row_of(passages.size());
    std::vector<size_t> pending(rows.size());
    std::vector<std::vector<size_t>> children(rows.size());
    for (size_t r = 0; r < rows.size(); ++r) {
        for (auto i : rows[r].passages) {
            row_of[i] = r;
        }
    }
    for (auto [from, to] : precedence) {
        children[row_of[from]].push_back(row_of[to]);
        ++pending[row_of[to]];
    }
    std::set<size_t> ready;
    for (size_t r = 0; r < rows.size(); ++r) {
        if (!pending[r]) {
            ready.insert(r);
        }
    }
    std::vector<ReadingRow> ordered;
    while (!ready.empty()) {
        auto r = *ready.begin();
        ready.erase(ready.begin());
        ordered.push_back(std::move(rows[r]));
        for (auto next : children[r]) {
            if (!--pending[next]) {
                ready.insert(next);
            }
        }
    }
    if (ordered.size() != rows.size()) {
        throw Error(ErrorCode::argument, "comparison grouping conflicts with required order");
    }
    return ordered;
}

size_t reading_columns(const QueryView& view, ReadingMode mode, ContinuousRequest request) {
    const auto [width, margin, size] = request;
    const auto count = static_cast<long long>(view.fonts().size());
    if (mode == ReadingMode::compare && count > 1 &&
        width - 2LL * margin >= count * (13LL * size) - size) {
        return view.fonts().size();
    }
    return 1;
}

namespace {
struct Cell {
    size_t passage;
    std::vector<flow::Box> boxes;
    size_t labels;
    std::shared_ptr<const ContentRef> ref;
};

Cell compose_cell(const QueryView& view,
                  size_t i,
                  const ReadingRow& row,
                  ReadingMode mode,
                  int width,
                  int size,
                  int max_height) {
    const auto& p = view.passages()[i];
    const auto& b = p.block;
    std::string title;
    if (mode == ReadingMode::compare) {
        title = row.name + " | ";
    }
    if (mode != ReadingMode::topic || !i || view.passages()[i - 1].source != p.source) {
        title += label_id(p.ref.document) + " @ " + label_id(p.ref.revision);
    }
    auto annotation = view.annotation(i);
    if (!annotation.empty()) {
        title += (title.empty() ? "" : " | ") + annotation;
    }
    if (mode == ReadingMode::evidence) {
        title += " / " + label_id(p.ref.node);
        if (!p.matches.empty()) {
            title += " | bytes";
        }
        for (auto match : p.matches) {
            title += " [" + std::to_string(match.begin) + "," + std::to_string(match.end) + ")";
        }
        for (const auto& link : b.links) {
            title += " | ref " + label_id(link.target);
        }
    }
    Cell cell{i, {}, 0, std::make_shared<const ContentRef>(p.ref)};
    if (!title.empty()) {
        Block label{0, std::move(title)};
        label.appearance.paragraph.alignment = TextAlign::left;
        label.appearance.face = int(Face::bold);
        cell.boxes = flow::reading_lines(label, width, std::max(6, size - 1), {});
        cell.labels = cell.boxes.size();
    }
    if (!b.image.rgb.empty()) {
        const auto& im = b.image;
        double scale =
            std::min(double(width) / im.width, double(std::max(1, max_height)) / im.height);
        flow::Box box{};
        box.line.image = im;
        box.line.draw_width = std::max(1, int(scale * im.width));
        box.line.draw_height = std::max(1, int(scale * im.height));
        box.height = box.line.draw_height;
        cell.boxes.push_back(std::move(box));
    }
    Block text{0, b.text};
    text.formulas = b.formulas;
    text.appearance.paragraph.alignment = TextAlign::left;
    if (b.level) {
        text.appearance.face = int(Face::bold);
    }
    auto lines = flow::reading_lines(text, width, size, view.fonts()[p.source]);
    for (auto& line : lines) {
        cell.boxes.push_back(std::move(line));
    }
    return cell;
}

// Flow and print use the same synchronized line bands. Narrow measures stack
// paired cells without changing their row identities.
int arrange(const QueryView& view,
            ReadingMode mode,
            ContinuousRequest request,
            int height,
            ReadingPages& result) {
    const auto [width, margin, size] = request;
    if (!page_units::valid_continuous(width, margin, size)) {
        throw Error(ErrorCode::argument, "invalid reading geometry");
    }
    auto& out = result.layout;
    std::vector<int> offsets;
    for (const auto& fonts : view.fonts()) {
        offsets.push_back(static_cast<int>(out.fonts.size()));
        out.fonts.insert(out.fonts.end(), fonts.begin(), fonts.end());
    }
    const int available = width - 2 * margin;
    const bool parallel = reading_columns(view, mode, request) > 1;
    const int sources = static_cast<int>(offsets.size());
    const flow::Region frame{
        {margin, margin, available, (height ? height : page_units::kContinuousHeight) - 2 * margin},
        {}};
    const auto tracks = flow::columns(frame, parallel ? sources : 1, size);
    const auto measure = tracks.front().bounds.width;
    flow::RegionCursor area(frame);
    auto page = [&] {
        out.pages.emplace_back();
        result.origins.emplace_back();
        area = flow::RegionCursor(frame);
    };
    page();
    auto rows = view.rows(mode);
    for (size_t r = 0; r < rows.size(); ++r) {
        const auto& row = rows[r];
        auto place = [&](std::vector<Cell>& cells) {
            size_t labels = 0;
            size_t body = 0;
            for (auto& c : cells) {
                labels = std::max(labels, c.labels);
                body = std::max(body, c.boxes.size() - c.labels);
            }
            // Keep the source caption with at least the first text band when possible.
            if (height && labels && area.bottom() != margin) {
                int needed = 0;
                for (size_t k = 0; k < labels; ++k) {
                    int h = 0;
                    for (auto& c : cells) {
                        if (k < c.labels) {
                            h = std::max(h, c.boxes[k].height);
                        }
                    }
                    needed += h;
                }
                int first = 0;
                for (auto& c : cells) {
                    if (c.labels < c.boxes.size()) {
                        first = std::max(first, c.boxes[c.labels].height);
                    }
                }
                needed += first;
                if (needed <= height - 2 * margin && !area.probe(needed, available, size)) {
                    page();
                }
            }
            for (size_t k = 0; k < labels + body; ++k) {
                auto at = [&](Cell& c) -> flow::Box* {
                    if (k < labels && k >= c.labels) {
                        return nullptr;
                    }
                    auto index = k < labels ? k : k - labels + c.labels;
                    return index < c.boxes.size() ? &c.boxes[index] : nullptr;
                };
                int band = 0;
                for (auto& c : cells) {
                    if (auto* box = at(c)) {
                        band = std::max(band, box->height);
                    }
                }
                int gap = k ? 0 : size;
                auto slot = area.take(band, available, gap);
                if (!slot && height) {
                    page();
                    slot = area.take(band, available);
                }
                if (!slot) {
                    throw Error(ErrorCode::limit, "reading line exceeds region");
                }
                const auto y = slot->y;
                for (auto& c : cells) {
                    auto* box = at(c);
                    if (!box) {
                        continue;
                    }
                    const auto source = view.passages()[c.passage].source;
                    auto& lines = out.pages.back();
                    auto before = lines.size();
                    const bool label = k < labels;
                    const auto next = label ? 0 : k - labels + c.labels + 1;
                    const size_t end = label ? 0
                                       : next < c.boxes.size()
                                           ? c.boxes[next].source_byte
                                           : view.passages()[c.passage].block.text.size();
                    box->place(lines, tracks[parallel ? source : 0].bounds.x, y);
                    for (; before < lines.size(); ++before) {
                        for (auto& run : lines[before].runs) {
                            if (run.font >= 0) {
                                run.font += offsets[source];
                            }
                        }
                        result.origins.back().push_back({r,
                                                         c.passage,
                                                         label,
                                                         y,
                                                         y + band,
                                                         c.ref,
                                                         label ? 0 : box->source_byte,
                                                         end});
                    }
                }
            }
        };
        std::vector<Cell> cells;
        for (auto i : row.passages) {
            cells.push_back(compose_cell(view, i, row, mode, measure, size, frame.bounds.height));
            if (!parallel) {
                place(cells);
                cells.clear();
            }
        }
        if (parallel) {
            place(cells);
        }
    }
    return area.bottom() + margin;
}
} // namespace

std::optional<ReadingPosition> ReadingOrigin::capture(TraceDepth depth) const {
    if (label || !ref) {
        return {};
    }
    ReadingPosition position{*ref, {}};
    if (depth == TraceDepth::revision) {
        position.ref.node.clear();
    }
    if (depth == TraceDepth::line) {
        position.byte = begin;
    }
    return position;
}

static std::optional<ReadingLocation>
locate(std::span<const ReadingOrigin> lines, const ReadingPosition& position, size_t page) {
    const auto& ref = position.ref;
    if (ref.node.empty() && position.byte) {
        return {};
    }
    for (size_t i = 0; i < lines.size(); ++i) {
        const auto& line = lines[i];
        if (line.label || !line.ref || line.ref->document != ref.document ||
            line.ref->revision != ref.revision ||
            (!ref.node.empty() && line.ref->node != ref.node)) {
            continue;
        }
        if (!position.byte || *position.byte == line.begin ||
            (line.begin < *position.byte && *position.byte < line.end)) {
            return ReadingLocation{page, i, line.top};
        }
    }
    return {};
}

std::optional<ReadingLocation> ReadingPages::restore(const ReadingPosition& position) const {
    for (size_t i = 0; i < origins.size(); ++i) {
        if (auto location = locate(origins[i], position, i)) {
            return location;
        }
    }
    return {};
}

std::optional<ReadingLocation> ReadingFlow::restore(const ReadingPosition& position) const {
    return locate(origins, position, 0);
}

ReadingPages paginate(const QueryView& view, ReadingMode mode, Target target) {
    auto profile = resolve(Document{}, target);
    ReadingPages result;
    result.layout.target = target;
    arrange(view, mode, {target.width, profile.margin, profile.size}, target.height, result);
    return result;
}

ReadingFlow continuous(const QueryView& view, ReadingMode mode, ContinuousRequest request) {
    ReadingPages result;
    int height = arrange(view, mode, request, 0, result);
    return {request.width,
            height,
            std::move(result.layout.pages.front()),
            std::move(result.origins.front()),
            std::move(result.layout.fonts)};
}
} // namespace typiset
