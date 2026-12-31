#include <typiset/error.hpp>
#include "article_layout.hpp"
#include "flow_internal.hpp"
#include <deque>
#include <numeric>
#include <ranges>
#include <utility>

namespace typiset {
struct flow::LayoutObject::Impl {
    struct Cursor {
        size_t block = 0;
        size_t byte = 0;
        size_t row = 0;
        int pinned_width = 0;
        int cached_width = 0;
        size_t cached_row = 0;
        auto operator<=>(const Cursor&) const = default;
    };

    struct FramePlan {
        Cursor input;
        Cursor output;
        Region region;
        size_t through = 0;
        SplitStatus status = SplitStatus::no_fit;
        std::vector<Line> lines;
        bool valid = true;
    };

    std::vector<FramePlan> plans;
    std::vector<Container> containers;
    size_t through = 0;
    LogicalView view;
    Profile profile;
    LayoutNode root;
    bool whole = false;
    LayoutStats counters;
    std::shared_ptr<const BreakToken::Identity> owner = std::make_shared<BreakToken::Identity>();
    int height = 0;

    struct NodeState {
        size_t first = 0;
        size_t limit = 0;
        int left = 0;
        int right = 0;
        int boundary = 0;
        std::map<std::string, const Block*> notes;
        // A null entry is a known geometry rejection at this width.
        std::map<int, std::unique_ptr<PreparedBody>> widths;
    };

    std::deque<NodeState> states;
    std::unique_ptr<PreparedBody> suffix;
    int suffix_width = 0;
    std::vector<Cursor> cursors{{}};
    std::map<Cursor, size_t> ids;

    explicit Impl(const LogicalView& source) : view(source), profile{} {}

    size_t checkpoint(Cursor cursor) {
        auto [it, added] = ids.emplace(cursor, cursors.size());
        if (added) {
            cursors.push_back(cursor);
        }
        return it->second;
    }

    size_t group_end(size_t index) const {
        const auto& blocks = view.document().blocks;
        const auto& b = blocks[index];
        size_t end = index + 1;
        if (b.component.style == NodeStyle::aligned) {
            while (end < blocks.size() && blocks[end].component.style == NodeStyle::aligned &&
                   !blocks[end].component.indent) {
                ++end;
            }
        } else if (b.role == Role::table_head) {
            while (end < blocks.size() && blocks[end].role == Role::table_row &&
                   blocks[end].component.command == b.component.command) {
                ++end;
            }
        } else if (b.component.panel_count) {
            end = index + b.component.panel_count;
        } else if (b.component.style == NodeStyle::heading && end < blocks.size() &&
                   !b.component.command.empty() &&
                   blocks[end].component.command == b.component.command) {
            const auto& next = blocks[end];
            if (next.component.panel_count || next.role == Role::table_head ||
                next.role == Role::figure || next.component.style == NodeStyle::drawing) {
                end = group_end(end);
            }
        }
        return end;
    }

    void build_tree(std::optional<size_t> block) {
        const auto& blocks = view.document().blocks;
        whole = !block;
        root.first = block.value_or(0);
        root.limit = block ? group_end(*block) : blocks.size();
        std::map<std::string, const Block*> notes;
        for (const auto& b : blocks) {
            if (b.role == Role::footnote) {
                notes.emplace(b.component.anchor, &b);
            }
        }
        int after = 0;
        for (size_t i = root.first; i < root.limit;) {
            const auto& b = blocks[i];
            if (b.role == Role::footnote || b.component.command == "geometry" ||
                b.component.command == "restoregeometry") {
                ++i;
                continue;
            }
            const auto style = b.appearance.resolved(profile.target);
            auto& state = states.emplace_back();
            state.boundary = std::max({after, style.breaks.before, style.group.before});
            auto end = group_end(i);
            auto tail = blocks[end - 1].appearance.resolved(profile.target);
            // Keep chains have to be resolved together, before fitting a frame.
            while (end < root.limit && tail.group.keep == 2) {
                end = group_end(end);
                tail = blocks[end - 1].appearance.resolved(profile.target);
            }
            after = std::max({0,
                              tail.breaks.after - 1,
                              tail.group.after - 1,
                              style.breaks.after - 1,
                              style.group.after - 1});
            state.first = i;
            state.limit = end;
            auto& node = root.children.emplace_back(LayoutNode{i, end, {}});
            node.group_index = states.size() - 1;
            for (auto j = i; j < end; ++j) {
                if (end > i + 1) {
                    node.children.push_back({j, j + 1, {}, NodeKind::source});
                }
                if (!is_paragraph(blocks[j]) && blocks[j].role != Role::author &&
                    blocks[j].role != Role::abstract && blocks[j].role != Role::figure) {
                    continue;
                }
                for (const auto& link : blocks[j].links) {
                    // Assign the definition to the first citing object once.
                    if (auto found = notes.find(link.target); found != notes.end()) {
                        state.notes.insert(notes.extract(found));
                    }
                }
            }
            i = end;
        }
        if (!block && !notes.empty()) {
            throw Error(ErrorCode::layout, "unplaced footnote");
        }
    }

    void nest(std::span<const Container> containers) {
        root.kind = NodeKind::root;
        if (containers.empty()) {
            return;
        }
        auto groups = std::move(root.children);
        root.children.clear();
        size_t at = 0;
        auto visit = [&](auto&& self,
                         LayoutNode& parent,
                         std::span<const Container> children,
                         int left,
                         int right,
                         unsigned depth) -> void {
            if (depth > 64) {
                throw Error(ErrorCode::argument, "container nesting exceeds 64");
            }
            auto append_until = [&](size_t limit) {
                while (at < groups.size() && groups[at].first < limit) {
                    if (groups[at].limit > limit) {
                        throw Error(ErrorCode::argument, "container splits a measurement group");
                    }
                    states[at].left = left;
                    states[at].right = right;
                    parent.children.push_back(std::move(groups[at++]));
                }
            };
            auto previous = parent.first;
            for (const auto& c : children) {
                if (c.first < previous || c.limit <= c.first || c.limit > parent.limit ||
                    c.left < 0 || c.right < 0 || c.left > profile.target.width - left ||
                    c.right > profile.target.width - right ||
                    left + right + c.left + c.right >= profile.target.width) {
                    throw Error(ErrorCode::argument, "invalid container range or insets");
                }
                append_until(c.first);
                auto& child = parent.children.emplace_back(
                    LayoutNode{c.first, c.limit, {}, NodeKind::container, c.left, c.right});
                self(self, child, c.children, left + c.left, right + c.right, depth + 1);
                if (child.children.empty()) {
                    throw Error(ErrorCode::argument, "empty layout container");
                }
                previous = c.limit;
            }
            append_until(parent.limit);
        };
        visit(visit, root, containers, 0, 0, 0);
    }

    const PreparedBody* measure(size_t index, int width, Cursor cursor) {
        auto& state = states[index];
        const auto& node = state;
        if (!cursor.byte) {
            if (auto hit = state.widths.find(width); hit != state.widths.end()) {
                ++counters.cache_hits;
                return hit->second.get();
            }
        } else if (suffix && suffix_width == width && suffix->first == node.first &&
                   suffix->resume_block == cursor.block && suffix->resume_byte == cursor.byte) {
            ++counters.cache_hits;
            return suffix.get();
        }
        ++counters.measurements;
        auto part = std::make_unique<PreparedBody>();
        part->first = node.first;
        part->limit = node.limit;
        part->resume_block = cursor.block;
        part->resume_byte = cursor.byte;
        part->notes = state.notes;
        try {
            const int inner = width - state.left - state.right;
            if (inner < profile.size * 3) {
                throw FrameFitError("container too narrow");
            }
            measure_article_body(view.document(), profile, {0, 0, inner, height}, *part);
            if (state.left || state.right) {
                part->boxes.inset(state.left, state.right);
            }
        } catch (const FrameFitError&) {
            ++counters.rejected;
            part.reset();
        }
        if (cursor.byte) {
            suffix_width = width;
            suffix = std::move(part);
            return suffix.get();
        }
        // Tokens retain logical offsets, so evicted rows can be rebuilt.
        if (state.widths.size() >= 4) {
            state.widths.erase(state.widths.begin());
        }
        return state.widths.emplace(width, std::move(part)).first->second.get();
    }

    Cursor locate(const PreparedBody& prepared, size_t end, int width) const {
        const auto [first, index] = *std::prev(prepared.starts.upper_bound(end));
        if (first == end) {
            return {index};
        }
        const auto& block = view.document().blocks[index];
        const auto prefix = index == prepared.resume_block ? prepared.resume_byte : 0;
        if (is_paragraph(block) && prepared.boxes.source_byte(end)) {
            return {index, prefix + prepared.boxes.source_byte(end)};
        }
        // Pipe tables have one measured box per source row. Composite groups
        // and note continuations may have width-dependent internal breaks.
        if (block.role == Role::table_head && block.component.command.empty() &&
            !block.appearance.resolved(profile.target).floating) {
            return {index, 0, end - first};
        }
        return {index, prefix, end - first, width};
    }
};

flow::LayoutObject::LayoutObject(const LogicalView& view,
                                 Target target,
                                 std::optional<size_t> block,
                                 int size,
                                 int max_height,
                                 std::span<const Container> containers)
    : impl(std::make_unique<Impl>(view)) {
    if (!view.original() || size < 6 || size > 48) {
        throw Error(ErrorCode::argument, "expected original view and size of 6..48 pt");
    }
    impl->profile = resolve(view.document(), target);
    impl->height = max_height ? max_height : target.height;
    if (impl->height < size * 3 || impl->height > target.height) {
        throw Error(ErrorCode::argument, "invalid fresh frame height");
    }
    if (block) {
        const auto& b = view.document().blocks.at(*block);
        if (b.component.panel_index > 1 || b.role == Role::table_row || b.role == Role::footnote ||
            b.component.command == "geometry" || b.component.command == "restoregeometry") {
            throw Error(ErrorCode::argument, "select the owning layout object");
        }
        impl->cursors.front().block = *block;
    }

    impl->profile.columns = 1;
    impl->profile.margin = 0;
    impl->profile.size = size;
    impl->build_tree(block);
    impl->nest(containers);
    impl->containers.assign(containers.begin(), containers.end());
}

const flow::LayoutNode& flow::LayoutObject::tree() const& {
    return impl->root;
}

flow::LayoutStats flow::LayoutObject::stats() const {
    return impl->counters;
}

flow::LayoutObject::~LayoutObject() = default;
flow::LayoutObject::LayoutObject(LayoutObject&&) noexcept = default;
flow::LayoutObject& flow::LayoutObject::operator=(LayoutObject&&) noexcept = default;

flow::BreakToken flow::LayoutObject::token(size_t id) const {
    const auto& c = impl->cursors.at(id);
    BreakToken result;
    result.owner = impl->owner;
    result.checkpoint = id;
    result.source = {c.block, c.byte};
    result.row = c.row;
    auto* node = &impl->root;
    while (node->kind == NodeKind::root || node->kind == NodeKind::container) {
        auto child = std::ranges::partition_point(
            node->children, [&](const auto& item) { return item.limit <= c.block; });
        if (child == node->children.end()) {
            break;
        }
        result.indices.push_back(child - node->children.begin());
        node = &*child;
    }
    return result;
}

flow::Measurement flow::LayoutObject::fit(Constraints constraints,
                                          const BreakToken& from,
                                          std::vector<Line>* output,
                                          std::vector<FragmentBand>* bands,
                                          std::vector<LineOrigin>* origins) {
    if ((from.owner || from.checkpoint) && from.owner != impl->owner) {
        throw Error(ErrorCode::argument, "break token belongs to another layout object");
    }
    const auto r = constraints.available;
    const auto target = impl->profile.target;
    if (r.width < 1 || r.height < 1 || r.height > impl->height || r.x < 0 || r.y < 0 ||
        r.x > target.width - r.width || r.y > target.height - r.height) {
        throw Error(ErrorCode::argument, "invalid available rectangle");
    }
    auto place = [&](Rect rect, const BreakToken& cursor) {
        const auto first = output ? output->size() : 0;
        auto result = fit_rect(
            {rect, constraints.relax_keeps, {}, constraints.stop_before}, cursor, output, origins);
        if (bands && result.height) {
            rect.height = result.height;
            bands->push_back({rect, first, output->size()});
        }
        return result;
    };
    if (constraints.exclusions.empty()) {
        return place(r, from);
    }
    RegionCursor area({r, {constraints.exclusions.begin(), constraints.exclusions.end()}});
    if (from.checkpoint && from.position().occurrence == impl->root.limit) {
        return {SplitStatus::complete, from, 0};
    }
    const int bottom = r.y + r.height;
    std::vector<int> edges;
    for (const auto& obstacle : constraints.exclusions) {
        if (obstacle.x >= r.x + r.width || obstacle.x + obstacle.width <= r.x ||
            obstacle.y >= bottom || obstacle.y + obstacle.height <= r.y) {
            continue;
        }
        if (obstacle.y > r.y) {
            edges.push_back(obstacle.y);
        }
        if (obstacle.y + obstacle.height < bottom) {
            edges.push_back(obstacle.y + obstacle.height);
        }
    }
    // Coalesce dense contour strips. Each trial uses the union of obstacles
    // over its entire height, even when a tall object needs several bands.
    std::ranges::sort(edges);
    std::vector<int> cuts{r.y};
    edges.erase(std::unique(edges.begin(), edges.end()), edges.end());
    for (size_t k = 0; k < edges.size(); ++k) {
        const int edge = edges[k];
        if (!k || k + 1 == edges.size() || edge - edges[k - 1] >= impl->profile.size ||
            edges[k + 1] - edge >= impl->profile.size ||
            edge - cuts.back() >= impl->profile.size * 3) {
            cuts.push_back(edge);
        }
    }
    cuts.push_back(bottom);
    Measurement result{SplitStatus::no_fit, from, 0};
    for (size_t i = 0; i + 1 < cuts.size();) {
        size_t j = i + 1;
        for (;;) {
            const auto slot = area.band(cuts[i], cuts[j] - cuts[i]);
            if (slot.width < impl->profile.size * 3) {
                ++i;
                break;
            }
            auto trial = place(slot, result.next);
            if (trial.status != SplitStatus::no_fit) {
                if (!trial.height && trial.status == SplitStatus::complete) {
                    return trial;
                }
                trial.height += slot.y - r.y;
                result = std::move(trial);
                if (result.forced || result.status == SplitStatus::complete) {
                    return result;
                }
                i = j;
                break;
            }
            if (j + 1 == cuts.size()) {
                ++i;
                break;
            }
            j = std::min(cuts.size() - 1, j + (j - i < 8 ? 1 : j - i));
        }
    }
    return result;
}

flow::Measurement flow::LayoutObject::fit_rect(Constraints constraints,
                                               const BreakToken& from,
                                               std::vector<Line>* output,
                                               std::vector<LineOrigin>* origins) {
    const auto r = constraints.available;
    const auto start = from.checkpoint;
    const auto cursor = impl->cursors.at(start);
    const auto& tree = impl->root;
    if (start && cursor.block == tree.limit) {
        return {SplitStatus::complete, from, 0};
    }
    const Measurement miss{SplitStatus::no_fit, from, 0};
    if (r.width < impl->profile.size * 3 ||
        (cursor.pinned_width && cursor.pinned_width != r.width)) {
        return miss;
    }

    struct Segment {
        size_t at, local, block;
        const PreparedBody* part;
        bool paused = false;
    };

    std::vector<Segment> segments;
    VBox body;
    int remaining = r.height;
    // Follow the saved container path, then advance through the same groups
    // in reading order. Container exits restore the next group's own insets.
    const auto* resume = &tree;
    for (auto index : from.path()) {
        resume = &resume->children.at(index);
    }
    auto node = impl->states.begin() + static_cast<std::ptrdiff_t>(resume->group_index);
    for (; node != impl->states.end() && remaining >= 0; ++node) {
        // Overflow and forced-break lookahead affect the preceding frame.
        impl->through = std::max(impl->through, node->limit);
        const size_t index = node - impl->states.begin();
        const bool pause = constraints.stop_before && node->first >= *constraints.stop_before;
        const int boundary = std::max(node->boundary, int(pause));
        const bool initial = node->first <= cursor.block;
        const auto* part =
            body.size() && boundary
                ? nullptr
                : impl->measure(index,
                                r.width,
                                initial && cursor.cached_width != r.width ? cursor
                                                                          : Impl::Cursor{});
        if (!part) {
            if (!body.size()) {
                return miss;
            }
            // An unplaceable successor participates in keep/backtracking
            // decisions but cannot consume any space in this frame.
            segments.push_back({body.size(), 0, node->first, nullptr, pause && !node->boundary});
            body.request_break(boundary);
            body.append(Box{{}, r.height + 1, 0, false});
            break;
        }
        if (!part->boxes.size()) {
            continue;
        }
        size_t local = 0;
        if (initial && cursor.cached_width == r.width) {
            local = cursor.cached_row;
        } else if (initial && start) {
            auto pos = std::ranges::find(
                part->starts, cursor.block, [](const auto& entry) { return entry.second; });
            if (pos != part->starts.end()) {
                local = pos->first + cursor.row;
            } else if (cursor.block != node->first) {
                return miss;
            }
        }
        segments.push_back({body.size(), local, node->first, part});
        body.append_window(part->boxes, local, remaining, boundary);
    }
    const size_t first = 0;
    const auto end = body.fit(first, r.height, constraints.relax_keeps && r.height == impl->height);
    if (!end && body.size()) {
        return miss;
    }
    std::vector<PlacedRow> placed;
    std::vector<Line> empty;
    int height = 0;
    if (end != first) {
        height = body.place(output ? *output : empty,
                            first,
                            end,
                            r.x,
                            r.y,
                            r.y + r.height,
                            r.width,
                            nullptr,
                            output != nullptr,
                            origins ? &placed : nullptr) -
                 r.y;
    }
    for (const auto& mark : placed) {
        const auto& segment =
            *std::prev(std::ranges::upper_bound(segments, mark.row, {}, &Segment::at));
        const auto& part = *segment.part;
        const size_t row = segment.local + mark.row - segment.at;
        const auto [first_row, group] = *std::prev(part.starts.upper_bound(row));
        const auto& blocks = impl->view.document().blocks;
        size_t occurrence = group;
        if (!mark.auxiliary && blocks[group].role == Role::table_head &&
            blocks[group].component.command.empty() && group + row - first_row < part.limit) {
            occurrence += row - first_row;
        }
        size_t begin = 0;
        size_t limit = blocks[occurrence].text.size();
        if (is_paragraph(blocks[group]) && !mark.auxiliary) {
            const size_t prefix = part.resume_block == group ? part.resume_byte : 0;
            begin = prefix + part.boxes.source_byte(row);
            for (auto next = row + 1; next < part.boxes.size() && !part.starts.contains(next);
                 ++next) {
                if (auto byte = part.boxes.source_byte(next)) {
                    limit = prefix + byte;
                    break;
                }
            }
        }
        origins->resize(
            mark.limit,
            LineOrigin{occurrence, begin, limit, mark.top, mark.bottom, mark.auxiliary});
    }
    if (end < body.size()) {
        const auto& segment = *std::prev(std::ranges::upper_bound(segments, end, {}, &Segment::at));
        const auto local = segment.local + end - segment.at;
        auto next = segment.part ? impl->locate(*segment.part, local, r.width)
                                 : Impl::Cursor{segment.block};
        if (segment.part && !segment.part->resume_byte) {
            next.cached_width = r.width;
            next.cached_row = local;
        }
        return {body.page_start(end) ? SplitStatus::next_page : SplitStatus::next_region,
                token(impl->checkpoint(next)),
                height,
                body.forced_start(end),
                segment.paused};
    }
    return {SplitStatus::complete, token(impl->checkpoint({tree.limit})), height};
}

flow::Measurement flow::LayoutObject::measure(Constraints space, const BreakToken& from) {
    return fit(space, from, nullptr);
}

flow::LayoutFragment flow::LayoutObject::layout(Constraints space, const BreakToken& from) {
    LayoutFragment fragment{};
    fragment.result = fit(space, from, &fragment.lines, &fragment.bands, &fragment.origins);
    fragment.begin = from.owner ? from : token(0);
    fragment.bounds = space.available;
    fragment.bounds.height = fragment.result.height;
    return fragment;
}

struct flow::MeasuredFlow::Impl {
    std::vector<Region> frames;
    LayoutObject root;

    Impl(const LogicalView& view, Target target, int size, int height)
        : root(view, target, {}, size, height) {}
};

flow::MeasuredFlow::MeasuredFlow(const LogicalView& view,
                                 Target target,
                                 std::span<const Region> frames,
                                 int size) {
    resolve(view.document(), target);
    if (frames.empty() || size < 6 || size > 48) {
        throw Error(ErrorCode::argument, "expected frames and size of 6..48 pt");
    }
    int height = 0;
    for (const auto& frame : frames) {
        const auto r = frame.bounds;
        if (r.width < size * 3 || r.height <= 0 || r.x < 0 || r.y < 0 ||
            r.x > target.width - r.width || r.y > target.height - r.height) {
            throw Error(ErrorCode::argument, "expected rectangles inside target");
        }
        if (!frame.exclusions.empty()) {
            (void)RegionCursor(frame);
        }
        height = std::max(height, r.height);
    }
    impl = std::make_unique<Impl>(view, target, size, height);
    for (const auto& frame : frames) {
        impl->frames.push_back(frame);
    }
}

flow::MeasuredFlow::~MeasuredFlow() = default;

flow::Slice flow::MeasuredFlow::split(size_t start, size_t region) {
    const auto& area = impl->frames.at(region);
    auto fragment =
        impl->root.layout({area.bounds, true, area.exclusions}, impl->root.token(start));
    return {fragment.result.next.checkpoint, fragment.result.status, std::move(fragment.lines)};
}

Layout flow::MeasuredFlow::paginate() {
    return impl->root.paginate({impl->root.impl->height, [&](size_t, Position) {
                                    return impl->frames;
                                }});
}

void flow::LayoutObject::revise(const LogicalView& view) {
    if (!impl->whole) {
        throw Error(ErrorCode::argument, "revise requires a whole view");
    }
    LayoutObject fresh(
        view, impl->profile.target, {}, impl->profile.size, impl->height, impl->containers);
    auto& old = *impl;
    auto& next = *fresh.impl;
    const auto& a = old.view.document();
    const auto& b = next.view.document();
    if (a.article != b.article || a.fonts != b.fonts || old.profile != next.profile ||
        (a.article && a.blocks.front().appearance != b.blocks.front().appearance)) {
        impl.swap(fresh.impl);
        return;
    }
    // Only exact, structurally equal measurements are transferable. Dirty
    // ranges include the complete owning group, even for an edited footnote.
    std::vector<size_t> dirty(a.blocks.size() + 1, 1);
    dirty[0] = 0;
    auto previous = old.states.begin();
    for (auto& state : next.states) {
        while (previous != old.states.end() && previous->first < state.first) {
            ++previous;
        }
        if (previous == old.states.end()) {
            break;
        }
        auto& source = *previous;
        if (source.first != state.first || source.limit != state.limit ||
            source.left != state.left || source.right != state.right ||
            source.boundary != state.boundary || source.notes.size() != state.notes.size()) {
            continue;
        }
        if (!std::equal(a.blocks.begin() + static_cast<std::ptrdiff_t>(state.first),
                        a.blocks.begin() + static_cast<std::ptrdiff_t>(state.limit),
                        b.blocks.begin() + static_cast<std::ptrdiff_t>(state.first))) {
            continue;
        }
        if (!std::ranges::equal(source.notes, state.notes, [](const auto& x, const auto& y) {
                return x.first == y.first && *x.second == *y.second;
            })) {
            continue;
        }
        std::fill(dirty.begin() + static_cast<std::ptrdiff_t>(state.first) + 1,
                  dirty.begin() + static_cast<std::ptrdiff_t>(state.limit) + 1,
                  0);
        if (!source.widths.empty()) {
            ++next.counters.transferred_groups;
            state.widths = std::move(source.widths);
        }
    }
    std::partial_sum(dirty.begin(), dirty.end(), dirty.begin());
    next.plans = std::move(old.plans);
    for (auto& plan : next.plans) {
        if (!plan.valid) {
            continue;
        }
        const bool reaches_end =
            plan.status == SplitStatus::complete || plan.through == a.blocks.size();
        if ((reaches_end && a.blocks.size() != b.blocks.size()) || plan.through > b.blocks.size() ||
            plan.input.block > plan.through || dirty[plan.through] != dirty[plan.input.block]) {
            plan.valid = false;
            plan.lines.clear();
        }
    }
    impl.swap(fresh.impl);
}

Layout flow::LayoutObject::paginate(const RegionProvider& provider) {
    return paginate_impl(provider, false);
}

Layout flow::LayoutObject::reflow(const RegionProvider& provider) {
    return paginate_impl(provider, true);
}

Layout flow::LayoutObject::paginate_impl(const RegionProvider& provider, bool retain) {
    if (!impl->whole || provider.max_height != impl->height) {
        throw Error(ErrorCode::argument, "expected whole view and matching fresh frame height");
    }
    Layout out = article_base(impl->view.document(), impl->profile);
    auto cursor = start();
    auto& stats = impl->counters;
    stats.reused_frames = stats.computed_frames = 0;
    std::vector<Impl::FramePlan> plans;
    schedule(
        out,
        provider,
        true,
        impl->profile.size,
        [&] { return cursor.position(); },
        [&](const Region& region, std::vector<Line>& lines) {
            const auto input = impl->cursors[cursor.checkpoint];
            if (retain && plans.size() < impl->plans.size()) {
                auto& plan = impl->plans[plans.size()];
                if (plan.valid && input == plan.input && region.bounds == plan.region.bounds &&
                    region.exclusions == plan.region.exclusions) {
                    lines.insert(lines.end(), plan.lines.begin(), plan.lines.end());
                    if (plan.status != SplitStatus::no_fit) {
                        cursor = token(impl->checkpoint(plan.output));
                    }
                    ++stats.reused_frames;
                    Impl::FramePlan invalid{};
                    invalid.valid = false;
                    plans.push_back(std::exchange(plan, std::move(invalid)));
                    return plans.back().status;
                }
            }
            const auto first = lines.size();
            impl->through = input.block;
            auto result = fit({region.bounds, true, region.exclusions}, cursor, &lines);
            cursor = result.next;
            ++stats.computed_frames;
            if (retain) {
                plans.push_back(
                    {input,
                     impl->cursors[cursor.checkpoint],
                     region,
                     impl->through,
                     result.status,
                     {lines.begin() + static_cast<std::ptrdiff_t>(first), lines.end()}});
            }
            return result.status;
        });
    if (retain) {
        impl->plans = std::move(plans);
    }
    finish_story(out);
    return out;
}

} // namespace typiset
