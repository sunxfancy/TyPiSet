#include "measurements.hpp"

namespace typiset::flow {
void Measurements::begin(Target target) {
    if (target_ != target) {
        entries_.clear();
        pagination_.sections.clear();
        retained_ = 0;
        target_ = target;
    }
    reused_ = 0;
    pagination_.begin(budget_ / 4);
}

void Measurements::finish() {
    auto& plans = pagination_.sections;
    plans.erase(plans.lower_bound(pagination_.next), plans.end());
}

const std::vector<Box>* Measurements::lookup(size_t index, MeasureContext context) {
    const auto it = entries_.find(index);
    if (it == entries_.end()) {
        return nullptr;
    }
    if (it->second.context != context) {
        erase(index);
        return nullptr;
    }
    ++reused_;
    return &it->second.lines;
}

void Measurements::erase(size_t index) {
    if (auto it = entries_.find(index); it != entries_.end()) {
        retained_ -= it->second.bytes;
        entries_.erase(it);
    }
}

void Measurements::remember(size_t index,
                            MeasureContext context,
                            const std::vector<flow::Box>& rows) {
    // Count logical payload including shaped runs, outlines and links.
    size_t bytes = sizeof(MeasuredParagraph) + sizeof(flow::Box) * rows.size();
    for (const auto& row : rows) {
        if (!row.children.empty()) {
            return;
        }
        const auto& l = row.line;
        bytes += l.text.size() + l.anchor.size() + l.heading_text.size() + l.image.rgb.size();
        for (const auto& run : l.runs) {
            bytes += sizeof(Run) + run.content.size() + run.math_source.size();
        }
        for (const auto& link : l.links) {
            bytes += sizeof(LinkArea) + link.target.size();
        }
        if (bytes > paragraph_budget() - retained_) {
            return;
        }
    }
    if (bytes <= paragraph_budget() - retained_ &&
        entries_.emplace(index, MeasuredParagraph{context, rows, bytes}).second) {
        retained_ += bytes;
    }
}

void Measurements::update(const std::vector<Block>& before,
                          const std::vector<Block>& after,
                          size_t left,
                          size_t right) {
    if (left == right) {
        // No index shift. Leave the unchanged suffix in place.
        auto it = entries_.begin();
        while (it != entries_.end() && it->first < left) {
            const auto index = it->first;
            ++it;
            if (before[index] != after[index]) {
                erase(index);
            }
        }
        return;
    }
    decltype(entries_) kept;
    while (!entries_.empty()) {
        auto node = entries_.extract(entries_.begin());
        const auto index = node.key();
        if (index >= left) {
            node.key() = right + (index - left);
        } else if (index >= right || before[index] != after[index]) {
            retained_ -= node.mapped().bytes;
            continue;
        }
        kept.insert(kept.end(), std::move(node));
    }
    entries_.swap(kept);
}
} // namespace typiset::flow
