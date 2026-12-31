#pragma once
#include <typiset/error.hpp>
#include "utf8.hpp"
#include <hb-subset.h>
#include <memory>
#include <algorithm>
#include <iomanip>
#include <locale>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <tuple>
#include <typiset/typiset.hpp>

namespace typiset::pdf_fonts {
using std::to_string;

inline void hex16(std::string& out, unsigned value) {
    constexpr char digits[] = "0123456789ABCDEF";
    for (int s = 12; s >= 0; s -= 4) {
        out.push_back(digits[(value >> s) & 15]);
    }
}

inline void utf16(std::string& out, unsigned cp) {
    if (cp > 0x10ffff || (cp >= 0xd800 && cp <= 0xdfff)) {
        throw Error(ErrorCode::pdf, "invalid Unicode scalar in PDF font");
    }
    if (cp <= 0xffff) {
        hex16(out, cp);
    } else {
        cp -= 0x10000;
        hex16(out, 0xd800 + (cp >> 10));
        hex16(out, 0xdc00 + (cp & 1023));
    }
}

// Runs own their cluster strings for the duration of PDF export. The same
// ligature glyph may represent different input strings or kerned advances.
struct Coverage {
    using Key = std::tuple<unsigned, int, std::string_view>;
    std::map<Key, unsigned> shaped;
    // Nominal glyph table index to compact PDF character ID.
    std::map<size_t, unsigned> nominal;

    static size_t lookup(const FontResource& font, unsigned cp, bool math = false) {
        const auto& glyphs = font.glyphs;
        const auto it = std::lower_bound(
            glyphs.begin(), glyphs.end(), cp, [](const FontGlyph& g, unsigned value) {
                return g.codepoint < value;
            });
        if (it != glyphs.end() && it->codepoint == cp && (!math || it->advance > 0)) {
            return size_t(it - glyphs.begin());
        }
        if (math && cp != '?') {
            return lookup(font, '?', true);
        }
        throw Error(ErrorCode::pdf, "character missing from embedded PDF font");
    }

    static Key key(const Run& run) {
        return {run.gid, run.advance, run.content};
    }
};

inline std::string unicode_map(const std::vector<std::string>& entries) {
    std::string map = "/CIDInit /ProcSet findresource begin\n12 dict begin\nbegincmap\n"
                      "/CIDSystemInfo << /Registry (Adobe) /Ordering (UCS) /Supplement 0 >> "
                      "def\n"
                      "/CMapName /Adobe-Identity-UCS def\n/CMapType 2 def\n"
                      "1 begincodespacerange\n<0000> <FFFF>\nendcodespacerange\n";
    // Continuation glyphs have no independent Unicode value.
    size_t count = 0;
    std::string chunk;
    for (size_t i = 0; i < entries.size(); ++i) {
        if (!entries[i].empty()) {
            chunk += '<';
            hex16(chunk, unsigned(i + 1));
            chunk += "> <" + entries[i] + ">\n";
            ++count;
        }
        if (count == 100 || (count && i + 1 == entries.size())) {
            map += to_string(count) + " beginbfchar\n" + chunk + "endbfchar\n";
            chunk.clear();
            count = 0;
        }
    }
    return map + "endcmap\nCMapName currentdict /CMap defineresource pop\nend\nend\n";
}

// Read descriptor metrics directly from the subset in 1/1000 em. No font
// library or installed fonts are needed in the standalone PDF reader.
inline std::string metrics(std::string_view ttf) {
    auto u16 = [&](size_t p) {
        if (p > ttf.size() || ttf.size() - p < 2) {
            throw Error(ErrorCode::pdf, "truncated font metric");
        }
        return unsigned((static_cast<unsigned char>(ttf[p]) << 8) |
                        static_cast<unsigned char>(ttf[p + 1]));
    };
    auto u32 = [&](size_t p) {
        return (u16(p) << 16) | u16(p + 2);
    };
    if (u32(0) != 0x10000 && u32(0) != 0x74727565) {
        throw Error(ErrorCode::pdf, "PDF requires TrueType outlines");
    }
    size_t head = 0;
    size_t hhea = 0;
    unsigned table_count = u16(4);
    for (unsigned i = 0; i < table_count; ++i) {
        const size_t record = 12 + i * 16;
        auto offset = u32(record + 8);
        auto size = u32(record + 12);
        if (offset > ttf.size() || size > ttf.size() - offset) {
            throw Error(ErrorCode::pdf, "invalid TrueType directory in PDF");
        }
        if (ttf.substr(record, 4) == "head" && size >= 44) {
            head = offset;
        }
        if (ttf.substr(record, 4) == "hhea" && size >= 8) {
            hhea = offset;
        }
    }
    if (!head || !hhea || !u16(head + 18)) {
        throw Error(ErrorCode::pdf, "missing TrueType metrics in PDF");
    }
    auto metric = [&](size_t p) {
        int i = int(u16(p));
        if (i >= 32768) {
            i -= 65536;
        }
        return to_string(i * 1000 / int(u16(head + 18)));
    };
    return " /FontBBox [" + metric(head + 36) + " " + metric(head + 38) + " " + metric(head + 40) +
           " " + metric(head + 42) + "] /Ascent " + metric(hhea + 4) + " /Descent " +
           metric(hhea + 6) + " /CapHeight " + metric(hhea + 4);
}

inline std::string stream(const std::string& data, bool ttf = false) {
    auto size = to_string(data.size());
    return "<< /Length " + size + (ttf ? " /Length1 " + size : "") + " >>\nstream\n" + data +
           "\nendstream";
}

// Shaped display lists already identify every glyph. Retaining IDs keeps
// CIDToGIDMap valid while HarfBuzz closes over composite components.
inline std::string page_subset(const FontResource& font, const Coverage& coverage) {
    if (font.data.size() < 256 * 1024 ||
        (coverage.shaped.size() + coverage.nominal.size()) * 2 >= font.glyphs.size()) {
        return {};
    }
    using Blob = std::unique_ptr<hb_blob_t, decltype(&hb_blob_destroy)>;
    using Face = std::unique_ptr<hb_face_t, decltype(&hb_face_destroy)>;
    using Input = std::unique_ptr<hb_subset_input_t, decltype(&hb_subset_input_destroy)>;
    Blob data(hb_blob_create(font.data.data(),
                             static_cast<unsigned>(font.data.size()),
                             HB_MEMORY_MODE_READONLY,
                             nullptr,
                             nullptr),
              hb_blob_destroy);
    Face face(hb_face_create(data.get(), 0), hb_face_destroy);
    Input input(hb_subset_input_create_or_fail(), hb_subset_input_destroy);
    if (!input) {
        return {};
    }
    hb_subset_input_set_flags(input.get(), HB_SUBSET_FLAGS_RETAIN_GIDS);
    auto* glyphs = hb_subset_input_glyph_set(input.get());
    for (const auto& item : coverage.nominal) {
        const auto gid = font.glyphs.at(item.first).gid;
        if (gid >= hb_face_get_glyph_count(face.get())) {
            return {};
        }
        hb_set_add(glyphs, gid);
    }
    for (const auto& item : coverage.shaped) {
        const auto gid = std::get<0>(item.first);
        if (gid >= hb_face_get_glyph_count(face.get())) {
            return {};
        }
        hb_set_add(glyphs, gid);
    }
    if (!hb_set_allocation_successful(glyphs)) {
        return {};
    }
    Face subset(hb_subset_or_fail(face.get(), input.get()), hb_face_destroy);
    if (!subset) {
        return {};
    }
    Blob output(hb_face_reference_blob(subset.get()), hb_blob_destroy);
    unsigned size = 0;
    const char* bytes = hb_blob_get_data(output.get(), &size);
    if (!bytes || !size || size >= font.data.size()) {
        return {};
    }
    return {bytes, size};
}

inline std::string embed(std::vector<std::string>& objects,
                         const FontResource& font,
                         size_t index,
                         Coverage& coverage) {
    const auto nominal = coverage.nominal.size();
    if (!nominal && coverage.shaped.empty()) {
        return {};
    }
    if (nominal + coverage.shaped.size() > 65535) {
        throw Error(ErrorCode::pdf, "invalid PDF font coverage");
    }
    std::string name(6, 'A');
    size_t n = index;
    for (char& c : name) {
        c = char('A' + n % 26);
        n /= 26;
    }
    name += "+";
    for (unsigned char c : font.name) {
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
            c == '-' || c == '_') {
            name += char(c);
        }
        if (name.size() == 63) {
            break;
        }
    }
    if (name.size() == 7) {
        name += "TyPiSet";
    }
    std::string widths;
    std::string gids(2, '\0');
    std::vector<std::string> entries;
    auto append = [&](unsigned gid, int advance) {
        if (gid > 65535 || advance < 0) {
            throw Error(ErrorCode::pdf, "invalid PDF glyph map");
        }
        gids += char(gid >> 8);
        gids += char(gid & 255);
        widths += to_string(advance) + " ";
        entries.emplace_back();
    };
    // CID zero is .notdef. Keep nominal CIDs in scalar order for legacy runs.
    for (auto& [i, cid] : coverage.nominal) {
        const auto& g = font.glyphs[i];
        if (i && g.codepoint <= font.glyphs[i - 1].codepoint) {
            throw Error(ErrorCode::pdf, "invalid PDF glyph order");
        }
        append(g.gid, g.advance);
        cid = unsigned(entries.size());
        utf16(entries.back(), g.codepoint);
    }
    for (auto& [key, cid] : coverage.shaped) {
        const auto& [gid, advance, cluster] = key;
        append(gid, advance);
        cid = unsigned(entries.size());
        for (size_t pos = 0; pos < cluster.size();) {
            utf16(entries.back(), next_utf8(cluster, pos));
        }
    }
    auto add = [&](std::string obj) {
        objects.push_back(std::move(obj));
        return to_string(objects.size()) + " 0 R";
    };
    const auto descriptor_metrics = metrics(font.data);
    const auto subset = page_subset(font, coverage);
    const auto file = add(stream(subset.empty() ? font.data : subset, true));
    const auto descriptor =
        add("<< /Type /FontDescriptor /FontName /" + name + " /Flags 4 /ItalicAngle 0 /StemV 80" +
            descriptor_metrics + " /FontFile2 " + file + " >>");
    const auto mapping = add(stream(gids));
    const auto unicode = add(stream(unicode_map(entries)));
    const auto descendant =
        add("<< /Type /Font /Subtype /CIDFontType2 /BaseFont /" + name +
            " /CIDSystemInfo << /Registry (Adobe) /Ordering (Identity) "
            "/Supplement 0 >>"
            " /FontDescriptor " +
            descriptor + " /CIDToGIDMap " + mapping + " /DW 1000 /W [1 [" + widths + "]] >>");
    const auto composite = add("<< /Type /Font /Subtype /Type0 /BaseFont /" + name +
                               " /Encoding /Identity-H /DescendantFonts [" + descendant +
                               "] /ToUnicode " + unicode + " >>");
    return " /U" + to_string(index) + " " + composite;
}

inline std::string
show(const FontResource& font, const Line& line, const Run& run, int y, const Coverage& coverage) {
    const auto& glyphs = font.glyphs;
    std::string codes;
    if (!run.gid && run.content.empty()) {
        return {};
    }
    int64_t nominal_width = 0;
    if (run.gid) {
        hex16(codes, coverage.shaped.at(Coverage::key(run)));
    }
    for (size_t pos = 0; !run.gid && pos < run.content.size();) {
        unsigned cp = next_utf8(run.content, pos);
        const auto index = Coverage::lookup(font, cp);
        nominal_width += glyphs[index].advance;
        hex16(codes, coverage.nominal.at(index));
    }
    const auto style = run.face ? static_cast<Face>(run.face) : line.face;
    std::ostringstream command;
    command.imbue(std::locale::classic());
    const bool continuation = !line.bidi && run.gid && run.content.empty();
    if (continuation) {
        command << "/Span << /ActualText <FEFF> >> BDC ";
    }
    command << std::fixed << std::setprecision(5) << "q ";
    const bool synthesize_bold =
        (style == Face::bold || style == Face::bold_italic) && font.style != 2 && font.style != 4;
    const bool synthesize_italic =
        (style == Face::italic || style == Face::bold_italic) && font.style != 3 && font.style != 4;
    if (synthesize_bold) {
        command << line.size * .027 << " w 1 j ";
    }
    command << "BT /U" << run.font << " " << line.size << " Tf 0 Tw ";
    if (synthesize_bold) {
        command << "2 Tr ";
    }
    if (!run.gid && run.advance > 0 && nominal_width > 0) {
        command << 100.0 * run.advance / double(nominal_width) << " Tz ";
    }
    command << "1 0 " << (synthesize_italic ? "0.2" : "0") << " 1 " << line.x + run.offset << " ";
    if (run.rise != 0.0) {
        command << (y + run.rise);
    } else {
        command << y;
    }
    command << " Tm <" << codes << "> Tj ET Q\n";
    if (continuation) {
        command << "EMC\n";
    }
    return command.str();
}
} // namespace typiset::pdf_fonts
