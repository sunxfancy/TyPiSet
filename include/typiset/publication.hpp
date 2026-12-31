#pragma once
#include <typiset/book.hpp>
#include <functional>
#include <typiset/structure.hpp>

namespace typiset {
// Postorder shelf indices. The final shelf is the root.
struct Shelf {
    std::vector<unsigned> documents, children;
};

struct PassageSource {
    ContentRef origin;
    std::string file, ranges; // triples of exclusive byte end, line and exact flag
};

struct SearchHit {
    ContentRef ref;
    unsigned begin, end;
};

// Input order is preserved.
struct PublicationEntry {
    std::string document, revision;
};

std::string encode_publication(std::span<const DocumentSnapshot> snapshots);

// Nested shelves with a unique revision table in first-seen order. Equal identities require identical source frames.
// Counters include directory decoding and compressed frame reads.
struct MergeResult {
    std::string bytes;
    BookIO stats;
};

MergeResult merge_publications(std::span<const std::filesystem::path> paths);

class PublicationReader {
    struct Impl;
    std::unique_ptr<Impl> impl;

  public:
    explicit PublicationReader(const std::filesystem::path& path);
    ~PublicationReader();
    PublicationReader(PublicationReader&&) noexcept;
    PublicationReader& operator=(PublicationReader&&) noexcept;
    std::span<const PublicationEntry> entries() const&;
    std::span<const PublicationEntry> entries() const&& = delete;
    BookIO stats() const;
    std::span<const Shelf> shelves() const&;
    std::span<const Shelf> shelves() const&& = delete;
    // Visit every hit in revision and source order until the callback returns false.
    // Empty scope searches all entries. Otherwise search the union of shelf subtrees.
    void visit_hits(std::string_view query,
                    const std::function<bool(const SearchHit&)>& visit,
                    std::span<const unsigned> scope = {});
    std::vector<SearchHit>
    search(std::string_view query, size_t limit = 1000, std::span<const unsigned> scope = {});
    std::vector<FontResource> fonts(const PublicationEntry& entry);
    PassageSource source(const ContentRef& ref);
    Block block(const ContentRef& ref);
    // Reads the key table only. The block position is local to this revision.
    size_t locate(const ContentRef& ref);
    DocumentSnapshot load(const PublicationEntry& entry);
};
} // namespace typiset
