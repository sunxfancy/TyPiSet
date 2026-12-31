#include <typiset/error.hpp>
#include "document_limits.hpp"
#include "search_segment.hpp"
#include "utf8.hpp"
#include <algorithm>
#include <array>
#include <stdexcept>

namespace typiset::search {
namespace {
constexpr std::string_view kMagic = "POS1";

unsigned char fold(unsigned char byte) {
    return byte >= 'A' && byte <= 'Z' ? byte + ('a' - 'A') : byte;
}

void mark(std::string& bits, std::string_view text) {
    unsigned window = 0;
    size_t n = 0;
    for (unsigned char c : text) {
        c = fold(c);
        window = ((window << 8) | c) & 0xffffff;
        if (++n < 3) {
            continue;
        }
        const auto bit = (window * 2654435761u) >> 21;
        bits[bit / 8] =
            static_cast<char>(static_cast<unsigned char>(bits[bit / 8]) | (1u << (bit % 8)));
    }
}

void check(bool ok) {
    if (!ok) {
        throw Error(ErrorCode::reading, "invalid positional index");
    }
}

// Positive, little-endian base-128 integers. The first position is relative
// to -1, so every posting gap is strictly positive, including at offset zero.
void put(std::string& out, unsigned value) {
    while (value >= 128) {
        out.push_back(static_cast<char>(128 | (value & 127)));
        value >>= 7;
    }
    out.push_back(static_cast<char>(value));
}

unsigned take(std::string_view& bytes) {
    unsigned value = 0;
    for (unsigned shift = 0; shift <= 21; shift += 7) {
        check(!bytes.empty());
        const auto byte = static_cast<unsigned char>(bytes.front());
        bytes.remove_prefix(1);
        value |= (byte & 127u) << shift;
        if (byte < 128) {
            check(byte != 0);
            return value;
        }
    }
    throw Error(ErrorCode::reading, "invalid posting gap");
}

struct Cursor {
    std::string_view bytes;
    unsigned position = 0;

    bool seek(unsigned target, unsigned length) {
        while (position < target) {
            if (bytes.empty()) {
                return false;
            }
            const auto gap = take(bytes);
            check(gap <= length - position);
            position += gap;
        }
        return true;
    }
};
} // namespace

bool matches(std::string_view source, std::string_view query) {
    return std::equal(source.begin(), source.end(), query.begin(), query.end(), [](char a, char b) {
        return fold(a) == fold(b);
    });
}

Segment build(const Document& doc) {
    std::string filter(kFilterBytes, 0);
    check(!doc.blocks.empty() && doc.blocks.size() <= limits::kBlocks);
    std::string result(kMagic);
    put(result, static_cast<unsigned>(doc.blocks.size()));
    std::array<std::string, 256> lists;
    std::array<unsigned, 256> previous{};
    unsigned length = 0;
    for (const auto& block : doc.blocks) {
        check(!block.text.empty() && block.text.size() <= limits::kTextBytes - length);
        mark(filter, block.text);
        put(result, static_cast<unsigned>(block.text.size()));
        for (unsigned char c : block.text) {
            const auto key = fold(c);
            put(lists[key], ++length - previous[key]);
            previous[key] = length;
        }
    }
    for (const auto& list : lists) {
        put(result, static_cast<unsigned>(list.size()) + 1);
        result += list;
    }
    check(result.size() <= 32 * 1024 * 1024);
    return {std::move(filter), std::move(result)};
}

Query::Query(std::string_view text) : required_(kFilterBytes, 0) {
    if (text.empty() || text.size() > limits::kTextBytes) {
        throw Error(ErrorCode::reading, "invalid search query length");
    }
    for (size_t i = 0; i < text.size();) {
        next_utf8(text, i);
    }
    mark(required_, text);
    pattern_.resize(text.size());
    std::transform(text.begin(), text.end(), pattern_.begin(), fold);
}

bool Query::may_match(std::string_view filter) const {
    check(filter.size() == required_.size());
    for (size_t i = 0; i < filter.size(); ++i) {
        if ((filter[i] & required_[i]) != required_[i]) {
            return false;
        }
    }
    return true;
}

unsigned Query::advance(unsigned matched, char byte) const {
    while (matched && pattern_[matched] != byte) {
        matched = prefix_[matched - 1];
    }
    return matched + (pattern_[matched] == byte);
}

void Query::visit(std::string_view bytes, const Visitor& visit_hit) {
    check(bytes.size() <= 32 * 1024 * 1024 && bytes.starts_with(kMagic));
    bytes.remove_prefix(kMagic.size());
    const auto count = take(bytes);
    check(count <= limits::kBlocks && count <= bytes.size());
    std::vector<unsigned> ends;
    ends.reserve(count);
    unsigned length = 0;
    for (unsigned i = 0; i < count; ++i) {
        const auto n = take(bytes);
        check(n <= limits::kTextBytes - length);
        length += n;
        ends.push_back(length);
    }
    std::array<std::string_view, 256> lists;
    for (auto& list : lists) {
        const auto n = take(bytes) - 1;
        check(n <= bytes.size());
        list = bytes.substr(0, n);
        bytes.remove_prefix(n);
    }
    check(bytes.empty());
    bool more = true;
    if (pattern_.size() > length) {
        return;
    }
    const auto width = static_cast<unsigned>(pattern_.size());
    unsigned block = 0;
    auto emit = [&](unsigned start) {
        while (start >= ends[block]) {
            ++block;
        }
        if (start + width <= ends[block]) {
            const unsigned local = start - (block ? ends[block - 1] : 0);
            more = visit_hit(block, local, local + width);
        }
    };
    // Intersect shifted position lists, starting with the shortest encoded
    // list. UTF-8 literals align at scalar boundaries without tokenization.
    if (width <= 64) {
        std::array<Cursor, 64> cursors{};
        unsigned first = 0;
        for (unsigned i = 0; i < width; ++i) {
            cursors[i].bytes = lists[static_cast<unsigned char>(pattern_[i])];
            if (cursors[i].bytes.size() < cursors[first].bytes.size()) {
                first = i;
            }
        }
        unsigned start = 0;
        while (start <= length - width && more) {
            bool match = true;
            for (unsigned j = 0; j < width; ++j) {
                const auto i = (first + j) % width;
                auto& c = cursors[i];
                const auto target = start + i + 1;
                if (!c.seek(target, length)) {
                    return;
                }
                if (c.position != target) {
                    start = c.position - i - 1;
                    match = false;
                    break;
                }
            }
            if (match) {
                emit(start++);
            }
        }
        return;
    }
    // Long phrases would require too many repeated cursors for common bytes.
    // Reconstruct just the folded search stream and run linear-time KMP.
    std::string stream(length, '\0');
    std::vector<bool> occupied(length);
    unsigned filled = 0;
    for (unsigned i = 0; i < lists.size(); ++i) {
        Cursor cursor{lists[i]};
        while (cursor.seek(cursor.position + 1, length)) {
            const auto offset = cursor.position - 1;
            check(!occupied[offset]);
            occupied[offset] = true;
            stream[offset] = static_cast<char>(i);
            ++filled;
        }
    }
    check(filled == length);
    // Build the prefix table once, only if a segment needs the long-query path.
    if (prefix_.empty()) {
        prefix_.resize(width);
        for (unsigned i = 1; i < width; ++i) {
            prefix_[i] = advance(prefix_[i - 1], pattern_[i]);
        }
    }
    unsigned matched = 0;
    for (unsigned i = 0; i < length && more; ++i) {
        matched = advance(matched, stream[i]);
        if (matched == width) {
            emit(i + 1 - width);
            matched = prefix_.back();
        }
    }
    return;
}
} // namespace typiset::search
