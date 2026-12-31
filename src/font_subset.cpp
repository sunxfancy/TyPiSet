#include <typiset/error.hpp>
#include "compiler_internal.hpp"
#include "path_utf8.hpp"

#include <hb-ot.h>
#include <hb-subset.h>
#include <hb.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <memory>
#include <set>
#include <sstream>
#include <stdexcept>

namespace typiset {
namespace {
using Blob = std::unique_ptr<hb_blob_t, decltype(&hb_blob_destroy)>;
using FontFace = std::unique_ptr<hb_face_t, decltype(&hb_face_destroy)>;
using Font = std::unique_ptr<hb_font_t, decltype(&hb_font_destroy)>;
using Input = std::unique_ptr<hb_subset_input_t, decltype(&hb_subset_input_destroy)>;

#include "cff_to_glyf.hpp"

std::string read_font(const std::filesystem::path& path) {
    // Use a native filesystem path so Windows does not reinterpret a UTF-8 path
    // as a filename in the active ANSI codepage.
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    auto length = file.tellg();
    if (length < 12 || length > 128 * 1024 * 1024) {
        throw Error(ErrorCode::io, "missing or oversized font", {.source = path_utf8(path)});
    }
    std::string data(static_cast<size_t>(length), '\0');
    if (!file.seekg(0).read(data.data(), static_cast<std::streamsize>(data.size()))) {
        throw Error(ErrorCode::io, "cannot read font", {.source = path_utf8(path)});
    }
    return data;
}

std::string font_name(hb_face_t* face) {
    char text[128]{};
    unsigned length = sizeof(text);
    hb_ot_name_get_utf8(face, HB_OT_NAME_ID_POSTSCRIPT_NAME, HB_LANGUAGE_INVALID, &length, text);
    std::string name;
    for (unsigned i = 0; i < length && name.size() < 55; ++i) {
        char c = text[i];
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
            c == '-') {
            name += c;
        }
    }
    return name.empty() ? "TyPiSetFont" : name;
}

void check_embedding(hb_face_t* face) {
    Blob glyf(hb_face_reference_table(face, HB_TAG('g', 'l', 'y', 'f')), hb_blob_destroy);
    if (!hb_blob_get_length(glyf.get()) && !cff::has_outlines(face)) {
        throw Error(ErrorCode::font, "expected TrueType glyf or OpenType CFF outlines");
    }
    Blob os2(hb_face_reference_table(face, HB_TAG('O', 'S', '/', '2')), hb_blob_destroy);
    unsigned length = 0;
    auto table = reinterpret_cast<const unsigned char*>(hb_blob_get_data(os2.get(), &length));
    if (!table || length < 10) {
        throw Error(ErrorCode::font, "cannot determine font embedding permissions");
    }
    const unsigned fs_type = (unsigned(table[8]) << 8) | table[9];
    if (fs_type & (0x0002 | 0x0100 | 0x0200)) {
        throw Error(ErrorCode::font, "font disallows subset outline embedding");
    }
}

FontResource subset(hb_face_t* face, const std::vector<unsigned>& chars, int style) {
    check_embedding(face);
    Input input(hb_subset_input_create_or_fail(), hb_subset_input_destroy);
    if (!input) {
        throw Error(ErrorCode::font, "cannot allocate font subset");
    }
    auto* unicodes = hb_subset_input_unicode_set(input.get());
    for (unsigned cp : chars) {
        hb_set_add(unicodes, cp);
    }
    if (!hb_set_allocation_successful(unicodes)) {
        throw Error(ErrorCode::font, "cannot allocate font character set");
    }
    // Keep small-cap substitutions so proceedings titles can use smcp.
    auto* features = hb_subset_input_set(input.get(), HB_SUBSET_SETS_LAYOUT_FEATURE_TAG);
    hb_set_add(features, HB_TAG('s', 'm', 'c', 'p'));
    hb_set_add(features, HB_TAG('c', '2', 's', 'c'));

    // The standalone reader consumes a static TrueType instance. Many Chinese
    // variable fonts have an ultralight default, so explicitly choose weight.
    if (hb_ot_var_get_axis_count(face)) {
        if (!hb_subset_input_pin_all_axes_to_default(input.get(), face)) {
            throw Error(ErrorCode::font, "cannot pin variable font axes");
        }
        auto pin = [&](hb_tag_t tag, float value) {
            hb_ot_var_axis_info_t axis{};
            if (!hb_ot_var_find_axis_info(face, tag, &axis)) {
                return false;
            }
            if (!hb_subset_input_pin_axis_location(
                    input.get(), face, tag, std::clamp(value, axis.min_value, axis.max_value))) {
                throw Error(ErrorCode::font, "cannot instantiate font axis");
            }
            return true;
        };
        pin(HB_OT_TAG_VAR_AXIS_WEIGHT, (style == 2 || style == 4) ? 700.f : 400.f);
        if ((style == 3 || style == 4) && !pin(HB_OT_TAG_VAR_AXIS_ITALIC, 1.f)) {
            pin(HB_OT_TAG_VAR_AXIS_SLANT, -12.f);
        }
    }

    FontFace reduced(hb_subset_or_fail(face, input.get()), hb_face_destroy);
    if (!reduced) {
        throw Error(ErrorCode::font, "HarfBuzz failed to subset font");
    }
    Blob bytes(cff::has_outlines(face) ? cff::convert(reduced.get())
                                       : hb_face_reference_blob(reduced.get()),
               hb_blob_destroy);
    unsigned size = 0;
    auto data = hb_blob_get_data(bytes.get(), &size);
    if (!data || size < 12) {
        throw Error(ErrorCode::font, "empty font subset");
    }

    // Reopen the serialized bytes: all glyph indices and widths must refer to
    // exactly the font program the PDF reader will see, not the source face.
    FontFace embedded(hb_face_create_or_fail(bytes.get(), 0), hb_face_destroy);
    if (!embedded || hb_ot_var_get_axis_count(embedded.get())) {
        throw Error(ErrorCode::font, "expected a static TrueType subset");
    }
    Font font(hb_font_create(embedded.get()), hb_font_destroy);
    hb_ot_font_set_funcs(font.get());
    hb_font_set_scale(font.get(), 1000, 1000);
    FontResource out{font_name(embedded.get()), std::string(data, size), {}, style};
    out.glyphs.reserve(chars.size());
    for (unsigned cp : chars) {
        hb_codepoint_t glyph = 0;
        if (!hb_font_get_nominal_glyph(font.get(), cp, &glyph) || !glyph || glyph > 65535) {
            throw Error(ErrorCode::font, "font subset lost a required glyph");
        }
        auto advance = hb_font_get_glyph_h_advance(font.get(), glyph);
        out.glyphs.push_back({cp, glyph, advance});
    }
    return out;
}
} // namespace

std::vector<FontResource> subset_fonts(const std::vector<std::filesystem::path>& paths,
                                       const std::set<unsigned>& codepoints,
                                       int style,
                                       std::set<std::vector<unsigned>> clusters,
                                       bool labels) {
    std::vector<FontResource> resources;
    auto needed = codepoints;
    for (const auto& path : paths) {
        if (needed.empty() && clusters.empty()) {
            break;
        }
        auto source = read_font(path);
        Blob blob(hb_blob_create_or_fail(source.data(),
                                         static_cast<unsigned>(source.size()),
                                         HB_MEMORY_MODE_READONLY,
                                         nullptr,
                                         nullptr),
                  hb_blob_destroy);
        if (!blob) {
            throw Error(ErrorCode::font, "cannot allocate font blob");
        }
        FontFace face(hb_face_create_or_fail(blob.get(), 0), hb_face_destroy);
        if (!face || !hb_face_get_glyph_count(face.get())) {
            throw Error(ErrorCode::font, "invalid font file");
        }
        Font font(hb_font_create(face.get()), hb_font_destroy);
        hb_ot_font_set_funcs(font.get());
        auto arabic_cp = [](unsigned cp) {
            return (cp >= 0x0600 && cp <= 0x06FF) || (cp >= 0x0750 && cp <= 0x077F) ||
                   (cp >= 0x08A0 && cp <= 0x08FF) || (cp >= 0xFB50 && cp <= 0xFDFF) ||
                   (cp >= 0xFE70 && cp <= 0xFEFF);
        };
        auto arabic_font = [](const std::filesystem::path& file) {
            auto name = file.filename().string();
            for (char& c : name) {
                if (c >= 'A' && c <= 'Z') {
                    c = char(c + 32);
                }
            }
            return name.find("arabic") != std::string::npos ||
                   name.find("naskh") != std::string::npos ||
                   name.find("kufi") != std::string::npos;
        };
        const bool script_face = arabic_font(path);
        const bool prefer_script =
            !script_face && std::any_of(paths.begin(), paths.end(), arabic_font);
        std::vector<unsigned> selected;
        for (unsigned cp : needed) {
            if (prefer_script && arabic_cp(cp)) {
                continue;
            }
            hb_codepoint_t glyph = 0;
            if (hb_font_get_nominal_glyph(font.get(), cp, &glyph) && glyph) {
                selected.push_back(cp);
            }
        }
        // Pagination, equation numbering and continued tables generate additional ASCII.
        // Optional glyphs must never make a specialist font fail coverage validation.
        if (labels && style == 0 && !selected.empty() && resources.empty()) {
            for (unsigned cp = 32; cp <= 126; ++cp) {
                hb_codepoint_t glyph = 0;
                if (!needed.contains(cp) && hb_font_get_nominal_glyph(font.get(), cp, &glyph) &&
                    glyph) {
                    selected.push_back(cp);
                }
            }
            std::sort(selected.begin(), selected.end());
        }
        // Keep the first complete font for each cluster even when an earlier
        // face already claimed its base or all its individual codepoints.
        for (auto it = clusters.begin(); it != clusters.end();) {
            bool whole = std::all_of(it->begin(), it->end(), [&](unsigned cp) {
                hb_codepoint_t gid = 0;
                return hb_font_get_nominal_glyph(font.get(), cp, &gid) && gid;
            });
            if (prefer_script && std::any_of(it->begin(), it->end(), arabic_cp)) {
                whole = false;
            }
            if (whole) {
                selected.insert(selected.end(), it->begin(), it->end());
                it = clusters.erase(it);
            } else {
                ++it;
            }
        }
        std::sort(selected.begin(), selected.end());
        selected.erase(std::unique(selected.begin(), selected.end()), selected.end());
        if (selected.empty()) {
            continue;
        }
        resources.push_back(subset(face.get(), selected, style));
        for (unsigned cp : selected) {
            needed.erase(cp);
        }
    }
    if (!style && !needed.empty()) {
        std::ostringstream message;
        message << "no font covers U+" << std::hex << std::uppercase << std::setfill('0')
                << std::setw(4) << *needed.begin() << "; add a fallback OpenType font";
        throw Error(ErrorCode::font, message.str());
    }
    return resources;
}
} // namespace typiset
