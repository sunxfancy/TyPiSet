#pragma once

#include <typiset/typiset.hpp>
#include <functional>
#include <span>

namespace typiset::objects {
inline constexpr unsigned kFrameBytes = 256 * 1024;
inline constexpr unsigned kMetadataLimit = 8 * 1024 * 1024;
inline constexpr size_t kPayloadLimit = 256 * 1024 * 1024;

// Standalone document payloads only. Container detection belongs to decode().
std::string encode_reflow(const Document& doc, size_t limit);
Document decode_reflow(const std::string& bytes);

// Local frame references survive relocation of the containing publication.
using Put = std::function<unsigned(std::string_view)>;
using Get = std::function<std::string(unsigned)>;

std::string build(const Document& doc, const Put& put);
std::vector<FontResource> fonts(const std::string& manifest, const Get& get);
Document load(const std::string& manifest, const Get& get);
// Only the requested block and its formula/raster payloads are read. Complete
// document checks (font coverage, anchors, table/group membership) require load.
// Read only the text prefix, without decoding styles or attachments.
std::string text(const std::string& manifest, size_t index, size_t budget, const Get& get);
Block block(const std::string& manifest, size_t index, const Get& get);

namespace detail {
enum class Part { font, profiles, block, attachment };
using Sink = std::function<void(Part, std::string_view)>;
int schema(const Document& doc);
void write_fields(const Document& doc, const Sink& sink);
std::vector<FontResource> read_font_fields(const std::string& data);
Document read_fields(const std::string& data, std::span<const size_t> ends, bool detached);
} // namespace detail
} // namespace typiset::objects
