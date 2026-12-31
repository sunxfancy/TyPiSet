#pragma once
#include <typiset/typiset.hpp>
#include <functional>

namespace typiset::search {
// Stored in TYPSNAP2. Only a negative result can skip a segment read.
inline constexpr size_t kFilterBytes = 256;
inline constexpr size_t kMaxHits = 100'000;

struct Segment {
    std::string filter;
    std::string index;
};

Segment build(const Document& doc);
bool matches(std::string_view source, std::string_view query);

// Overlapping hits use half-open byte ranges in revision-local block order.
using Visitor = std::function<bool(unsigned, unsigned, unsigned)>;

class Query {
  public:
    explicit Query(std::string_view text);
    bool may_match(std::string_view filter) const;
    void visit(std::string_view index, const Visitor& visit_hit);

  private:
    unsigned advance(unsigned matched, char byte) const;
    std::string pattern_;
    std::string required_;
    std::vector<unsigned> prefix_;
};
} // namespace typiset::search
