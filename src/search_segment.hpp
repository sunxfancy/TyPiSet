#pragma once
#include <typiset/typiset.hpp>
#include <functional>

namespace typiset::search {
// Independent segment, in revision-local block order. Hits include overlapping
// occurrences and use half-open UTF-8 byte ranges within a single block.
inline constexpr size_t kMaxHits = 100000;
bool matches(std::string_view source, std::string_view query);
std::string build(const Document& doc);
using Visitor = std::function<bool(unsigned, unsigned, unsigned)>;
using ReadText = std::function<std::string(unsigned, size_t)>;
inline constexpr size_t kFilterBytes = 256;
std::string filter(const Document& doc);

class Query {
    struct State;
    std::unique_ptr<State> state_;

  public:
    explicit Query(std::string_view text);
    ~Query();
    bool may_match(std::string_view filter) const;
    void visit(const std::string& index, const Visitor& visit_hit, const ReadText& read);
};

void query(const std::string& index,
           std::string_view text,
           const Visitor& visit,
           const ReadText& read);
} // namespace typiset::search
