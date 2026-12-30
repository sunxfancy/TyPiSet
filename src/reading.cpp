#include <typiset/reading.hpp>
#include <typiset/flow.hpp>
#include "boxes.hpp"
#include "utf8.hpp"
#include <algorithm>
#include <map>
#include <stdexcept>

namespace typiset {
namespace {
unsigned char fold(unsigned char c) {
    return c >= 'A' && c <= 'Z' ? c + 32 : c;
}

// Labels use base fonts, even when source IDs contain characters outside a font subset.
std::string label_id(std::string_view id) {
    std::string out;
    constexpr char digits[] = "0123456789ABCDEF";
    for (unsigned char c : id) {
        if (c > 32 && c < 127 && c != '%')
            out += char(c);
        else {
            out += '%';
            out += digits[c >> 4];
            out += digits[c & 15];
        }
    }
    return out;
}
} // namespace

QueryView::QueryView(PublicationReader& reader, std::string_view query) {
    size_t remaining = 8 * 1024 * 1024, assets = 128 * 1024 * 1024, hits = 0;
    auto account = [&](size_t bytes) {
        if (bytes > assets)
            throw std::length_error("reading asset budget exceeded");
        assets -= bytes;
    };
    reader.visit_hits(query, [&](const SearchHit& hit) {
        if (++hits > 100000)
            throw std::length_error("too many matches for a reading view");
        if (selected.empty() || selected.back().ref != hit.ref) {
            if (selected.empty() || selected.back().ref.document != hit.ref.document ||
                selected.back().ref.revision != hit.ref.revision) {
                resources.push_back(reader.fonts({hit.ref.document, hit.ref.revision}));
                for (const auto& f : resources.back())
                    account(f.data.size() + f.glyphs.size() * sizeof(FontGlyph));
            }
            auto block = reader.block(hit.ref);
            if (block.text.size() > remaining)
                throw std::length_error("reading text budget exceeded");
            remaining -= block.text.size();
            if (non_ascii(block.text) && resources.back().empty())
                throw std::runtime_error("missing fonts for query passage");
            account(hit.ref.document.size() + hit.ref.revision.size() + hit.ref.node.size());
            for (const auto& link : block.links)
                account(link.target.size());
            account(block.image.rgb.size());
            for (const auto& f : block.formulas)
                account(f.paths.size() + f.tex.size());
            selected.push_back({hit.ref, resources.size() - 1, std::move(block), {}});
        }
        auto& p = selected.back();
        if (hit.end > p.block.text.size() || hit.end - hit.begin != query.size() ||
            hit.begin >= hit.end ||
            !std::equal(
                query.begin(), query.end(), p.block.text.begin() + hit.begin, [](char a, char b) {
                    return fold(a) == fold(b);
                }))
            throw std::runtime_error("search result does not match source");
        p.matches.push_back({hit.begin, hit.end});
        return true;
    });
}

std::vector<ReadingRow> QueryView::rows(ReadingMode mode) const {
    const auto passages = this->passages();
    std::vector<ReadingRow> rows;
    std::map<std::string, size_t> aligned;
    size_t ordinal = 0;
    for (size_t i = 0; i < passages.size(); ++i) {
        const auto& p = passages[i];
        if (mode != ReadingMode::compare) {
            rows.push_back({{}, {i}});
            continue;
        }
        if (!i || passages[i - 1].source != p.source)
            ordinal = 0;
        const auto& anchor = p.block.component.anchor;
        auto key =
            anchor.empty() ? "Match " + std::to_string(++ordinal) : "Anchor " + label_id(anchor);
        auto [it, added] = aligned.emplace(key, rows.size());
        if (added)
            rows.push_back({key, {}});
        rows[it->second].passages.push_back(i);
    }
    return rows;
}

size_t reading_columns(const QueryView& view, ReadingMode mode, ContinuousRequest request) {
    const auto [width, margin, size] = request;
    const auto count = static_cast<long long>(view.fonts().size());
    if (mode == ReadingMode::compare && count > 1 &&
        width - 2LL * margin >= count * (13LL * size) - size)
        return view.fonts().size();
    return 1;
}

namespace {
struct Cell {
    size_t passage;
    std::vector<flow::Box> boxes;
    size_t labels;
    std::shared_ptr<const ContentRef> ref;
};

Cell compose_cell(
    const QueryView& view, size_t i, const ReadingRow& row, ReadingMode mode, int width, int size) {
    const auto& p = view.passages()[i];
    const auto& b = p.block;
    std::string title;
    if (mode == ReadingMode::compare)
        title = row.name + " | ";
    if (mode != ReadingMode::topic || !i || view.passages()[i - 1].source != p.source)
        title += label_id(p.ref.document) + " @ " + label_id(p.ref.revision);
    if (mode == ReadingMode::evidence) {
        title += " / " + label_id(p.ref.node) + " | bytes";
        for (auto match : p.matches)
            title += " [" + std::to_string(match.begin) + "," + std::to_string(match.end) + ")";
        for (const auto& link : b.links)
            title += " | ref " + label_id(link.target);
    }
    Cell cell{i, {}, 0, std::make_shared<const ContentRef>(p.ref)};
    if (!title.empty()) {
        Block label{0, std::move(title)};
        label.appearance.alignment = 1;
        label.appearance.face = int(Face::bold);
        cell.boxes = flow::reading_lines(label, width, std::max(6, size - 1), {});
        cell.labels = cell.boxes.size();
    }
    // Text projection: keep caption, table row text and inline math. Original
    // links, layout constraints and figure payload remain on the pinned passage.
    Block text{0, b.text};
    text.formulas = b.formulas;
    text.appearance.alignment = 1;
    if (b.level)
        text.appearance.face = int(Face::bold);
    auto lines = flow::reading_lines(text, width, size, view.fonts()[p.source]);
    for (auto& line : lines)
        cell.boxes.push_back(std::move(line));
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
    if (width < 120 || width > 20000 || margin < 0 || margin > width / 2 || size < 6 || size > 48 ||
        width - 2 * margin < 3 * size)
        throw std::invalid_argument("invalid reading geometry");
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
        {margin, margin, available, (height ? height : 1000000000) - 2 * margin}, {}};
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
            size_t labels = 0, body = 0;
            for (auto& c : cells) {
                labels = std::max(labels, c.labels);
                body = std::max(body, c.boxes.size() - c.labels);
            }
            // Keep the source caption with at least the first text band when possible.
            if (height && labels && area.bottom() != margin) {
                int needed = 0;
                for (size_t k = 0; k < labels; ++k) {
                    int h = 0;
                    for (auto& c : cells)
                        if (k < c.labels)
                            h = std::max(h, c.boxes[k].height);
                    needed += h;
                }
                int first = 0;
                for (auto& c : cells)
                    if (c.labels < c.boxes.size())
                        first = std::max(first, c.boxes[c.labels].height);
                needed += first;
                if (needed <= height - 2 * margin && !area.probe(needed, available, size))
                    page();
            }
            for (size_t k = 0; k < labels + body; ++k) {
                auto at = [&](Cell& c) -> flow::Box* {
                    if (k < labels && k >= c.labels)
                        return nullptr;
                    auto index = k < labels ? k : k - labels + c.labels;
                    return index < c.boxes.size() ? &c.boxes[index] : nullptr;
                };
                int band = 0;
                for (auto& c : cells)
                    if (auto* box = at(c))
                        band = std::max(band, box->height);
                int gap = k ? 0 : size;
                auto slot = area.take(band, available, gap);
                if (!slot && height) {
                    page();
                    slot = area.take(band, available);
                }
                if (!slot)
                    throw std::length_error("reading line exceeds region");
                const auto y = slot->y;
                for (auto& c : cells) {
                    auto* box = at(c);
                    if (!box)
                        continue;
                    const auto source = view.passages()[c.passage].source;
                    auto& lines = out.pages.back();
                    auto before = lines.size();
                    const bool label = k < labels;
                    const auto next = label ? 0 : k - labels + c.labels + 1;
                    const size_t end = label ? 0 : next < c.boxes.size()
                        ? c.boxes[next].sourceByte
                        : view.passages()[c.passage].block.text.size();
                    box->place(lines, tracks[parallel ? source : 0].bounds.x, y);
                    for (; before < lines.size(); ++before) {
                        for (auto& run : lines[before].runs)
                            if (run.font >= 0)
                                run.font += offsets[source];
                        result.origins.back().push_back(
                            {r, c.passage, label, y, y + band, c.ref, label ? 0 : box->sourceByte, end});
                    }
                }
            }
        };
        std::vector<Cell> cells;
        for (auto i : row.passages) {
            cells.push_back(compose_cell(view, i, row, mode, measure, size));
            if (!parallel) {
                place(cells);
                cells.clear();
            }
        }
        if (parallel)
            place(cells);
    }
    return area.bottom() + margin;
}
} // namespace

std::optional<ReadingPosition> ReadingOrigin::capture(TraceDepth depth) const {
    if (label || !ref)
        return {};
    ReadingPosition position{*ref, {}};
    if (depth == TraceDepth::revision)
        position.ref.node.clear();
    if (depth == TraceDepth::line)
        position.byte = begin;
    return position;
}

static std::optional<ReadingLocation> locate(std::span<const ReadingOrigin> lines,
                                             const ReadingPosition& position,
                                             size_t page) {
    const auto& ref = position.ref;
    if (ref.node.empty() && position.byte)
        return {};
    for (size_t i = 0; i < lines.size(); ++i) {
        const auto& line = lines[i];
        if (line.label || !line.ref || line.ref->document != ref.document ||
            line.ref->revision != ref.revision || (!ref.node.empty() && line.ref->node != ref.node))
            continue;
        if (!position.byte || *position.byte == line.begin ||
            (line.begin < *position.byte && *position.byte < line.end))
            return ReadingLocation{page, i, line.top};
    }
    return {};
}

std::optional<ReadingLocation> ReadingPages::restore(const ReadingPosition& position) const {
    for (size_t i = 0; i < origins.size(); ++i)
        if (auto location = locate(origins[i], position, i))
            return location;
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
