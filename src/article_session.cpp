#include <typiset/article_session.hpp>
#include "article_layout.hpp"

namespace typiset {
struct ArticleSession::Impl {
    Document article;
    flow::Measurements cache;
};

ArticleSession::ArticleSession(Document article, size_t budget) : impl(std::make_unique<Impl>()) {
    validate(article);
    if (!article.article) {
        throw std::invalid_argument("expected compiled article");
    }
    impl->article = std::move(article);
    impl->cache.budget = budget;
}

ArticleSession::~ArticleSession() = default;
ArticleSession::ArticleSession(ArticleSession&&) noexcept = default;
ArticleSession& ArticleSession::operator=(ArticleSession&&) noexcept = default;

const Document& ArticleSession::document() const {
    return impl->article;
}

void ArticleSession::replace_paragraph(size_t index, Block paragraph) {
    auto& block = impl->article.blocks.at(index);
    if (!flow::is_paragraph(block) || !flow::is_paragraph(paragraph) ||
        block.component.anchor != paragraph.component.anchor) {
        throw std::invalid_argument("expected a paragraph with unchanged anchor");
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
    if (cache.target != target) {
        cache.entries.clear();
        cache.pagination.sections.clear();
        cache.retained = 0;
        cache.target = target;
    }
    cache.reused = 0;
    cache.pagination.begin(cache.budget / 4);
    auto result = compose_article(impl->article, profile, &cache);
    auto& plans = cache.pagination.sections;
    plans.erase(plans.lower_bound(cache.pagination.next), plans.end());
    return result;
}

size_t ArticleSession::reused_page_plans() const {
    return impl->cache.pagination.reused;
}

size_t ArticleSession::computed_page_plans() const {
    return impl->cache.pagination.computed;
}

size_t ArticleSession::reused_paragraphs() const {
    return impl->cache.reused;
}
} // namespace typiset
