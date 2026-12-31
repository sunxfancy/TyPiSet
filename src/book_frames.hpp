#pragma once
#include "book_records.hpp"
#include <zstd.h>
#include <istream>
#include <map>

namespace typiset::book {
constexpr unsigned kHeaderSize = 24, kEntrySize = 24, kMaxEntries = 1000000;
constexpr std::string_view kMagic("TYPS\x0f\0\0\0", 8);

constexpr std::string_view kCurrent("TYPS\x11\0\0\0", 8);

inline void put(std::string& s, uint64_t v, unsigned width = 4) {
    for (unsigned i = 0; i < width; ++i) {
        s.push_back(static_cast<char>(v & 255));
        v >>= 8;
    }
}

inline unsigned get(std::string_view s, size_t pos) {
    require(pos + 4 <= s.size());
    unsigned v = 0;
    for (int i = 3; i >= 0; --i) {
        v = (v << 8) | static_cast<unsigned char>(s[pos + i]);
    }
    return v;
}

inline uint64_t offset(std::string_view s, size_t pos) {
    return get(s, pos) | (uint64_t(get(s, pos + 4)) << 32);
}

// Accidental corruption check, not an authenticity guarantee.
inline unsigned checksum(std::string_view s) {
    unsigned h = 2166136261U;
    for (unsigned char c : s) {
        h = (h ^ c) * 16777619U;
    }
    return h;
}

struct FrameWriter {
    std::string data = std::string(kHeaderSize, '\0'), directory;

    unsigned next() const {
        return static_cast<unsigned>(directory.size() / kEntrySize);
    }

    using Candidates = std::multimap<unsigned, unsigned>;

    unsigned append(std::string_view bytes, Candidates* candidates = nullptr) {
        require(next() < kMaxEntries && !bytes.empty() && bytes.size() <= kMaxChunk,
                "book chunk exceeds limit");
        const auto begin = data.size();
        data.resize(begin + ZSTD_compressBound(bytes.size()));
        auto n =
            ZSTD_compress(data.data() + begin, data.size() - begin, bytes.data(), bytes.size(), 3);
        require(!ZSTD_isError(n), "Zstd compression failed");
        data.resize(begin + n);
        return register_frame(begin, bytes.size(), candidates);
    }

    unsigned copy_frame(std::string_view compressed, unsigned raw, Candidates& candidates) {
        require(next() < kMaxEntries);
        const auto begin = data.size();
        data.append(compressed);
        return register_frame(begin, raw, &candidates);
    }

  private:
    unsigned register_frame(size_t begin, size_t raw, Candidates* candidates) {
        const auto frame = std::string_view(data).substr(begin);
        const auto n = frame.size();
        const auto hash = checksum(frame);
        if (candidates) {
            // A checksum only selects a candidate. Share exact compressed bytes only.
            auto [it, last] = candidates->equal_range(hash);
            for (; it != last; ++it) {
                const auto pos = size_t(it->second) * kEntrySize;
                const auto previous = static_cast<size_t>(offset(directory, pos + 4));
                if (get(directory, pos + 12) == n &&
                    std::string_view(data).substr(previous, n) == frame) {
                    data.resize(begin);
                    return it->second;
                }
            }
            candidates->emplace(hash, next());
        }
        std::string entry;
        put(entry, next());
        put(entry, begin, 8);
        put(entry, n);
        put(entry, raw);
        put(entry, checksum(entry) ^ hash);
        directory += entry;
        return next() - 1;
    }

  public:
    std::string seal(std::string_view signature) {
        require(signature.size() == 8);
        std::string header(signature);
        put(header, next());
        put(header, data.size(), 8);
        put(header, checksum(header));
        data.replace(0, header.size(), header);
        data += directory;
        return std::move(data);
    }
};

struct FrameReader {
    std::istream& in;
    BookIO stats{};
    uint64_t directory = 0;
    unsigned count = 0;

    std::string read(uint64_t at, size_t size) {
        std::string data(size, '\0');
        require(bool(in.seekg(static_cast<std::streamoff>(at))
                         .read(data.data(), static_cast<std::streamsize>(size))),
                "truncated book");
        stats.bytes_read += size;
        return data;
    }

    std::pair<std::string, unsigned> compressed(unsigned id, unsigned limit) {
        require(id < count);
        const auto entry = read(directory + uint64_t(id) * kEntrySize, kEntrySize);
        const auto at = offset(entry, 4);
        const unsigned n = get(entry, 12);
        const unsigned raw = get(entry, 16);
        require(get(entry, 0) == id && at >= kHeaderSize && at < directory && n <= directory - at &&
                    raw > 0 && raw <= limit && n > 0 && n <= ZSTD_compressBound(raw),
                "invalid chunk extent");
        auto frame = read(at, n);
        require((checksum(std::string_view(entry).substr(0, 20)) ^ checksum(frame)) ==
                    get(entry, 20),
                "book chunk checksum failed");
        require(ZSTD_getFrameContentSize(frame.data(), n) == raw &&
                    ZSTD_findFrameCompressedSize(frame.data(), n) == n,
                "invalid Zstd frame");
        return {std::move(frame), raw};
    }

    std::string chunk(unsigned id, unsigned limit = kMaxChunk) {
        auto [frame, raw] = compressed(id, limit);
        std::string result(raw, '\0');
        require(ZSTD_decompress(result.data(), raw, frame.data(), frame.size()) == raw,
                "book decompression failed");
        stats.bytes_expanded += raw;
        ++stats.chunks;
        return result;
    }

    std::string format;

    FrameReader(std::istream& stream, std::initializer_list<std::string_view> signatures)
        : in(stream) {
        const auto h = read(0, kHeaderSize);
        count = get(h, 8);
        directory = offset(h, 12);
        in.seekg(0, std::ios::end);
        const auto end = in.tellg();
        format = h.substr(0, 8);
        bool accepted = false;
        for (auto s : signatures) {
            accepted |= format == s;
        }
        require(end >= 0 && accepted && checksum(std::string_view(h).substr(0, 20)) == get(h, 20) &&
                    count >= 1 && count <= kMaxEntries && directory >= kHeaderSize &&
                    directory <= uint64_t(end) &&
                    uint64_t(end) - directory == uint64_t(count) * kEntrySize,
                "invalid book header");
    }
};

void append_publication(FrameWriter&, const Document&, std::string id, std::string revision);
Document read_publication(FrameReader&, unsigned root);
} // namespace typiset::book
