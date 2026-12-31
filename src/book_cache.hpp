#pragma once
#include "frame_cache.hpp"
#include <typiset/article_session.hpp>
#include <optional>

namespace typiset {
struct BookCache {
    FrameCache frames;
    std::optional<ArticleSession> session;
    std::size_t target_count = 0;
    std::size_t reused_measurements = 0;
    std::size_t reused_plans = 0;
};

std::string incremental_book(const DocumentIR&, Document, std::vector<Target>,
                             std::string, std::string, BookCache&);
} // namespace typiset
