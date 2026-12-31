#include "search_segment.hpp"
#include "utf8.hpp"
#include <algorithm>
#include <array>
#include <stdexcept>

namespace typiset::search {
namespace {
constexpr unsigned kMaxText = 8 * 1024 * 1024;
constexpr unsigned kMaxBlocks = 100000;
constexpr std::string_view kMagic = "POS1";

unsigned char fold(unsigned char byte) {
    return byte >= 'A' && byte <= 'Z' ? byte + ('a' - 'A') : byte;
}

void check(bool ok) {
    if (!ok) {
        throw std::runtime_error("invalid positional index");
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
    throw std::runtime_error("invalid posting gap");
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

std::string build(const Document& doc) {
    check(!doc.blocks.empty() && doc.blocks.size() <= kMaxBlocks);
    std::string result(kMagic);
    put(result, static_cast<unsigned>(doc.blocks.size()));
    std::array<std::string, 256> lists;
    std::array<unsigned, 256> previous{};
    unsigned length = 0;
    for (const auto& block : doc.blocks) {
        check(!block.text.empty() && block.text.size() <= kMaxText - length);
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
    return result;
}

void query(const std::string& index, std::string_view text, const Visitor& visit) {
    if (text.empty() || text.size() > kMaxText) {
        throw std::runtime_error("invalid search query length");
    }
    for (size_t i = 0; i < text.size();) {
        next_utf8(text, i);
    }
    std::string_view bytes(index);
    check(bytes.size() <= 32 * 1024 * 1024 && bytes.starts_with(kMagic));
    bytes.remove_prefix(kMagic.size());
    const auto count = take(bytes);
    check(count <= kMaxBlocks && count <= bytes.size());
    std::vector<unsigned> ends;
    ends.reserve(count);
    unsigned length = 0;
    for (unsigned i = 0; i < count; ++i) {
        const auto n = take(bytes);
        check(n <= kMaxText - length);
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
    if (text.size() > length) {
        return;
    }
    const auto width = static_cast<unsigned>(text.size());
    unsigned block = 0;
    auto emit = [&](unsigned start) {
        while (start >= ends[block]) {
            ++block;
        }
        if (start + width <= ends[block]) {
            const unsigned local = start - (block ? ends[block - 1] : 0);
            more = visit(block, local, local + width);
        }
    };
    // Intersect shifted position lists, starting with the shortest encoded
    // list. UTF-8 literals align at scalar boundaries without tokenization.
    if (width <= 64) {
        std::array<Cursor, 64> cursors{};
        unsigned first = 0;
        for (unsigned i = 0; i < width; ++i) {
            cursors[i].bytes = lists[fold(text[i])];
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
    std::string pattern(text);
    std::transform(pattern.begin(), pattern.end(), pattern.begin(), fold);
    std::vector<unsigned> prefix(width);
    auto advance = [&](unsigned matched, char byte) {
        while (matched && pattern[matched] != byte) {
            matched = prefix[matched - 1];
        }
        return matched + (pattern[matched] == byte);
    };
    for (unsigned i = 1; i < width; ++i) {
        prefix[i] = advance(prefix[i - 1], pattern[i]);
    }
    unsigned matched = 0;
    for (unsigned i = 0; i < length && more; ++i) {
        matched = advance(matched, stream[i]);
        if (matched == width) {
            emit(i + 1 - width);
            matched = prefix.back();
        }
    }
    return;
}
} // namespace typiset::search
