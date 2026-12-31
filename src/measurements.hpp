#pragma once
#include "pagination_memo.hpp"
#include "article_layout.hpp"
#include <optional>

namespace typiset::flow {
class Measurements {
  public:
    explicit Measurements(size_t budget) : budget_(budget) {}

    std::optional<Target> target() const {
        return target_;
    }

    void update(const std::vector<Block>& before,
                const std::vector<Block>& after,
                size_t left,
                size_t right);
    void begin(Target target);
    void finish();
    void erase(size_t index);
    const std::vector<Box>* lookup(size_t index, MeasureContext context);
    void remember(size_t index, MeasureContext context, const std::vector<Box>& rows);

    bool enabled() const {
        return budget_ != 0;
    }

    size_t reused() const {
        return reused_;
    }

    PaginationMemo& pagination() {
        return pagination_;
    }

  private:
    struct MeasuredParagraph {
        MeasureContext context;
        std::vector<Box> lines;
        size_t bytes;
    };

    size_t paragraph_budget() const {
        return budget_ - budget_ / 4;
    }

    size_t budget_;
    size_t retained_ = 0;
    size_t reused_ = 0;
    std::optional<Target> target_;
    std::map<size_t, MeasuredParagraph> entries_;
    PaginationMemo pagination_;
};
} // namespace typiset::flow
