#pragma once
#include <typiset/error.hpp>
#include <typiset/flow.hpp>
#include <functional>
#include <stdexcept>

namespace typiset::flow {
// Both text and rich adapters return the same four scheduling outcomes.
// A page without progress is a terminal overflow, even for dynamic providers.
template <class PositionOf, class Fill>
void schedule(Layout& out,
              const RegionProvider& provider,
              bool rich,
              int size,
              PositionOf position,
              Fill fill) {
    if (!provider.page || provider.max_height <= 0 || provider.max_height > out.target.height) {
        throw Error(ErrorCode::argument, "invalid region provider");
    }
    out.pages.clear();
    for (size_t page = 0;; ++page) {
        auto frames = provider.page(page, position());
        if (frames.empty()) {
            throw Error(ErrorCode::argument, "empty flow template");
        }
        for (const auto& frame : frames) {
            const auto r = frame.bounds;
            if (r.width <= 0 || r.height <= 0 || r.height > provider.max_height || r.x < 0 ||
                r.y < 0 || r.x > out.target.width - r.width || r.y > out.target.height - r.height ||
                (rich && r.width < size * 3)) {
                throw Error(ErrorCode::argument, "invalid region for flow");
            }
            if (!frame.exclusions.empty()) {
                (void)RegionCursor(frame);
            }
        }
        auto& lines = out.pages.emplace_back();
        bool advanced = false;
        for (auto& frame : frames) {
            const auto status = fill(std::move(frame), lines);
            if (status == SplitStatus::complete) {
                return;
            }
            advanced |= status != SplitStatus::no_fit;
            if (status == SplitStatus::next_page) {
                break;
            }
        }
        if (!advanced) {
            throw Error(ErrorCode::layout, "no region fits remaining content");
        }
    }
}

void finish_story(Layout&);
using FragmentSink = std::function<bool(TextFragment)>;
bool fill_shaped(const Block& block,
                 const std::vector<FontResource>& fonts,
                 Position& cursor,
                 BlockRef ref,
                 RegionCursor& area,
                 int base,
                 std::shared_ptr<const ShapedParagraph>& cache,
                 const FragmentSink& emit);
} // namespace typiset::flow
