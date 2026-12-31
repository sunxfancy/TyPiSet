#include "search_segment.hpp"
#include "utf8.hpp"
#include <algorithm>
#include <array>
#include <map>
#include <stdexcept>

namespace typiset::search {
namespace {
constexpr unsigned kMaxText = 8 * 1024 * 1024;
constexpr unsigned kMaxBlocks = 100000;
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
        throw Error(ErrorCode::reading, "invalid search segment");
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

constexpr std::string_view kBlockMagic = "BLK1";
constexpr size_t kGroupTarget = 8192, kFilterSize = 1024;

constexpr std::string_view kHotMagic = "HOT1";
constexpr size_t kShortFilter = 512, kPhraseFilter = 256;
constexpr size_t kCompactSize = kShortFilter + kPhraseFilter;
constexpr unsigned kTermsPerKind = 8;

// BMP Han characters fit into 16 bits. Zero in the high half denotes a
// unigram. Supplementary characters still use exact block verification.
void han_terms(const Document& doc, auto emit) {
    unsigned base = 0;
    for (const auto& block : doc.blocks) {
        unsigned prev = 0;
        for (size_t pos = 0; pos < block.text.size();) {
            const unsigned start = base + static_cast<unsigned>(pos);
            const unsigned cp = next_utf8(block.text, pos);
            if (cp < 0x3400 || cp > 0x9fff || (cp > 0x4dbf && cp < 0x4e00)) {
                prev = 0;
                continue;
            }
            emit(cp, start);
            if (prev) {
                emit((prev << 16) | cp, start - 3);
            }
            prev = cp;
        }
        base += static_cast<unsigned>(block.text.size());
    }
}

struct HotList {
    unsigned previous = 0;
    std::string bytes;
};

// Count exactly in bounded scratch space, then materialize only the leaders.
// Rank ties by code point to keep merge inputs reproducible.
std::string hot_table(const Document& doc, size_t total) {
    if (total < 65536) {
        return {};
    }
    std::vector<unsigned> singles;
    std::vector<unsigned> pairs;
    han_terms(doc,
              [&](unsigned key, unsigned) { (key <= 0xffff ? singles : pairs).push_back(key); });
    if (singles.size() * 6 < total) {
        return {};
    }

    auto leaders = [](std::vector<unsigned>& terms) {
        std::sort(terms.begin(), terms.end());
        std::vector<std::pair<size_t, unsigned>> ranked;
        for (size_t i = 0, end; i < terms.size(); i = end) {
            end = i + 1;
            while (end < terms.size() && terms[end] == terms[i]) {
                ++end;
            }
            if (end - i >= 64) {
                ranked.emplace_back(end - i, terms[i]);
            }
        }
        std::sort(ranked.rbegin(), ranked.rend());
        if (ranked.size() > kTermsPerKind) {
            ranked.resize(kTermsPerKind);
        }
        return ranked;
    };
    const auto one = leaders(singles);
    const auto two = leaders(pairs);
    std::map<unsigned, HotList> lists;
    for (const auto& term : one) {
        lists.try_emplace(term.second);
    }
    for (const auto& term : two) {
        lists.try_emplace(term.second);
    }
    han_terms(doc, [&](unsigned key, unsigned start) {
        auto it = lists.find(key);
        if (it == lists.end()) {
            return;
        }
        auto& list = it->second;
        put(list.bytes, start + 1 - list.previous);
        list.previous = start + 1;
    });

    std::string lengths;
    for (const auto& block : doc.blocks) {
        put(lengths, static_cast<unsigned>(block.text.size()));
    }
    const size_t budget = total * 7 / 100;
    if (lengths.size() + 16 >= budget) {
        return {};
    }
    std::string entries;
    unsigned count = 0;
    auto append = [&](const auto& ranked, size_t limit) {
        for (const auto& term : ranked) {
            const unsigned key = term.second;
            const auto& data = lists.at(key).bytes;
            if (entries.size() + 12 + data.size() > limit) {
                continue;
            }
            put(entries, (key >> 16) + 1);
            put(entries, key & 0xffff);
            put(entries, static_cast<unsigned>(data.size()));
            entries += data;
            ++count;
        }
    };
    const auto available = budget - lengths.size() - 16;
    append(one, available * 3 / 4);
    append(two, available);
    if (!count) {
        return {};
    }
    std::string result;
    put(result, count);
    put(result, static_cast<unsigned>(lengths.size()));
    return result + lengths + entries;
}

// Consume the optional table, leaving bytes at the ordinary block groups.
// Global byte gaps map to original local offsets via the shared block lengths.
bool query_hot(std::string_view& bytes,
               unsigned blocks,
               std::string_view text,
               const Visitor& visit) {
    const auto terms = take(bytes);
    check(terms <= kTermsPerKind * 2);
    const auto size = take(bytes);
    check(size >= blocks && size <= bytes.size());
    auto lengths = bytes.substr(0, size);
    bytes.remove_prefix(size);
    size_t pos = 0;
    unsigned high = 0;
    unsigned low = next_utf8(text, pos);
    if (pos < text.size()) {
        high = low;
        low = next_utf8(text, pos);
    }
    std::string_view found;
    for (unsigned i = 0; i < terms; ++i) {
        const unsigned a = take(bytes) - 1;
        const unsigned b = take(bytes);
        const auto n = take(bytes);
        check(a <= 0xffff && b <= 0xffff && n <= bytes.size());
        if (pos == text.size() && text.size() == (a ? 6u : 3u) && high == a && low == b) {
            found = bytes.substr(0, n);
        }
        bytes.remove_prefix(n);
    }
    if (found.empty()) {
        return false;
    }
    unsigned index = 0;
    unsigned first = 0;
    unsigned end = take(lengths);
    unsigned position = 0;
    check(end <= kMaxText);
    while (!found.empty()) {
        const auto gap = take(found);
        check(gap <= kMaxText - position);
        position += gap;
        const auto start = position - 1;
        while (start >= end) {
            check(++index < blocks);
            first = end;
            const auto length = take(lengths);
            check(length <= kMaxText - end);
            end += length;
        }
        check(text.size() <= end - start);
        if (!visit(index, start - first, start - first + static_cast<unsigned>(text.size()))) {
            break;
        }
    }
    return true;
}

// A negative filter for a group of whole blocks. Never join grams across blocks.
void mark_group(std::string_view text, std::string& bits) {
    auto set_bit = [&](size_t bit) {
        auto& byte = bits[bit / 8];
        byte = static_cast<char>(static_cast<unsigned char>(byte) | (1u << (bit % 8)));
    };
    if (bits.size() == kCompactSize) {
        // UTF-8 literals always begin at scalar boundaries. Skip grams
        // starting inside a scalar to make room for the position lists.
        for (size_t i = 0; i + 2 < text.size(); ++i) {
            if ((text[i] & 0xc0) == 0x80) {
                continue;
            }
            const unsigned gram =
                (fold(text[i]) << 16) | (fold(text[i + 1]) << 8) | fold(text[i + 2]);
            const unsigned hash = gram * 2654435761u;
            for (unsigned bit : {hash >> 20, (hash >> 8) & 4095u}) {
                set_bit(bit);
            }
            // Retain adjacency evidence for phrases even if all their
            // individual characters occur elsewhere in this group.
            if (i + 6 <= text.size()) {
                uint64_t pair = gram;
                for (size_t j = 3; j < 6; ++j) {
                    pair = (pair << 8) | fold(text[i + j]);
                }
                const auto bit = (pair * 0x9e3779b97f4a7c15ULL) >> 53;
                set_bit(kShortFilter * 8 + bit);
            }
        }
        return;
    }
    unsigned window = 0;
    size_t n = 0;
    for (unsigned char byte : text) {
        window = (window << 8 | fold(byte)) & 0xffffff;
        if (++n >= 3) {
            const auto bit = (window * 2654435761u) >> 19;
            set_bit(bit);
        }
    }
}

struct Pattern {
    std::string bytes;
    std::vector<unsigned> prefix;
    bool literal = false;

    explicit Pattern(std::string_view text) : bytes(text), prefix(text.size()) {
        std::transform(bytes.begin(), bytes.end(), bytes.begin(), fold);
        // A bounded literal with no ASCII letters can use the library byte
        // search directly. Keep KMP for long or case-insensitive patterns.
        literal = bytes.size() <= 64 &&
                  bytes.find_first_of("abcdefghijklmnopqrstuvwxyz") == std::string::npos;
        if (literal) {
            return;
        }
        for (size_t i = 1; i < bytes.size(); ++i) {
            prefix[i] = advance(prefix[i - 1], bytes[i]);
        }
    }

    unsigned advance(unsigned matched, char byte) const {
        while (matched && bytes[matched] != byte) {
            matched = prefix[matched - 1];
        }
        return matched + (bytes[matched] == byte);
    }

    bool scan(std::string_view source, auto emit) const {
        if (literal) {
            for (size_t i = source.find(bytes); i != std::string_view::npos;
                 i = source.find(bytes, i + 1)) {
                if (!emit(static_cast<unsigned>(i))) {
                    return false;
                }
            }
            return true;
        }
        unsigned matched = 0;
        for (unsigned i = 0; i < source.size(); ++i) {
            matched = advance(matched, static_cast<char>(fold(source[i])));
            if (matched == bytes.size()) {
                if (!emit(i + 1 - matched)) {
                    return false;
                }
                matched = prefix.back();
            }
        }
        return true;
    }
};

void query_blocks(std::string_view bytes,
                  std::string_view text,
                  const Visitor& visit,
                  const ReadText& read,
                  bool hot,
                  std::optional<Pattern>& prepared) {
    const auto count = take(bytes);
    check(count <= kMaxBlocks);
    if (hot && query_hot(bytes, count, text, visit)) {
        return;
    }
    const auto width = hot ? kCompactSize : kFilterSize;
    const bool filtered = !bytes.empty();
    std::string required(width, 0);
    if (filtered) {
        mark_group(text, required);
    }
    if (!prepared) {
        prepared.emplace(text);
    }
    const auto& pattern = *prepared;
    size_t remaining = kMaxText;
    for (unsigned first = 0; first < count;) {
        const auto end = filtered ? take(bytes) : count;
        check(first < end && end <= count);
        bool possible = true;
        if (filtered) {
            check(bytes.size() >= width);
            for (size_t i = 0; i < width; ++i) {
                if ((bytes[i] & required[i]) != required[i]) {
                    possible = false;
                    break;
                }
            }
            bytes.remove_prefix(width);
        }
        if (possible) {
            for (unsigned i = first; i < end; ++i) {
                const auto block = read(i, remaining);
                check(!block.empty() && block.size() <= remaining);
                remaining -= block.size();
                if (!pattern.scan(block, [&](unsigned start) {
                        return visit(i, start, start + static_cast<unsigned>(text.size()));
                    })) {
                    return;
                }
            }
        }
        first = end;
    }
    check(bytes.empty());
}
} // namespace

bool matches(std::string_view source, std::string_view query) {
    return std::equal(source.begin(), source.end(), query.begin(), query.end(), [](char a, char b) {
        return fold(a) == fold(b);
    });
}

std::string build(const Document& doc) {
    check(!doc.blocks.empty() && doc.blocks.size() <= kMaxBlocks);
    std::string result(kBlockMagic);
    put(result, static_cast<unsigned>(doc.blocks.size()));
    size_t total = 0;
    for (const auto& block : doc.blocks) {
        check(!block.text.empty() && block.text.size() <= kMaxText - total);
        total += block.text.size();
    }
    auto table = hot_table(doc, total);
    if (!table.empty()) {
        result.replace(0, kBlockMagic.size(), kHotMagic);
        result += table;
    }
    // Tiny revisions are cheaper to scan than to index a second time.
    if (total < 32768 || doc.blocks.size() == 1) {
        return result;
    }
    unsigned i = 0;
    while (i < doc.blocks.size()) {
        std::string bits(table.empty() ? kFilterSize : kCompactSize, 0);
        size_t size = 0;
        do {
            const auto& text = doc.blocks[i++].text;
            mark_group(text, bits);
            size += text.size();
        } while (i < doc.blocks.size() && size < kGroupTarget);
        put(result, i);
        result += bits;
    }
    return result;
}

std::string filter(const Document& doc) {
    std::string result(kFilterBytes, 0);
    for (const auto& block : doc.blocks) {
        mark(result, block.text);
    }
    return result;
}

struct Query::State {
    std::string text;
    std::string required = std::string(kFilterBytes, 0);
    std::vector<size_t> nonzero;
    std::optional<Pattern> pattern;
};

Query::Query(std::string_view text) : state_(std::make_unique<State>()) {
    if (text.empty() || text.size() > kMaxText) {
        throw Error(ErrorCode::reading, "invalid search query length");
    }
    for (size_t i = 0; i < text.size();) {
        next_utf8(text, i);
    }

    state_->text = text;
    mark(state_->required, text);
    for (size_t i = 0; i < kFilterBytes; ++i) {
        if (state_->required[i]) {
            state_->nonzero.push_back(i);
        }
    }
}

Query::~Query() = default;

bool Query::may_match(std::string_view filter) const {
    check(filter.size() == kFilterBytes);
    for (auto i : state_->nonzero) {
        if ((filter[i] & state_->required[i]) != state_->required[i]) {
            return false;
        }
    }
    return true;
}

void query(const std::string& index,
           std::string_view text,
           const Visitor& visit,
           const ReadText& read) {

    Query(text).visit(index, visit, read);
}

void Query::visit(const std::string& index, const Visitor& visit, const ReadText& read) {
    const std::string_view text = state_->text;
    std::string_view bytes(index);
    if (bytes.starts_with(kBlockMagic) || bytes.starts_with(kHotMagic)) {
        query_blocks(bytes.substr(kBlockMagic.size()),
                     text,
                     visit,
                     read,
                     bytes.starts_with(kHotMagic),
                     state_->pattern);
        return;
    }
    // Older publications retain their POS1 positional segments.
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
    if (!state_->pattern) {
        state_->pattern.emplace(text);
    }
    state_->pattern->scan(stream, [&](unsigned start) {
        emit(start);
        return more;
    });
}
} // namespace typiset::search
