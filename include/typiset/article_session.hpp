#pragma once
#include <typiset/typiset.hpp>
#include <memory>

namespace typiset {
// Editor session over a compiled article. A replacement is one already lowered
// paragraph. Submit a new compiled article for structural or resource changes.
class ArticleSession {
    struct Impl;
    std::unique_ptr<Impl> impl;

  public:
    explicit ArticleSession(Document article, std::size_t cache_bytes = 8 * 1024 * 1024);
    // Split one budget across the most recently used output sizes.
    ArticleSession(Document article, std::size_t cache_bytes, std::size_t target_capacity);
    ~ArticleSession();
    ArticleSession(ArticleSession&&) noexcept;
    ArticleSession& operator=(ArticleSession&&) noexcept;
    const Document& document() const&;
    const Document& document() const&& = delete;
    void replace_paragraph(std::size_t index, Block paragraph);
    void update_document(Document article);
    void clear_cache();
    Layout reflow(Target);
    std::size_t reused_paragraphs() const;
    // A full-width object starts a new flow, possibly on the same physical page.
    std::size_t reused_page_plans() const;
    std::size_t computed_page_plans() const;
};
} // namespace typiset
