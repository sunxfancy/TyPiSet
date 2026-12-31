#include "objects.hpp"
#include "book_frames.hpp"
#include <optional>

namespace typiset::objects {
namespace {
using book::put;
using book::require;
constexpr size_t piece = 256 * 1024;
constexpr size_t metadata_limit = 8 * 1024 * 1024;
constexpr size_t payload_limit = 256 * 1024 * 1024;

// OB16 or OB18 | article | font count | block count | profile size | profile bytes
//      | first-frame offsets (one per font and block, plus end) | local frame IDs.
// Every offset is relative to the ID array. A block includes its own attachments
// only. The outer publication resolves IDs, checksums and decompresses frames.
struct Manifest {
    std::string_view data;
    unsigned article, fonts, blocks;
    std::string_view profiles;
    size_t offsets, ids;

    explicit Manifest(std::string_view bytes) : data(bytes) {
        require((data.starts_with("OB16") || data.starts_with("OB18")) &&
                    data.size() <= metadata_limit,
                "unknown publication object schema");
        article = book::get(data, 4);
        fonts = book::get(data, 8);
        blocks = book::get(data, 12);
        const auto size = book::get(data, 16);
        require(article <= 1 && fonts <= 16 && blocks && blocks <= 100000 && size >= 4 &&
                    size <= 16384,
                "invalid object manifest");
        offsets = 20 + size;
        ids = offsets + 4 * (fonts + blocks + 1);
        require(ids <= data.size() && (data.size() - ids) % 4 == 0 && start(0) == 0 &&
                    start(fonts + blocks) == (data.size() - ids) / 4,
                "invalid object directory");
        profiles = data.substr(20, size);
    }

    unsigned start(size_t group) const {
        return book::get(data, offsets + 4 * group);
    }

    void append(std::string& dest, size_t group, const Get& get) const {
        const auto first = start(group), end = start(group + 1);
        require(first < end && end <= (data.size() - ids) / 4, "invalid object range");
        for (auto i = first; i < end; ++i) {
            const auto frame = get(book::get(data, ids + 4 * i));
            require(!frame.empty() && frame.size() <= piece &&
                        frame.size() <= payload_limit - dest.size(),
                    "invalid publication object size");
            dest += frame;
        }
    }

    Document read(const Get& get, std::optional<size_t> index) const {
        if (index && *index >= blocks)
            throw std::out_of_range("publication block out of range");
        std::string bytes = "TYPS";
        put(bytes, data.starts_with("OB18") ? 18 : 16);
        put(bytes, article);
        put(bytes, index ? 0 : fonts);
        if (!index) {
            for (unsigned i = 0; i < fonts; ++i)
                append(bytes, i, get);
            require(profiles.size() + 4 <= payload_limit - bytes.size(),
                    "publication object budget exceeded");
            bytes.append(profiles);
        } else {
            put(bytes, 0);
        }
        const auto count = index ? 1U : blocks;
        put(bytes, count);
        std::vector<size_t> ends;
        ends.reserve(count);
        for (unsigned i = 0; i < count; ++i) {
            append(bytes, fonts + index.value_or(i), get);
            ends.push_back(bytes.size());
        }
        return detail::read_fields(bytes, ends, index.has_value());
    }
};
} // namespace

std::string build(const Document& doc, const Put& put_frame) {
    std::string manifest = detail::schema(doc) == 18 ? "OB18" : "OB16", offsets, ids;
    put(manifest, doc.article);
    put(manifest, doc.fonts.size());
    put(manifest, doc.blocks.size());
    detail::write_fields(doc, [&](detail::Part kind, std::string_view field) {
        if (kind == detail::Part::profiles) {
            put(manifest, field.size());
            manifest += field;
            return;
        }
        if (kind != detail::Part::attachment)
            put(offsets, ids.size() / 4);
        while (!field.empty()) {
            require(manifest.size() + offsets.size() + ids.size() + 8 <= metadata_limit,
                    "publication object directory too large");
            const auto bytes = field.substr(0, piece);
            put(ids, put_frame(bytes));
            field.remove_prefix(bytes.size());
        }
    });
    put(offsets, ids.size() / 4);
    manifest += offsets;
    manifest += ids;
    return manifest;
}

std::vector<FontResource> fonts(const std::string& manifest, const Get& get) {
    Manifest m(manifest);
    std::string data = "TYPS";
    put(data, m.fonts);
    for (unsigned i = 0; i < m.fonts; ++i)
        m.append(data, i, get);
    return detail::read_font_fields(data);
}

Document load(const std::string& manifest, const Get& get) {
    return Manifest(manifest).read(get, std::nullopt);
}

std::string text(const std::string& manifest, size_t index, size_t budget, const Get& get) {
    const Manifest m(manifest);
    require(index < m.blocks, "invalid text block");
    const auto group = m.fonts + index;
    auto id = m.start(group);
    const auto end = m.start(group + 1);
    require(id < end && end <= (m.data.size() - m.ids) / 4, "invalid text frame range");
    // OB16 and OB18 both start each block with level, role and UTF-8 byte count.
    auto next = [&] {
        require(id < end, "truncated block text");
        return get(book::get(m.data, m.ids + 4 * id++));
    };
    auto bytes = next();
    const auto length = book::get(bytes, 8);
    require(length && length <= budget, "invalid block text size");
    while (bytes.size() < 12 + length) {
        require(bytes.size() % piece == 0, "short block text frame");
        bytes += next();
    }
    bytes.erase(0, 12);
    bytes.resize(length);
    return bytes;
}

Block block(const std::string& manifest, size_t index, const Get& get) {
    auto doc = Manifest(manifest).read(get, index);
    return std::move(doc.blocks.front());
}
} // namespace typiset::objects
