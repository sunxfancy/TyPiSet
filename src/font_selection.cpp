#include "compiler_internal.hpp"
#include "grapheme.hpp"
#include <cstdlib>
#include <set>
#include <stdexcept>
#include <utility>

namespace typiset {
std::vector<FontResource> subset_fonts(const FontPaths&,
                                       const std::set<unsigned>&,
                                       int,
                                       std::set<std::vector<unsigned>>,
                                       bool = false);

void embed_fonts(Document& doc,
                 FontPaths paths,
                 const FontPaths& bold_fonts,
                 const FontPaths& italic_fonts) {
    std::set<unsigned> points;
    std::set<unsigned> bold;
    std::set<unsigned> italic;
    std::set<std::vector<unsigned>> groups[4];
    bool required = !paths.empty() || !bold_fonts.empty() || !italic_fonts.empty();
    for (auto& b : doc.blocks) {
        required = required || non_ascii(b.text);
        // Match the typesetter's block defaults, then apply inline byte ranges.
        const auto base =
            b.appearance.face ? Face(b.appearance.face)
            : (b.role == Role::tableHead || b.level || b.component.style == NodeStyle::heading)
                ? Face::bold
            : (b.component.style == NodeStyle::emphasis || b.role == Role::affiliation ||
               b.role == Role::keywords)
                ? Face::italic
                : Face::roman;
        auto span = b.appearance.spans.begin();
        for (auto [pos, end] : grapheme_ranges(b.text)) {
            while (span != b.appearance.spans.end() && int(pos) >= span->end) {
                ++span;
            }
            auto face = span != b.appearance.spans.end() && int(pos) >= span->start
                            ? Face(span->face)
                            : base;
            if (face == Face::boldItalic) {
                face = italic_fonts.empty() ? Face::bold : Face::italic;
            }
            std::vector<unsigned> cluster;
            while (pos < end) {
                auto cp = next_utf8(b.text, pos);
                if (cp == 0xad) {
                    cp = '-';
                }
                if (cp < 32 || cp == 0x200b || format_control(cp)) {
                    continue;
                }
                points.insert(cp);
                if (end > pos || !cluster.empty()) {
                    cluster.push_back(cp);
                }
                if (face == Face::bold && !bold_fonts.empty()) {
                    bold.insert(cp);
                }
                if (face == Face::italic && !italic_fonts.empty()) {
                    italic.insert(cp);
                }
            }
            if (cluster.size() > 1) {
                groups[0].insert(cluster);
                if ((face == Face::bold && !bold_fonts.empty()) ||
                    (face == Face::italic && !italic_fonts.empty())) {
                    groups[int(face)].insert(std::move(cluster));
                }
            }
        }
    }
    if (!required || points.empty()) {
        return;
    }
    if (paths.empty()) {
        if (const auto* env = std::getenv("TYPISET_FONT"); env && *env) {
            paths.emplace_back(env);
        } else {
            const char* candidates[] = {
#ifdef _WIN32
                "C:/Windows/Fonts/NotoSerifSC-VF.ttf",
                "C:/Windows/Fonts/NotoSansSC-VF.ttf",
                "C:/Windows/Fonts/simsun.ttc",
                "C:/Windows/Fonts/arial.ttf",
#elif defined(__APPLE__)
                "/Library/Fonts/NotoSerifSC.ttf",
                "/Library/Fonts/NotoSansSC.ttf",
                "/System/Library/Fonts/Supplemental/Arial.ttf",
#else
                "/usr/share/fonts/truetype/noto/NotoSerifSC-Regular.ttf",
                "/usr/share/fonts/truetype/noto/NotoSansSC-Regular.ttf",
                "/usr/share/fonts/truetype/wqy/wqy-zenhei.ttc",
                "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
#endif
            };
            for (auto p : candidates) {
                if (std::filesystem::is_regular_file(p)) {
                    paths.emplace_back(p);
                }
            }
        }
    }
    if (paths.empty()) {
        throw std::runtime_error("Unicode text needs --font FILE.ttf or TYPISET_FONT");
    }
    doc.fonts = subset_fonts(paths, points, 0, std::move(groups[0]), doc.article);
    for (auto& font : subset_fonts(bold_fonts, bold, 2, std::move(groups[2]))) {
        doc.fonts.push_back(std::move(font));
    }
    for (auto& font : subset_fonts(italic_fonts, italic, 3, std::move(groups[3]))) {
        doc.fonts.push_back(std::move(font));
    }
}
} // namespace typiset
