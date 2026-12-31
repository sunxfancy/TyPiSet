#include "book_frames.hpp"
#include "objects.hpp"
#include "utf8.hpp"
#include "search_segment.hpp"
#include <typiset/publication.hpp>
#include <sstream>
#include <fstream>
#include <algorithm>
#include <array>
#include <deque>
#include <unordered_map>

namespace typiset {

namespace {
using book::require;
constexpr std::string_view kSignature = "TYPSNAP2", kLegacy = "TYPSNAP1";
constexpr std::string_view kSegmented = "TYPSNAP3", kPaged = "TYPSNAP4", kCompact = "TYPSNAP5";
constexpr unsigned kMaxRevisions = 16384, kShardSize = 256;
using Identity = std::pair<std::string, std::string>;

// Each optional INV6 frame stores inverted lists
// in groups of eight revisions. Each bucket uses one byte per group.
// Reserve room for the tag even at the 4096-revision frame limit.
constexpr size_t kColumnBytes = 8191;
constexpr size_t kBuckets = kColumnBytes * 8;
constexpr std::string_view kTag6 = "INV6", kPageTag = "IPG6", kCompactTag = "IPG7";
constexpr size_t kPageWidth = 512;
constexpr unsigned kPageCount = (kBuckets + kPageWidth - 1) / kPageWidth;

size_t page_length(size_t page) {
    return std::min(kPageWidth, kBuckets - page * kPageWidth);
}

void grams(std::string_view text, auto emit) {
    uint64_t window = 0;
    size_t n = 0;
    for (unsigned char c : text) {
        if (c >= 'A' && c <= 'Z') {
            c += 32;
        }
        window = ((window << 8) | c) & 0xffffffffffffULL;
        if (++n >= 6) {
            const auto hash = (window * 0x9e3779b97f4a7c15ULL) >> 32;
            emit(hash % kBuckets);
        }
    }
}

std::string column(const Document& doc) {
    size_t size = 0;
    for (const auto& block : doc.blocks) {
        size += block.text.size();
    }
    if (size < 4096) {
        return {};
    }
    std::string bits(kColumnBytes, 0);
    for (const auto& block : doc.blocks) {
        grams(block.text, [&](size_t bit) {
            auto& byte = bits[bit / 8];
            byte = static_cast<char>(static_cast<unsigned char>(byte) | (1u << (bit % 8)));
        });
    }
    return bits;
}

// Transpose groups of eight revision columns into byte-wide posting lists.
// Each swap exchanges off-diagonal submatrices of the 8 x 8 bit tile.
uint64_t transpose(uint64_t x) {
    for (auto [shift, mask] : {std::pair{7, 0x00aa00aa00aa00aaULL},
                               std::pair{14, 0x0000cccc0000ccccULL},
                               std::pair{28, 0x00000000f0f0f0f0ULL}}) {
        const auto t = (x ^ (x >> shift)) & mask;
        x ^= t ^ (t << shift);
    }
    return x;
}

// Transposition is its own inverse. Only encoding and merging need to
// convert between revision-local bitmaps and query-ready groups.
void convert_group(std::string& packed, std::span<std::string> columns, size_t group, bool pack) {
    auto* bytes = packed.data() + kTag6.size() + group * kBuckets;
    for (size_t j = 0; j < kColumnBytes; ++j) {
        uint64_t tile = 0;
        if (pack) {
            for (size_t k = 0; k < columns.size(); ++k) {
                const unsigned char byte = columns[k].empty() ? 0xff : columns[k][j];
                tile |= uint64_t(byte) << (k * 8);
            }
            tile = transpose(tile);
            for (size_t k = 0; k < 8; ++k) {
                bytes[8 * j + k] = static_cast<char>(tile >> (k * 8));
            }
        } else {
            for (size_t k = 0; k < 8; ++k) {
                tile |= uint64_t(static_cast<unsigned char>(bytes[8 * j + k])) << (k * 8);
            }
            tile = transpose(tile);
            for (size_t k = 0; k < columns.size(); ++k) {
                columns[k][j] = static_cast<char>(tile >> (k * 8));
            }
        }
    }
}

struct Payload {
    std::string filter;
    unsigned keys = 0, manifest = 0, segment = 0;
    bool operator==(const Payload&) const = default;
    std::vector<unsigned> chunks;
};

struct Directory {
    std::vector<PublicationEntry> entries;
    std::vector<Payload> payloads;
    std::vector<Shelf> shelves;
    std::map<Identity, size_t> index;

    std::vector<std::string> columns;
    // One-based ID of the first frame per shard. Zero means no bitmap.
    bool pages = false, bucket_first = false;
    std::vector<unsigned> frames;
    size_t width = kShardSize;

    size_t groups(size_t shard) const {
        return (std::min(width, entries.size() - shard * width) + 7) / 8;
    }

    std::span<std::string> group_columns(size_t i) {
        return std::span(columns).subspan(i * 8, std::min<size_t>(8, columns.size() - i * 8));
    }

    // IPG6 pages contain one contiguous bucket range from each group of
    // eight revisions. The header binds the page to its directory position.
    std::string read_page(book::FrameReader& reader, size_t shard, unsigned page) const {
        const size_t header = pages ? 12 : kTag6.size();
        const auto size = header + groups(shard) * (pages ? page_length(page) : kBuckets);
        auto data = reader.chunk(frames.at(shard) - 1 + page, static_cast<unsigned>(size));
        require(data.size() == size, "invalid library index size");
        if (pages) {
            require(data.starts_with(bucket_first ? kCompactTag : kPageTag) &&
                        book::get(data, 4) == shard && book::get(data, 8) == page,
                    "invalid library index page");
        } else {
            require(data.starts_with(kTag6), "invalid library index");
        }
        return data;
    }

    std::string read_index(book::FrameReader& reader, size_t shard) const {
        if (!pages) {
            return read_page(reader, shard, 0);
        }
        std::string packed(kTag6);
        packed.resize(kTag6.size() + groups(shard) * kBuckets);
        for (unsigned page = 0; page < kPageCount; ++page) {
            const auto data = read_page(reader, shard, page);
            const auto length = page_length(page);
            const auto count = groups(shard);
            for (size_t i = 0; i < count; ++i) {
                auto* dst = packed.data() + kTag6.size() + i * kBuckets + page * kPageWidth;
                if (bucket_first) {
                    for (size_t j = 0; j < length; ++j) {
                        dst[j] = data[12 + j * count + i];
                    }
                } else {
                    data.copy(dst, length, 12 + i * length);
                }
            }
        }
        return packed;
    }

    void unpack(book::FrameReader& reader) {
        columns.resize(entries.size());
        for (size_t shard = 0; shard < frames.size(); ++shard) {
            if (!frames[shard]) {
                continue;
            }
            auto data = read_index(reader, shard);
            for (size_t i = 0; i < groups(shard); ++i) {
                auto group = group_columns(shard * (width / 8) + i);
                for (auto& c : group) {
                    c.resize(kColumnBytes);
                }
                convert_group(data, group, i, false);
            }
        }
    }

    size_t lookup(const Identity& identity) const {
        const auto found = index.find(identity);
        if (found == index.end()) {
            throw Error(ErrorCode::range,
                        "unknown publication revision: " + identity.first + "@" + identity.second);
        }
        return found->second;
    }

    std::string_view append_root(book::FrameWriter& writer) {
        pages = entries.size() > kShardSize;
        for (size_t start = 0; start < columns.size(); start += width) {
            auto range = std::span(columns).subspan(start, std::min(width, columns.size() - start));
            if (std::all_of(range.begin(), range.end(), [](auto& c) { return c.empty(); })) {
                frames.push_back(0);
                continue;
            }
            const size_t count = groups(start / width);
            std::string packed(kTag6);
            packed.resize(kTag6.size() + count * kBuckets);
            for (size_t i = 0; i < count; ++i) {
                convert_group(packed, group_columns(start / 8 + i), i, true);
            }
            if (!pages) {
                frames.push_back(writer.append(packed) + 1);
                continue;
            }
            frames.push_back(writer.next() + 1);
            for (unsigned page = 0; page < kPageCount; ++page) {
                std::string data(kCompactTag);
                book::put(data, start / width);
                book::put(data, page);
                const auto length = page_length(page);
                data.reserve(12 + count * length);
                // Adjacent groups for the same bucket compress together.
                for (size_t j = 0; j < length; ++j) {
                    for (size_t i = 0; i < count; ++i) {
                        data.push_back(packed[kTag6.size() + i * kBuckets + page * kPageWidth + j]);
                    }
                }
                writer.append(data);
            }
        }
        book::Record root;
        transfer(root, writer.next(), false, pages);
        writer.append(root.bytes);
        return pages ? kCompact : kSignature;
    }

    void read(book::FrameReader& reader, unsigned root) {
        book::Record record(reader.chunk(root, objects::kMetadataLimit));
        bucket_first = reader.format == kCompact;
        pages = bucket_first || reader.format == kPaged;
        transfer(record, root, reader.format == kLegacy, pages || reader.format == kSegmented);
    }

    void open(book::FrameReader& reader) {
        unsigned root = reader.count - 1;
        if (reader.format == book::kCurrent) {
            book::Manifest m;
            book::Record record(reader.chunk(root, 65536));
            m.transfer(record);
            require(m.doc_count && m.doc_start < root && m.doc_count <= root - m.doc_start);
            root = m.doc_start + m.doc_count - 1;
        }
        read(reader, root);
    }

    void transfer(book::Record& r, unsigned count, bool old, bool split) {
        unsigned n = static_cast<unsigned>(entries.size());
        r(n);
        require(n && n <= (split ? kMaxRevisions : 4096), "invalid publication size");
        entries.resize(n);
        payloads.resize(n);
        for (size_t i = 0; i < n; ++i) {
            auto& e = entries[i];
            auto& p = payloads[i];
            r(e.document, e.revision, p.keys);
            require(!e.document.empty() && !e.revision.empty() && e.document.size() <= 1024 &&
                        e.revision.size() <= 1024 && p.keys < count,
                    "invalid publication entry");
            require(index.emplace(Identity{e.document, e.revision}, i).second,
                    "duplicate publication revision");
            if (!old) {
                r(p.manifest, p.segment, p.filter);
                require(p.filter.size() == search::kFilterBytes);
                require(p.manifest < count && p.segment < count);
            }
            r.list(p.chunks, old ? 1024 : book::kMaxEntries, [&](unsigned& id) {
                r(id);
                require(id < count && id != p.keys, "invalid publication frame");
            });
            require(!p.chunks.empty(), "empty publication payload");
        }
        std::vector<unsigned char> roles(count);
        auto tag = [&](unsigned id, unsigned char role) {
            require(!roles[id] || roles[id] == role, "publication frame role conflict");
            roles[id] = role;
        };
        for (const auto& p : payloads) {
            tag(p.keys, 1);
            if (!old) {
                tag(p.manifest, 2);
                tag(p.segment, 3);
            }
            for (auto id : p.chunks) {
                tag(id, 4);
            }
        }
        if (split) {
            const auto expected = (n + kShardSize - 1) / kShardSize;
            r.list(frames, expected, [&](unsigned& frame) {
                r(frame);
                if (frame) {
                    const unsigned span = pages ? kPageCount : 1;
                    require(frame <= count && span <= count - (frame - 1),
                            "invalid library index extent");
                    for (unsigned i = 0; i < span; ++i) {
                        auto& role = roles[frame - 1 + i];
                        require(!role, "overlapping library index frames");
                        role = 5;
                    }
                }
            });
            require(frames.size() == expected, "invalid library index count");
        } else if (!old) {
            // TYPSNAP2 and v17 have at most one implicit frame just before the root.
            width = 4096;
            frames.assign(1, !roles.empty() && !roles.back() ? count : 0);
        }
        if (old) {
            shelves.emplace_back();
            for (unsigned i = 0; i < n; ++i) {
                shelves.back().documents.push_back(i);
            }
        } else {
            unsigned pos = 0;
            r.list(shelves, 65536, [&](Shelf& shelf) {
                r.list(shelf.documents, kMaxRevisions, [&](unsigned& id) {
                    r(id);
                    require(id < n);
                });
                r.list(shelf.children, 65536, [&](unsigned& id) {
                    r(id);
                    require(id < pos, "invalid shelf cycle");
                });
                ++pos;
            });
            require(!shelves.empty(), "missing root shelf");
            std::vector<bool> reachable(shelves.size());
            std::vector<bool> member(n);
            reachable.back() = true;
            for (size_t i = shelves.size(); i-- > 0;) {
                require(reachable[i], "unreachable shelf");
                for (auto id : shelves[i].children) {
                    reachable[id] = true;
                }
                for (auto id : shelves[i].documents) {
                    member[id] = true;
                }
            }
            for (bool found : member) {
                require(found, "unreachable revision");
            }
        }
        r.finish();
        require(r.bytes.size() <= objects::kMetadataLimit, "publication directory too large");
    }
};

// A tagged optional key-table suffix travels with each revision during merge.
// It holds only selected provenance, never arbitrary IR or manuscript text.
void transfer_sources(book::Record& record, std::vector<PassageSource>& sources, unsigned n) {
    std::string tag = "SRC1";
    record(tag);
    require(tag == "SRC1", "unknown source metadata");
    record.list(sources, n, [&](PassageSource& s) {
        auto& r = s.origin;
        record(r.document, r.revision, r.node, s.file, s.ranges);
        require(s.file.find('/') == std::string::npos && s.file.find('\\') == std::string::npos,
                "invalid source filename");
    });
    require(sources.size() == n, "invalid source count");
}

std::vector<PassageSource> collect_sources(const DocumentIR& ir, unsigned count) {
    std::vector<PassageSource> sources;
    std::string file;
    std::string map;
    bool edition = false;
    for (const auto& [key, value] : ir.nodes.front().attributes) {
        if (key == "typiset-source-file") {
            file = value;
        }
        if (key == "typiset-source-map-v1") {
            map = value;
        }
        if (key == "typiset-plan-v1") {
            edition = true;
        }
    }
    if (edition && ir.nodes.size() == count + 1) {
        sources.resize(count);
        for (size_t i = 0; i < count; ++i) {
            auto& s = sources[i];
            for (const auto& [key, value] : ir.nodes[i + 1].attributes) {
                if (key == "document") {
                    s.origin.document = value;
                }
                if (key == "revision") {
                    s.origin.revision = value;
                }
                if (key == "node") {
                    s.origin.node = value;
                }
                if (key == "file") {
                    s.file = value;
                }
                if (key == "ranges") {
                    s.ranges = value;
                }
            }
        }
    } else if (!file.empty() && !map.empty()) {
        sources.resize(count);
        std::istringstream in(map);
        unsigned i;
        unsigned end;
        unsigned line;
        unsigned exact;
        while (in >> i >> end >> line >> exact) {
            require(i < count && line && exact <= 1, "invalid source trace");
            auto& s = sources[i];
            s.file = file;
            s.ranges += std::to_string(end) + " " + std::to_string(line) + " " +
                        std::to_string(exact) + " ";
        }
    }
    return sources;
}

struct Store {
    book::FrameWriter& writer;
    book::FrameWriter::Candidates bodies, manifests, segments;
    Directory dir;

    explicit Store(book::FrameWriter& w) : writer(w) {
        dir.shelves.emplace_back();
    }

    void add(const Document& doc,
             PublicationEntry entry,
             const DocumentSnapshot* snapshot,
             const DocumentIR* ir = nullptr) {
        require(entry.document.size() <= 1024 && entry.revision.size() <= 1024,
                "publication ID too long");
        dir.shelves.front().documents.push_back(static_cast<unsigned>(dir.entries.size()));
        dir.entries.push_back(std::move(entry));
        auto& p = dir.payloads.emplace_back();
        book::Record keys;
        unsigned n = static_cast<unsigned>(doc.blocks.size());
        keys(n);
        for (unsigned i = 0; i < n; ++i) {
            auto key = snapshot ? snapshot->key(i)
                                : (doc.blocks[i].component.anchor.empty()
                                       ? "block/" + std::to_string(i + 1)
                                       : "anchor/" + doc.blocks[i].component.anchor);
            require(key.size() <= 1024 &&
                        keys.bytes.size() + 4 + key.size() <= objects::kMetadataLimit,
                    "publication key limit");
            keys(key);
        }
        if (ir) {
            auto sources = collect_sources(*ir, n);
            if (!sources.empty()) {
                transfer_sources(keys, sources, n);
            }
        }
        require(keys.bytes.size() <= objects::kMetadataLimit, "publication metadata too large");
        p.keys = writer.append(keys.bytes);
        auto manifest = objects::build(doc, [&](std::string_view bytes) {
            require(bytes.size() <= objects::kFrameBytes);
            p.chunks.push_back(writer.append(bytes, &bodies));
            return static_cast<unsigned>(p.chunks.size() - 1);
        });
        require(manifest.size() <= objects::kMetadataLimit);
        p.manifest = writer.append(manifest, &manifests);
        p.filter = search::filter(doc);
        dir.columns.push_back(column(doc));
        p.segment = writer.append(search::build(doc), &segments);
    }
};

Document materialize(book::FrameReader& reader, const Payload& p) {
    return objects::load(reader.chunk(p.manifest, objects::kMetadataLimit), [&](unsigned i) {
        require(i < p.chunks.size());
        return reader.chunk(p.chunks[i], objects::kFrameBytes);
    });
}
} // namespace

void book::append_publication(FrameWriter& writer,
                              const DocumentIR& ir,
                              const Document& doc,
                              std::string id,
                              std::string revision) {
    if (id.empty() || revision.empty()) {
        // Deterministic import fallback. Explicit document IDs preserve identity across edits.
        const auto encoded = objects::encode_reflow(doc, objects::kPayloadLimit);
        uint64_t hash = 14695981039346656037ULL;
        for (unsigned char c : encoded) {
            hash = (hash ^ c) * 1099511628211ULL;
        }
        if (id.empty()) {
            id = "import-" + std::to_string(hash);
        }
        if (revision.empty()) {
            revision = std::to_string(hash);
        }
    }
    Store store(writer);
    store.add(doc, {std::move(id), std::move(revision)}, nullptr, &ir);
    store.dir.append_root(writer);
}

Document book::read_publication(FrameReader& reader, unsigned root) {
    Directory dir;
    dir.read(reader, root);
    require(dir.entries.size() == 1);
    return materialize(reader, dir.payloads.front());
}

std::string encode_publication(std::span<const DocumentSnapshot> snapshots) {
    require(!snapshots.empty() && snapshots.size() <= kMaxRevisions, "invalid publication size");
    book::FrameWriter writer;
    Store store(writer);
    for (const auto& snapshot : snapshots) {
        auto ref = snapshot.reference(0);
        store.add(snapshot.view().document(), {ref.document, ref.revision}, &snapshot);
    }
    const auto format = store.dir.append_root(writer);
    return writer.seal(format);
}

MergeResult merge_publications(std::span<const std::filesystem::path> paths) {
    book::FrameWriter writer;
    book::FrameWriter::Candidates keys;
    book::FrameWriter::Candidates bodies;
    book::FrameWriter::Candidates manifests;
    book::FrameWriter::Candidates segments;
    Shelf parent;
    require(!paths.empty() && paths.size() <= 65535);
    Directory result;
    std::map<Identity, size_t> seen;
    BookIO stats{};
    for (const auto& path : paths) {
        auto file = book::open_input(path);
        book::FrameReader reader(file, {kCompact, kPaged, kSegmented, kSignature, book::kCurrent});
        Directory input;
        input.open(reader);
        input.unpack(reader);
        std::vector<unsigned> mapping;
        std::map<unsigned, unsigned> relocated;
        auto copy = [&](unsigned id, unsigned limit, book::FrameWriter::Candidates& candidates) {
            if (auto it = relocated.find(id); it != relocated.end()) {
                return it->second;
            }
            auto [bytes, raw] = reader.compressed(id, limit);
            auto dest = writer.copy_frame(bytes, raw, candidates);
            relocated.emplace(id, dest);
            return dest;
        };
        for (size_t i = 0; i < input.entries.size(); ++i) {
            const auto& entry = input.entries[i];
            auto& payload = input.payloads[i];
            payload.keys = copy(payload.keys, objects::kMetadataLimit, keys);
            payload.manifest = copy(payload.manifest, objects::kMetadataLimit, manifests);
            // Derived search data can differ across formats. Keep the first
            // representation only after verifying the same stored source.
            if (auto it = seen.find({entry.document, entry.revision}); it != seen.end()) {
                reader.compressed(payload.segment, book::kMaxChunk);
                payload.segment = result.payloads[it->second].segment;
            } else {
                payload.segment = copy(payload.segment, book::kMaxChunk, segments);
            }
            for (auto& id : payload.chunks) {
                id = copy(id, objects::kFrameBytes, bodies);
            }
            const auto [it, added] =
                seen.emplace(Identity{entry.document, entry.revision}, result.entries.size());
            mapping.push_back(static_cast<unsigned>(it->second));
            if (added) {
                require(result.entries.size() < kMaxRevisions, "merged publication too large");
                result.entries.push_back(entry);
                result.payloads.push_back(std::move(payload));
                result.columns.push_back(std::move(input.columns[i]));
            } else {
                const auto& prior = result.payloads[it->second];
                require(payload == prior, "conflicting publication revision");
                auto& saved = result.columns[it->second];
                if (saved.find_first_not_of(char(0xff)) == std::string::npos) {
                    saved = std::move(input.columns[i]);
                }
            }
        }
        require(result.shelves.size() + input.shelves.size() < 65536, "too many shelves");
        const auto base = static_cast<unsigned>(result.shelves.size());
        for (auto& shelf : input.shelves) {
            for (auto& id : shelf.documents) {
                id = mapping.at(id);
            }
            for (auto& id : shelf.children) {
                id += base;
            }
            result.shelves.push_back(std::move(shelf));
        }
        parent.children.push_back(static_cast<unsigned>(result.shelves.size() - 1));
        stats.bytes_read += reader.stats.bytes_read;
        stats.bytes_expanded += reader.stats.bytes_expanded;
        stats.chunks += reader.stats.chunks;
    }
    result.shelves.push_back(std::move(parent));
    const auto format = result.append_root(writer);
    auto bytes = writer.seal(format);
    return {std::move(bytes), stats};
}

struct PublicationReader::Impl {
    std::ifstream file;
    book::FrameReader reader;
    Directory dir;

    // Cache only verified text, never fonts, images or full layout blocks.
    // A revision-local key avoids aliasing blocks that share only their first frame.
    static constexpr size_t kTextLimit = 8 * 1024 * 1024;
    std::unordered_map<uint64_t, std::string> texts;
    std::deque<uint64_t> insertion_order;
    size_t text_bytes = 0;

    std::string read_text(size_t revision, unsigned index, size_t budget) {
        const auto key = (uint64_t(revision) << 32) | index;
        if (auto it = texts.find(key); it != texts.end()) {
            require(it->second.size() <= budget, "invalid cached text size");
            return it->second;
        }
        const auto& p = dir.payloads[revision];
        auto value = objects::text(manifest(p.manifest), index, budget, [&](unsigned id) {
            require(id < p.chunks.size(), "invalid text frame");
            return reader.chunk(p.chunks[id], objects::kFrameBytes, true);
        });
        if (value.size() <= kTextLimit) {
            while (text_bytes + value.size() > kTextLimit || texts.size() >= 16384) {
                const auto oldest = insertion_order.front();
                text_bytes -= texts.at(oldest).size();
                texts.erase(oldest);
                insertion_order.pop_front();
            }
            insertion_order.push_back(key);
            texts.emplace(key, value);
            text_bytes += value.size();
        }
        return value;
    }

    // Hold a shared reference across callbacks, which can re-enter search
    // and evict a segment before the outer traversal finishes.
    std::deque<std::pair<unsigned, std::shared_ptr<const std::string>>> hot_segments;
    size_t hot_bytes = 0;

    std::shared_ptr<const std::string> segment(unsigned id) {
        for (const auto& [frame, data] : hot_segments) {
            if (id == frame) {
                return data;
            }
        }
        auto data = std::make_shared<const std::string>(reader.chunk(id));
        constexpr size_t limit = 2 * 1024 * 1024;
        if (data->starts_with("HOT1") && data->size() <= limit) {
            while (hot_bytes + data->size() > limit || hot_segments.size() >= 16) {
                hot_bytes -= hot_segments.front().second->size();
                hot_segments.pop_front();
            }
            hot_segments.emplace_back(id, data);
            hot_bytes += data->size();
        }
        return data;
    }

    struct KeyTable {
        std::vector<std::string> names;
        std::vector<PassageSource> sources;
        std::map<std::string, size_t> positions;
    };

    std::optional<unsigned> cached;
    KeyTable table;
    std::optional<unsigned> current_manifest;
    std::string manifest_data;

    const std::string& manifest(unsigned id) {
        if (current_manifest != id) {
            manifest_data = reader.chunk(id, objects::kMetadataLimit);
            current_manifest = id;
        }
        return manifest_data;
    }

    explicit Impl(const std::filesystem::path& path)
        : file(book::open_input(path)),
          reader(file, {kCompact, kPaged, kSegmented, kSignature, book::kCurrent, kLegacy}) {
        dir.open(reader);
        postings.resize(dir.frames.size() * (dir.pages ? kPageCount : 1));
    }

    std::vector<std::string> postings;

    std::vector<unsigned char> candidates(std::string_view query, size_t shard) {
        if (query.size() < 6 || !dir.frames[shard]) {
            return {};
        }
        std::vector<unsigned char> result(dir.groups(shard), 0xff);
        // A prefix suffices for exclusion. Bound work for very long queries.
        grams(query.substr(0, 64), [&](size_t bit) {
            const unsigned page = dir.pages ? static_cast<unsigned>(bit / kPageWidth) : 0;
            auto& data = postings[dir.pages ? shard * kPageCount + page : shard];
            if (data.empty()) {
                data = dir.read_page(reader, shard, page);
            }
            if (dir.bucket_first) {
                const auto offset = 12 + (bit % kPageWidth) * result.size();
                for (size_t i = 0; i < result.size(); ++i) {
                    result[i] &= data[offset + i];
                }
                return;
            }
            const auto stride = dir.pages ? page_length(page) : kBuckets;
            const auto offset = dir.pages ? 12 + bit % kPageWidth : kTag6.size() + bit;
            for (size_t i = 0; i < result.size(); ++i) {
                result[i] &= data[offset + i * stride];
            }
        });
        return result;
    }

    const KeyTable& keys(unsigned id) {
        if (cached == id) {
            return table;
        }
        book::Record record(reader.chunk(id, objects::kMetadataLimit));
        KeyTable next;
        record.list(next.names, 100000, [&](std::string& key) {
            record(key);
            require(!key.empty() && key.size() <= 1024 &&
                        next.positions.emplace(key, next.positions.size()).second,
                    "invalid publication node key");
        });
        if (record.more()) {
            transfer_sources(record, next.sources, static_cast<unsigned>(next.names.size()));
        }
        record.finish();
        require(!next.names.empty(), "empty key table");
        table = std::move(next);
        cached = id;
        return table;
    }
};

PublicationReader::PublicationReader(const std::filesystem::path& path)
    : impl(std::make_unique<Impl>(path)) {}

PublicationReader::~PublicationReader() = default;
PublicationReader::PublicationReader(PublicationReader&&) noexcept = default;
PublicationReader& PublicationReader::operator=(PublicationReader&&) noexcept = default;

std::span<const PublicationEntry> PublicationReader::entries() const& {
    return impl->dir.entries;
}

BookIO PublicationReader::stats() const {
    return impl->reader.stats;
}

PassageSource PublicationReader::source(const ContentRef& ref) {
    const auto index = locate(ref);
    const auto& records = impl->table.sources;
    return records.empty() ? PassageSource{} : records.at(index);
}

size_t PublicationReader::locate(const ContentRef& ref) {
    const auto i = impl->dir.lookup({ref.document, ref.revision});
    const auto& positions = impl->keys(impl->dir.payloads[i].keys).positions;
    const auto found = positions.find(ref.node);
    if (found == positions.end()) {
        throw Error(ErrorCode::range, "unknown publication node: " + ref.node);
    }
    return found->second;
}

DocumentSnapshot PublicationReader::load(const PublicationEntry& entry) {
    const auto i = impl->dir.lookup({entry.document, entry.revision});
    const auto& payload = impl->dir.payloads[i];
    const auto& keys = impl->keys(payload.keys);
    if (impl->reader.format != kLegacy) {
        auto doc = materialize(impl->reader, payload);
        require(doc.blocks.size() == keys.names.size(), "publication key count mismatch");
        return {std::move(doc), entry.document, entry.revision, keys.names};
    }
    std::string bytes;
    for (size_t j = 0; j < payload.chunks.size(); ++j) {
        auto data = impl->reader.chunk(payload.chunks[j], objects::kFrameBytes);
        require(j + 1 == payload.chunks.size() || data.size() == objects::kFrameBytes,
                "short publication frame");
        bytes += data;
    }
    require(!is_book(bytes), "nested publication book");
    auto doc = decode(bytes);
    require(doc.blocks.size() == keys.names.size(), "publication key count mismatch");
    return {std::move(doc), entry.document, entry.revision, keys.names};
}

std::span<const Shelf> PublicationReader::shelves() const& {
    return impl->dir.shelves;
}

std::vector<FontResource> PublicationReader::fonts(const PublicationEntry& entry) {
    if (impl->reader.format == kLegacy) {
        auto snapshot = load(entry);
        return snapshot.view().document().fonts;
    }
    const auto& payload = impl->dir.payloads[impl->dir.lookup({entry.document, entry.revision})];
    return objects::fonts(impl->manifest(payload.manifest), [&](unsigned i) {
        require(i < payload.chunks.size());
        return impl->reader.chunk(payload.chunks[i], objects::kFrameBytes);
    });
}

Block PublicationReader::block(const ContentRef& ref) {
    auto index = locate(ref);
    if (impl->reader.format == kLegacy) {
        auto snapshot = load({ref.document, ref.revision});
        return snapshot.view().document().blocks.at(index);
    }
    const auto& payload = impl->dir.payloads[impl->dir.lookup({ref.document, ref.revision})];
    return objects::block(impl->manifest(payload.manifest), index, [&](unsigned i) {
        require(i < payload.chunks.size());
        return impl->reader.chunk(payload.chunks[i], objects::kFrameBytes);
    });
}

void PublicationReader::visit_hits(std::string_view query,
                                   const std::function<bool(const SearchHit&)>& visit,
                                   std::span<const unsigned> scope) {
    require(impl->reader.format != kLegacy, "legacy snapshot requires migration before search");

    search::Query prepared(query);
    std::vector<bool> selected;
    if (!scope.empty()) {
        const auto tree = shelves();
        std::vector<bool> active(tree.size());
        for (auto id : scope) {
            require(id < tree.size(), "invalid shelf index");
            active[id] = true;
        }
        // Reverse postorder reaches every parent before its children, even for shared shelves.
        selected.resize(entries().size());
        for (size_t i = tree.size(); i-- > 0;) {
            if (!active[i]) {
                continue;
            }
            for (auto child : tree[i].children) {
                active[child] = true;
            }
            for (auto entry : tree[i].documents) {
                selected[entry] = true;
            }
        }
    }
    std::vector<unsigned char> candidates;
    size_t loaded = impl->dir.frames.size();
    bool more = true;
    for (size_t i = 0; i < impl->dir.entries.size() && more; ++i) {
        if (!selected.empty() && !selected[i]) {
            continue;
        }
        const auto& e = impl->dir.entries[i];
        const auto& p = impl->dir.payloads[i];
        if (!prepared.may_match(p.filter)) {
            continue;
        }
        // Load only on the first surviving revision in this shard. A scoped
        // search or early callback stop can leave all other frames untouched.
        const size_t shard = i / impl->dir.width;
        if (loaded != shard) {
            candidates = impl->candidates(query, shard);
            loaded = shard;
        }
        const size_t local = i % impl->dir.width;
        if (!candidates.empty() && !(candidates[local / 8] & (1u << (local % 8)))) {
            continue;
        }
        auto read = [&](unsigned index, size_t budget) {
            return impl->read_text(i, index, budget);
        };
        prepared.visit(
            *impl->segment(p.segment),
            [&](unsigned index, unsigned begin, unsigned end) {
                const auto& keys = impl->keys(p.keys);
                require(index < keys.names.size(), "invalid search block");
                more = visit({{e.document, e.revision, keys.names[index]}, begin, end});
                return more;
            },
            read);
    }
}

std::vector<SearchHit>
PublicationReader::search(std::string_view query, size_t limit, std::span<const unsigned> scope) {
    require(limit <= search::kMaxHits, "search result limit exceeds 100000");
    std::vector<SearchHit> hits;
    if (limit) {
        visit_hits(
            query,
            [&](const SearchHit& hit) {
                hits.push_back(hit);
                return hits.size() < limit;
            },
            scope);
    }
    return hits;
}
} // namespace typiset
