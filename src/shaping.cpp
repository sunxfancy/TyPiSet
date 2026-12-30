#include "shaping.hpp"
#include "utf8.hpp"
#include <typiset/typiset.hpp>

#include <hb-ot.h>
#include <hb.h>

#include <algorithm>
#include <climits>
#include <memory>
#include <stdexcept>
#include <string>

namespace typiset {
namespace {
thread_local bool disable_ligatures = false;
thread_local std::string shape_language = "und";
} // namespace

namespace engine {
void set_shape_options(bool disable, const char* language) {
    disable_ligatures = disable;
    shape_language = language && *language ? language : "und";
}
} // namespace engine

namespace {
void shape_run(hb_font_t* font,
               hb_buffer_t* buf,
               std::string_view text,
               size_t begin,
               size_t end,
               hb_script_t script,
               bool rtl,
               bool small_caps,
               std::vector<Cluster>& out) {
    hb_buffer_reset(buf);
    hb_buffer_set_direction(buf, rtl ? HB_DIRECTION_RTL : HB_DIRECTION_LTR);
    hb_buffer_set_script(buf, script);
    hb_buffer_set_language(buf, hb_language_from_string(shape_language.c_str(), -1));
    hb_feature_t features[1]{};
    unsigned feature_count = 0;
    if (disable_ligatures) {
        features[0].tag = HB_TAG('l', 'i', 'g', 'a');
        features[0].value = 0;
        features[0].start = 0;
        features[0].end = unsigned(-1);
        feature_count = 1;
    }
    hb_buffer_set_cluster_level(buf, HB_BUFFER_CLUSTER_LEVEL_MONOTONE_GRAPHEMES);
    hb_buffer_set_flags(buf, HB_BUFFER_FLAG_REMOVE_DEFAULT_IGNORABLES);
    // Supply the whole string so HarfBuzz returns original byte indices.
    hb_buffer_add_utf8(buf, text.data(), int(text.size()), unsigned(begin), int(end - begin));
    hb_feature_t caps[2]{};
    const hb_feature_t* shape_features = feature_count ? features : nullptr;
    unsigned shape_count = feature_count;
    if (small_caps) {
        if (feature_count) {
            caps[0] = features[0];
        }
        caps[feature_count] = {HB_TAG('s', 'm', 'c', 'p'), 1, HB_FEATURE_GLOBAL_START,
                               HB_FEATURE_GLOBAL_END};
        shape_features = caps;
        shape_count = feature_count + 1;
    }
    if (!hb_buffer_allocation_successful(buf) ||
        !hb_shape_full(font, buf, shape_features, shape_count, nullptr) ||
        !hb_buffer_allocation_successful(buf)) {
        throw std::runtime_error("HarfBuzz shaping failed");
    }

    unsigned count = 0;
    const auto* info = hb_buffer_get_glyph_infos(buf, &count);
    const auto* pos = hb_buffer_get_glyph_positions(buf, nullptr);
    const auto first = out.size();
    for (unsigned i = 0; i < count; ++i) {
        if (!info[i].codepoint) {
            throw std::runtime_error("missing shaped glyph at UTF-8 byte " +
                                     std::to_string(info[i].cluster));
        }
        if (i == 0 || info[i].cluster != info[i - 1].cluster) {
            out.push_back({info[i].cluster, end, {}});
        }
        out.back().glyphs.push_back(
            {info[i].codepoint, pos[i].x_advance, pos[i].x_offset, pos[i].y_offset});
    }
    if (rtl) {
        std::reverse(out.begin() + static_cast<std::ptrdiff_t>(first), out.end());
    }
    // Removed formatting controls still belong to the source range.
    if (first == out.size()) {
        out.push_back({begin, end, {}});
    }
    out[first].byte = begin;
    for (size_t i = first + 1; i < out.size(); ++i) {
        out[i - 1].end = out[i].byte;
    }
}
} // namespace

std::vector<Cluster> shape_text(const FontResource& font,
                               std::string_view text,
                               bool rtl,
                               bool small_caps) {
    if (text.empty()) {
        return {};
    }
    if (text.size() > INT_MAX || font.data.size() > UINT_MAX) {
        throw std::runtime_error("shaping input too large");
    }
    std::unique_ptr<hb_blob_t, decltype(&hb_blob_destroy)> blob(
        hb_blob_create_or_fail(font.data.data(),
                               unsigned(font.data.size()),
                               HB_MEMORY_MODE_READONLY,
                               nullptr,
                               nullptr),
        hb_blob_destroy);
    std::unique_ptr<hb_face_t, decltype(&hb_face_destroy)> face(
        blob ? hb_face_create_or_fail(blob.get(), 0) : nullptr, hb_face_destroy);
    if (!face || !hb_face_get_glyph_count(face.get())) {
        throw std::runtime_error("invalid embedded font for shaping");
    }
    std::unique_ptr<hb_font_t, decltype(&hb_font_destroy)> f(hb_font_create(face.get()),
                                                             hb_font_destroy);
    hb_ot_font_set_funcs(f.get());
    hb_font_set_scale(f.get(), 1000, 1000);
    std::unique_ptr<hb_buffer_t, decltype(&hb_buffer_destroy)> buf(hb_buffer_create(),
                                                                   hb_buffer_destroy);

    // Marks, joiners and punctuation follow the previous strong script.
    // Leading neutral characters take the first strong script in this span.
    auto* unicode = hb_unicode_funcs_get_default();
    hb_script_t script = HB_SCRIPT_COMMON;
    std::vector<Cluster> out;
    size_t start = 0;
    for (size_t at = 0; at < text.size();) {
        const size_t byte = at;
        auto next = hb_unicode_script(unicode, next_utf8(text, at));
        if (next == HB_SCRIPT_COMMON || next == HB_SCRIPT_INHERITED || next == HB_SCRIPT_UNKNOWN) {
            continue;
        }
        if (script != HB_SCRIPT_COMMON && script != next) {
            shape_run(f.get(), buf.get(), text, start, byte, script, rtl, small_caps, out);
            start = byte;
        }
        script = next;
    }
    shape_run(f.get(), buf.get(), text, start, text.size(), script, rtl, small_caps, out);
    return out;
}
} // namespace typiset
