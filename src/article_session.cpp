#include <list>
#include <typiset/error.hpp>
#include "measurements.hpp"
#include <typiset/article_session.hpp>
#include "article_layout.hpp"

namespace typiset {
struct ArticleSession::Impl {
    Document article;
    std::list<flow::Measurements> caches;
    size_t capacity = 1;
    size_t per_target = 0;

    flow::Measurements& select(Target target) {
        auto hit = std::find_if(caches.begin(), caches.end(), [&](const flow::Measurements& entry) {
            return entry.target() == target;
        });
        if (hit != caches.end()) {
            caches.splice(caches.begin(), caches, hit);
        } else {
            if (caches.size() == capacity) {
                caches.pop_back();
            }
            caches.emplace_front(per_target);
        }
        return caches.front();
    }
};

ArticleSession::ArticleSession(Document article, size_t budget)
    : ArticleSession(std::move(article), budget, 1) {}

ArticleSession::ArticleSession(Document article, size_t budget, size_t target_capacity)
    : impl(std::make_unique<Impl>()) {
    if (!target_capacity) {
        throw Error(ErrorCode::argument, "expected a positive target capacity");
    }
    validate(article);
    if (!article.article) {
        throw Error(ErrorCode::argument, "expected compiled article");
    }
    impl->article = std::move(article);
    impl->capacity = target_capacity;
    impl->per_target = budget / target_capacity;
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
    if (block == paragraph) {
        return;
    }
    std::swap(block, paragraph);
    try {
        validate(impl->article);
    } catch (...) {
        std::swap(block, paragraph);
        throw;
    }
    for (auto& cache : impl->caches) {
        cache.erase(index);
    }
}

void ArticleSession::clear_cache() {
    impl->caches.clear();
}

void ArticleSession::update_document(Document article) {
    validate(article);
    if (!article.article) {
        throw Error(ErrorCode::argument, "expected compiled article");
    }
    const auto& before = impl->article.blocks;
    const auto& after = article.blocks;
    if (impl->article.fonts != article.fonts) {
        clear_cache();
    } else {
        // Match the shifted suffix first, then independent edits at fixed indices.
        size_t left = before.size();
        size_t right = after.size();
        while (left && right && before[left - 1] == after[right - 1]) {
            --left;
            --right;
        }
        for (auto& cache : impl->caches) {
            cache.update(before, after, left, right);
        }
    }
    impl->article = std::move(article);
}

Layout ArticleSession::reflow(Target target) {
    const auto profile = resolve(impl->article, target);
    auto& cache = impl->select(target);
    cache.begin(target);
    auto result = compose_article(impl->article, profile, &cache);
    cache.finish();
    return result;
}

size_t ArticleSession::reused_page_plans() const {
    return impl->caches.empty() ? 0 : impl->caches.front().pagination().reused;
}

size_t ArticleSession::computed_page_plans() const {
    return impl->caches.empty() ? 0 : impl->caches.front().pagination().computed;
}

size_t ArticleSession::reused_paragraphs() const {
    return impl->caches.empty() ? 0 : impl->caches.front().reused();
}
} // namespace typiset
