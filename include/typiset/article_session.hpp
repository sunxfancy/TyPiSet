#pragma once
#include <typiset/typiset.hpp>
#include <memory>

namespace typiset {
// Editor session over a compiled article. A replacement is one already lowered
// paragraph. Changing the tree, resources or numbering requires a fresh session.
class ArticleSession {
    struct Impl;
    std::unique_ptr<Impl> impl;

  public:
    explicit ArticleSession(Document article, std::size_t cacheBytes = 8 * 1024 * 1024);
    ~ArticleSession();
    ArticleSession(ArticleSession&&) noexcept;
    ArticleSession& operator=(ArticleSession&&) noexcept;
    const Document& document() const;
    void replace_paragraph(std::size_t index, Block paragraph);
    Layout reflow(Target);
    std::size_t reused_paragraphs() const;
};
} // namespace typiset
