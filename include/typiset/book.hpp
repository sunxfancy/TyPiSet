#pragma once
#include <typiset/typiset.hpp>
#include <cstdint>
#include <memory>
#include <string_view>

namespace typiset {
struct PageIndex {
    Target target;
    unsigned pages;
};

struct BookIO {
    uint64_t bytes_read = 0, bytes_expanded = 0, chunks = 0, page_hits = 0;
    // Current display-list payloads only, excluding fonts and caller-owned layouts.
    size_t cached_pages = 0, cached_page_bytes = 0;
};

// v17 and legacy v15 preserve the build snapshot and a reflowable document. Indexed targets
// additionally have independent page display lists. Page numbers start at 1.
void validate_ir(const DocumentIR&);

struct BookOptions {
    std::vector<Target> targets;
    std::string document_id;
    std::string revision;
};

std::string encode_book(const DocumentIR& ir, const Document& document, BookOptions options = {});
std::string encode_book(const Compilation& snapshot, BookOptions options = {});
// Supply at least 12 bytes to distinguish the chunk count from a document flag.
bool is_book(std::string_view prefix);

class BookReader {
    struct Impl;
    std::unique_ptr<Impl> impl;

  public:
    explicit BookReader(const std::filesystem::path&);
    ~BookReader();
    BookReader(BookReader&&) noexcept;
    BookReader& operator=(BookReader&&) noexcept;
    std::vector<PageIndex> indexes() const;
    BookIO stats() const;
    unsigned node_count() const;
    unsigned flow_count() const;
    XmlNode node(NodeId);
    FlowLine flow_line(unsigned index);
    DocumentIR ir();
    Document document();
    // Per reader, up to 32 page records. Zero disables retention.
    void set_page_cache_bytes(size_t bytes);
    Layout page(Target, unsigned number);
    // Same page with immutable font resources shared across visits.
    Layout shared_page(Target, unsigned number);
};
} // namespace typiset
