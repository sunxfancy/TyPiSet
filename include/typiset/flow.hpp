#pragma once
#include <typiset/view.hpp>
#include <optional>
#include <functional>
#include <memory>

namespace typiset::flow {
// Absolute point coordinates. All edges and line bands are half-open.
struct Rect {
    int x, y, width, height;
    bool operator==(const Rect&) const = default;
};

struct Point {
    int x, y;
};

struct Region {
    Rect bounds;
    std::vector<Rect> exclusions;
    // Simple polygon in absolute coordinates. Round outward for exclusion,
    // inward for clipping. The closing edge is implicit.
    void exclude_polygon(std::span<const Point> vertices);
    void clip_polygon(std::span<const Point> vertices);
    void exclude_ellipse(Rect bounds);
    // One byte per point in row-major order. Nonzero cells block text.
    void exclude_mask(Rect bounds, std::span<const unsigned char> mask);
};

// Convenience template. Remainder points stay at the trailing edge so all
// generated measures are equal. The caller may reorder or edit any region.
std::vector<Region> columns(const Region& area, int count, int gap = 16);

// A probe never consumes space. Re-probe with the actual line height before
// committing when shaping or an inline object changes the measured band.
class RegionCursor {
    Region region;
    int y;
    Rect widest(int top, int height, int& next) const;

  public:
    explicit RegionCursor(Region area);

    void exclude(Rect obstacle);

    int bottom() const {
        return y;
    }

    // Widest free horizontal interval over this exact vertical band.
    Rect band(int top, int height) const;
    std::optional<Rect> probe(int height, int minimum_width, int gap = 0) const;
    std::optional<Rect> take(int height, int minimum_width, int gap = 0);
};

struct Position {
    size_t occurrence = 0, byte = 0;
    bool operator==(const Position&) const = default;
};

// Requested once per page, starting at zero. Position is the next source
// occurrence and byte, not a resumable token. max_height bounds all frames.
struct RegionProvider {
    int max_height;
    std::function<std::vector<Region>(size_t, Position)> page;
};

struct ShapedParagraph;

// Copy a flow to checkpoint its position. Each fill starts a fresh frame.
// An empty result with !done() means the next line did not fit.
class TextFlow {
    LogicalView view;
    int size;
    Position next;
    std::shared_ptr<const ShapedParagraph> shaped;

  public:
    explicit TextFlow(LogicalView source, int base_size = 12);

    Position position() const {
        return next;
    }

    bool done() const {
        return next.occurrence == view.size();
    }

    std::vector<TextFragment> fill(Region area);
};

// Resolve references in dependency order. Offsets are minimum distances in points.
enum class AnchorEdge { first_top, last_bottom };

struct Anchor {
    size_t story, occurrence;
    AnchorEdge edge = AnchorEdge::first_top;
    int offset = 0;
};

struct SyncPoint {
    struct Member {
        size_t story, occurrence;
    };

    std::vector<Member> members;
};
enum class Side { left, right };

struct Float {
    size_t occurrence;
    Raster image;
    int width, height;
    Side side = Side::left;
    int padding = 0;
};

struct Story {
    LogicalView view;
    std::vector<Region> regions;
    int size = 12;
    std::optional<Anchor> start;
    std::vector<Float> floats;
};

// Same page and line indices as layout.pages. Floating images point to their
// anchor occurrence and use an empty byte range.
struct Fragment {
    size_t story, region, occurrence;
    BlockRef origin;
    size_t begin, end;
    int top, bottom;
    std::optional<size_t> floating;
    bool auxiliary = false;
};

struct Composition {
    Layout layout;
    std::vector<std::vector<Fragment>> fragments;
};

Composition
compose(Target target, std::span<const Story> stories, std::span<const SyncPoint> sync = {});

// Rich content in ordered rectangles. Resume with the previous slice's end, starting
// at zero. A failed fit leaves the cursor unchanged. Checkpoints are opaque and local to
// this measurement. Only paginate finalizes document-wide return links.
enum class SplitStatus { no_fit, next_region, next_page, complete };

// Absolute available space. Keeps may only be relaxed in a fresh full-height frame.
struct Constraints {
    Rect available;
    bool relax_keeps = true;
    // Borrowed for the duration of the layout or measurement call.
    std::span<const Rect> exclusions{};
    // Pause before this group so a synchronized story can catch up.
    std::optional<size_t> stop_before;
};

// A default token starts an object. All other tokens belong to one object,
// independent of the frame position. A row is local to a composite block.
class BreakToken {
    friend class LayoutObject;
    friend class MeasuredFlow;

    struct Identity {};

    std::shared_ptr<const Identity> owner;
    size_t checkpoint = 0;
    Position source{};
    size_t row = 0;
    std::vector<size_t> indices;

  public:
    Position position() const {
        return source;
    }

    // Child indices from the root to the resumable group. A completed
    // token has an empty path. Bytes and subrows locate content inside it.
    std::span<const size_t> path() const& {
        return indices;
    }

    std::span<const size_t> path() const&& = delete;

    size_t subrow() const {
        return row;
    }

    bool operator==(const BreakToken&) const = default;
};

struct Measurement {
    SplitStatus status;
    BreakToken next;
    int height;
    bool forced = false;
    bool paused = false;
};

// The source interval is half-open. Bounds reserve the full measure, including
// bottom notes and floats. Lines use the same absolute coordinates.
struct FragmentBand {
    Rect bounds;
    size_t first_line, limit;
};

// Auxiliary marks (repeated heads, note separators and notes) map to
// the owning group or citation. They do not create another anchor.
struct LineOrigin {
    size_t occurrence, begin, end;
    int top, bottom;
    bool auxiliary;
};

struct LayoutFragment {
    BreakToken begin;
    Measurement result;
    Rect bounds;
    std::vector<Line> lines;
    std::vector<FragmentBand> bands;
    std::vector<LineOrigin> origins;
};

// Ordered half-open source ranges. Containers nest whole measurement
// groups, leaving uncovered siblings in their original reading order.
struct Container {
    size_t first, limit;
    int left = 0, right = 0;
    std::vector<Container> children;
};

enum class NodeKind { root, container, group, source };

struct LayoutNode {
    size_t first = 0, limit = 0;
    std::vector<LayoutNode> children;
    NodeKind kind = NodeKind::group;
    int left = 0, right = 0;
    size_t group_index = 0; // Reading-order index for NodeKind::group.
};

struct LayoutStats {
    size_t measurements = 0, cache_hits = 0, rejected = 0;
    size_t transferred_groups = 0, reused_frames = 0, computed_frames = 0;
};

class LayoutObject {
    friend class MeasuredFlow;
    struct Impl;
    std::unique_ptr<Impl> impl;
    BreakToken token(size_t checkpoint) const;
    Layout paginate_impl(const RegionProvider&, bool retain);
    Measurement fit(Constraints,
                    const BreakToken&,
                    std::vector<Line>* output,
                    std::vector<FragmentBand>* bands = nullptr,
                    std::vector<LineOrigin>* origins = nullptr);
    Measurement fit_rect(Constraints,
                         const BreakToken&,
                         std::vector<Line>* output,
                         std::vector<LineOrigin>* origins);

  public:
    // Without a block the object is the full original view. A table head
    // includes its rows. The maximum frame height defaults to target.height.
    LayoutObject(const LogicalView&,
                 Target,
                 std::optional<size_t> block = {},
                 int size = 12,
                 int max_height = 0,
                 std::span<const Container> containers = {});
    ~LayoutObject();
    LayoutObject(LayoutObject&&) noexcept;
    LayoutObject& operator=(LayoutObject&&) noexcept;

    const LayoutNode& tree() const&;
    const LayoutNode& tree() const&& = delete;
    LayoutStats stats() const;
    // Whole-view objects only. Uses this object's measurement cache.
    Layout paginate(const RegionProvider& provider);
    // Opt in to retaining frame output across edits. revise() installs a
    // validated snapshot and invalidates old break tokens, including start().
    Layout reflow(const RegionProvider& provider);
    void revise(const LogicalView& view);

    BreakToken start() const {
        return token(0);
    }

    Measurement measure(Constraints, const BreakToken& = {});
    LayoutFragment layout(Constraints, const BreakToken& = {});
};

struct Slice {
    size_t end;
    SplitStatus status;
    std::vector<Line> lines;
};

class MeasuredFlow {
    struct Impl;
    std::unique_ptr<Impl> impl;

  public:
    MeasuredFlow(const LogicalView&, Target, std::span<const Region>, int size = 12);
    ~MeasuredFlow();
    Slice split(size_t start, size_t region);
    Layout paginate();
};

// Repeat the ordered template until the view is exhausted. A page with no
// progress is an error. Frames share page coordinates but not vertical state.
Layout
paginate(const LogicalView& view, Target target, std::span<const Region> frames, int size = 12);
Layout
paginate(const LogicalView& view, Target target, const RegionProvider& provider, int size = 12);
} // namespace typiset::flow
