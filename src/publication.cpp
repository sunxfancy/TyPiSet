#include "book_frames.hpp"
#include "objects.hpp"
#include "utf8.hpp"
#include "search_segment.hpp"
#include <typiset/publication.hpp>
#include <fstream>

namespace typiset {
std::string encode_reflow(const Document&, size_t);

namespace {
using book::require;
constexpr std::string_view kSignature = "TYPSNAP2", kLegacy = "TYPSNAP1";
using Identity = std::pair<std::string, std::string>;

// A negative trigram filter skips unrelated segments. Exact hits always come from postings.
constexpr size_t kFilterBytes = 256;

void mark(std::string& bits, std::string_view text) {
    unsigned window = 0;
    size_t n = 0;
    for (unsigned char c : text) {
        if (c >= 'A' && c <= 'Z') {
            c += 32;
        }
        window = ((window << 8) | c) & 0xffffff;
        if (++n < 3) {
            continue;
        }
        const auto bit = (window * 2654435761u) >> 21;
        bits[bit / 8] =
            static_cast<char>(static_cast<unsigned char>(bits[bit / 8]) | (1u << (bit % 8)));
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

    void append_root(book::FrameWriter& writer) {
        book::Record root;
        transfer(root, writer.next());
        writer.append(root.bytes);
    }

    void read(book::FrameReader& reader, unsigned root) {
        book::Record record(reader.chunk(root, objects::kMetadataLimit));
        transfer(record, root, reader.format == kLegacy);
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

    void transfer(book::Record& r, unsigned count, bool old = false) {
        unsigned n = static_cast<unsigned>(entries.size());
        r(n);
        require(n && n <= 4096, "invalid publication size");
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
                require(p.filter.size() == kFilterBytes);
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
        if (old) {
            shelves.emplace_back();
            for (unsigned i = 0; i < n; ++i) {
                shelves.back().documents.push_back(i);
            }
        } else {
            unsigned pos = 0;
            r.list(shelves, 65536, [&](Shelf& shelf) {
                r.list(shelf.documents, 4096, [&](unsigned& id) {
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

struct Store {
    book::FrameWriter& writer;
    book::FrameWriter::Candidates bodies, manifests, segments;
    Directory dir;

    explicit Store(book::FrameWriter& w) : writer(w) {
        dir.shelves.emplace_back();
    }

    void add(const Document& doc, PublicationEntry entry, const DocumentSnapshot* snapshot) {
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
        p.keys = writer.append(keys.bytes);
        auto manifest = objects::build(doc, [&](std::string_view bytes) {
            require(bytes.size() <= objects::kFrameBytes);
            p.chunks.push_back(writer.append(bytes, &bodies));
            return static_cast<unsigned>(p.chunks.size() - 1);
        });
        require(manifest.size() <= objects::kMetadataLimit);
        p.manifest = writer.append(manifest, &manifests);
        p.filter.resize(kFilterBytes);
        for (const auto& block : doc.blocks) {
            mark(p.filter, block.text);
        }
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
                              const Document& doc,
                              std::string id,
                              std::string revision) {
    if (id.empty() || revision.empty()) {
        // Deterministic import fallback. Explicit document IDs preserve identity across edits.
        const auto encoded = encode_reflow(doc, objects::kPayloadLimit);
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
    store.add(doc, {std::move(id), std::move(revision)}, nullptr);
    store.dir.append_root(writer);
}

Document book::read_publication(FrameReader& reader, unsigned root) {
    Directory dir;
    dir.read(reader, root);
    require(dir.entries.size() == 1);
    return materialize(reader, dir.payloads.front());
}

std::string encode_publication(std::span<const DocumentSnapshot> snapshots) {
    require(!snapshots.empty() && snapshots.size() <= 4096, "invalid publication size");
    book::FrameWriter writer;
    Store store(writer);
    for (const auto& snapshot : snapshots) {
        auto ref = snapshot.reference(0);
        store.add(snapshot.view().document(), {ref.document, ref.revision}, &snapshot);
    }
    store.dir.append_root(writer);
    return writer.seal(kSignature);
}

std::string merge_publications(std::span<const std::filesystem::path> paths, BookIO* io) {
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
        std::ifstream file(path, std::ios::binary);
        book::FrameReader reader(file, {kSignature, book::kCurrent});
        Directory input;
        input.open(reader);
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
            payload.segment = copy(payload.segment, book::kMaxChunk, segments);
            for (auto& id : payload.chunks) {
                id = copy(id, objects::kFrameBytes, bodies);
            }
            const auto [it, added] =
                seen.emplace(Identity{entry.document, entry.revision}, result.entries.size());
            mapping.push_back(static_cast<unsigned>(it->second));
            if (added) {
                require(result.entries.size() < 4096, "merged publication too large");
                result.entries.push_back(entry);
                result.payloads.push_back(std::move(payload));
            } else {
                const auto& prior = result.payloads[it->second];
                require(payload == prior, "conflicting publication revision");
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
    result.append_root(writer);
    auto bytes = writer.seal(kSignature);
    if (io) {
        *io = stats;
    }
    return bytes;
}

struct PublicationReader::Impl {
    std::ifstream file;
    book::FrameReader reader;
    Directory dir;

    struct KeyTable {
        std::vector<std::string> names;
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
        : file(path, std::ios::binary), reader(file, {kSignature, book::kCurrent, kLegacy}) {
        dir.open(reader);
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

std::span<const PublicationEntry> PublicationReader::entries() const& {
    return impl->dir.entries;
}

BookIO PublicationReader::stats() const {
    return impl->reader.stats;
}

size_t PublicationReader::locate(const ContentRef& ref) {
    const auto i = impl->dir.index.at({ref.document, ref.revision});
    return impl->keys(impl->dir.payloads[i].keys).positions.at(ref.node);
}

DocumentSnapshot PublicationReader::load(const PublicationEntry& entry) {
    const auto i = impl->dir.index.at({entry.document, entry.revision});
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
    const auto& payload = impl->dir.payloads[impl->dir.index.at({entry.document, entry.revision})];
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
    const auto& payload = impl->dir.payloads[impl->dir.index.at({ref.document, ref.revision})];
    return objects::block(impl->manifest(payload.manifest), index, [&](unsigned i) {
        require(i < payload.chunks.size());
        return impl->reader.chunk(payload.chunks[i], objects::kFrameBytes);
    });
}

void PublicationReader::visit_hits(std::string_view query,
                                   const std::function<bool(const SearchHit&)>& visit) {
    require(impl->reader.format != kLegacy, "legacy snapshot requires migration before search");

    require(!query.empty() && query.size() <= 8 * 1024 * 1024, "invalid search query length");
    for (size_t i = 0; i < query.size();) {
        next_utf8(query, i);
    }
    std::string required(kFilterBytes, 0);
    mark(required, query);
    bool more = true;
    for (size_t i = 0; i < impl->dir.entries.size() && more; ++i) {
        const auto& e = impl->dir.entries[i];
        const auto& p = impl->dir.payloads[i];
        bool possible = true;
        for (size_t j = 0; j < kFilterBytes; ++j) {
            if ((p.filter[j] & required[j]) != required[j]) {
                possible = false;
                break;
            }
        }
        if (!possible) {
            continue;
        }
        typiset::search::query(impl->reader.chunk(p.segment),
                               query,
                               [&](unsigned index, unsigned begin, unsigned end) {
                                   const auto& keys = impl->keys(p.keys);
                                   require(index < keys.names.size(), "invalid search block");
                                   more = visit(
                                       {{e.document, e.revision, keys.names[index]}, begin, end});
                                   return more;
                               });
    }
}

std::vector<SearchHit> PublicationReader::search(std::string_view query, size_t limit) {
    require(limit <= 100000, "search result limit exceeds 100000");
    std::vector<SearchHit> hits;
    if (limit) {
        visit_hits(query, [&](const SearchHit& hit) {
            hits.push_back(hit);
            return hits.size() < limit;
        });
    }
    return hits;
}
} // namespace typiset
