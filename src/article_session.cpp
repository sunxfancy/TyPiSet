#include <typiset/error.hpp>
#include "measurements.hpp"
#include <typiset/article_session.hpp>
#include "article_layout.hpp"

namespace typiset {
struct ArticleSession::Impl {
    explicit Impl(size_t budget) : cache(budget) {}

    Document article;
    flow::Measurements cache;
};

ArticleSession::ArticleSession(Document article, size_t budget)
    : impl(std::make_unique<Impl>(budget)) {
    validate(article);
    if (!article.article) {
        throw Error(ErrorCode::argument, "expected compiled article");
    }
    impl->article = std::move(article);
}

ArticleSession::~ArticleSession() = default;
ArticleSession::ArticleSession(ArticleSession&&) noexcept = default;
ArticleSession& ArticleSession::operator=(ArticleSession&&) noexcept = default;

const Document& ArticleSession::document() const& {
    return impl->article;
}

void ArticleSession::replace_paragraph(size_t index, Block paragraph) {
    if (index >= impl->article.blocks.size()) {
        throw Error(ErrorCode::range, "article block out of range");
    }
    auto& block = impl->article.blocks[index];
    if (!flow::is_paragraph(block) || !flow::is_paragraph(paragraph) ||
        block.component.anchor != paragraph.component.anchor) {
        throw Error(ErrorCode::argument, "expected a paragraph with unchanged anchor");
    }
    std::swap(block, paragraph);
    try {
        validate(impl->article);
    } catch (...) {
        std::swap(block, paragraph);
        throw;
    }
    impl->cache.erase(index);
}

Layout ArticleSession::reflow(Target target) {
    auto& cache = impl->cache;
    const auto profile = resolve(impl->article, target);
    cache.begin(target);
    auto result = compose_article(impl->article, profile, &cache);
    cache.finish();
    return result;
}

size_t ArticleSession::reused_page_plans() const {
    return impl->cache.pagination().reused;
}

size_t ArticleSession::computed_page_plans() const {
    return impl->cache.pagination().computed;
}

size_t ArticleSession::reused_paragraphs() const {
    return impl->cache.reused();
}
} // namespace typiset
