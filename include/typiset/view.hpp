#pragma once
#include <span>
#include <typiset/typiset.hpp>

namespace typiset {
struct BlockRef {
    size_t source, block;
};

// A view owns its immutable sources. Occurrence numbers are positions in this
// view, while block indices refer to this snapshot only (not persistent IDs).
class LogicalView {
    std::vector<std::shared_ptr<const Document>> sources;
    std::vector<BlockRef> order;
    LogicalView reorder(std::vector<BlockRef> blocks) const;

  public:
    explicit LogicalView(Document document);
    // Select by source block, including repeated occurrences. Plain text only.
    LogicalView select(const std::vector<size_t>& blocks) const;

    // Index the current view, retaining source numbers and the pagination profile.
    LogicalView select_occurrences(const std::vector<size_t>& positions) const;

    // Sources are original snapshots. Source zero supplies the pagination profile.
    static LogicalView compose(const std::vector<LogicalView>& inputs,
                               std::vector<BlockRef> blocks);
    BlockRef origin(size_t occurrence) const;

    const Document& document(size_t source = 0) const& {
        if (source >= sources.size()) {
            throw Error(ErrorCode::range, "view source out of range");
        }
        return *sources[source];
    }

    const Document& document(size_t = 0) const&& = delete;

    bool original() const {
        return order.empty();
    }

    size_t size() const {
        return original() ? document().blocks.size() : order.size();
    }

    size_t source_block(size_t occurrence) const;
};

struct ContinuousRequest {
    int width;
    int margin = 12;
    int size = 12;
};

struct TextFragment {
    size_t occurrence, block;
    size_t begin, end; // Half-open byte range of visible text in the source block.
    int top, bottom;
    Line line;
    size_t source = 0;
};

struct ContinuousLayout {
    int width, height;
    std::vector<TextFragment> fragments;
    // Half-open viewport in points. The span borrows this result.
    std::span<const TextFragment> visible(int top, int bottom) const&;
    std::span<const TextFragment> visible(int, int) const&& = delete;
};

Layout paginate(const LogicalView& view, Target target);
ContinuousLayout continuous(const LogicalView& view, ContinuousRequest request);
// Scan from the start, retaining only intersecting lines. Stop at bottom.
std::vector<TextFragment>
viewport(const LogicalView& view, ContinuousRequest request, int top, int bottom);
} // namespace typiset
