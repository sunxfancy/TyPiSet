#pragma once
#include <typiset/publication.hpp>

namespace typiset {
enum class ReadingMode { topic, compare, evidence };

struct MatchRange {
    unsigned begin, end;
};

struct Passage {
    ContentRef ref;
    size_t source;
    Block block;
    std::vector<MatchRange> matches;
};

// One pinned result set supports all three projections after the reader closes.
struct ReadingRow {
    std::string name;
    std::vector<size_t> passages;
};

class QueryView {
    std::vector<std::pair<size_t, size_t>> precedence;
    std::vector<std::string> groups;
    std::vector<std::string> annotations;
    std::vector<Passage> selected;
    std::vector<std::vector<FontResource>> resources;

  public:
    std::string annotation(size_t i) const {
        return annotations.empty() ? "" : annotations.at(i);
    }

    std::vector<ReadingRow> rows(ReadingMode mode) const;
    explicit QueryView(const class PlannedView& plan);
    QueryView(PublicationReader& reader, std::string_view query);

    std::span<const Passage> passages() const& {
        return selected;
    }

    std::span<const Passage> passages() const&& = delete;

    const auto& fonts() const& {
        return resources;
    }

    void fonts() const&& = delete;
};

enum class TraceDepth { revision, block, line };

// Empty node means revision only. A byte offset requires a node.
struct ReadingPosition {
    ContentRef ref;
    std::optional<size_t> byte;
};

struct ReadingLocation {
    size_t page, line; // Zero-based. Continuous flow uses page zero.
    int top;
};

// One origin per placed line. Passage indexes QueryView::passages().
struct ReadingOrigin {
    size_t row, passage;
    bool label;
    int top, bottom;
    std::shared_ptr<const ContentRef> ref;
    size_t begin, end; // Logical UTF-8 interval up to the next line start.

    // Generated labels have no source position.
    std::optional<ReadingPosition> capture(TraceDepth depth = TraceDepth::line) const;
};

struct ReadingPages {
    Layout layout;
    std::vector<std::vector<ReadingOrigin>> origins;

    std::optional<ReadingLocation> restore(const ReadingPosition&) const;
};

struct ReadingFlow {
    int width, height;
    std::vector<Line> lines;
    std::vector<ReadingOrigin> origins;
    std::vector<FontResource> fonts;

    std::optional<ReadingLocation> restore(const ReadingPosition&) const;
};

size_t reading_columns(const QueryView&, ReadingMode, ContinuousRequest);
ReadingPages paginate(const QueryView&, ReadingMode, Target);
ReadingFlow continuous(const QueryView&, ReadingMode, ContinuousRequest);
} // namespace typiset
