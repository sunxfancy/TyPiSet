#include <typiset/error.hpp>
#include "style_properties.hpp"
#include "compiler_internal.hpp"
#include "grapheme.hpp"
#include <cstdlib>
#include <set>
#include <stdexcept>
#include <utility>

namespace typiset {
void embed_fonts(Document& doc, const FontSources& fonts) {
    auto paths = fonts.regular;
    std::set<unsigned> glyphs[6];
    const FontPaths* sources[] = {&paths, nullptr, &fonts.bold, &fonts.italic, &fonts.bold_italic};
    auto& points = glyphs[0];
    std::set<std::vector<unsigned>> groups[6];
    bool wants_sans = false;
    bool listings = false;
    bool required = !paths.empty() || !fonts.bold.empty() || !fonts.italic.empty() ||
                    !fonts.bold_italic.empty();
    auto collect = [&](const Block& b) {
        required = required || non_ascii(b.text);
        // Match the typesetter's block defaults, then apply inline byte ranges.
        const auto base =
            b.appearance.face ? Face(b.appearance.face)
            : (b.role == Role::table_head || b.level || b.component.style == NodeStyle::heading)
                ? Face::bold
            : (b.component.style == NodeStyle::emphasis || b.role == Role::affiliation ||
               b.role == Role::keywords)
                ? Face::italic
                : Face::roman;
        // Include glyphs that can become styled at a different target width.
        // Keep the union of reachable faces without enumerating screen sizes.
        std::set<int> possible{int(base), b.appearance.face ? b.appearance.face : 1};
        for (const auto& rule : b.appearance.rules) {
            auto [property, value] = rule.declaration;
            if (property == CssDeclaration::face) {
                possible.insert(value);
            }
            if (static_cast<int>(property) == static_cast<int>(engine::Extra::fontset) &&
                value == 5) {
                wants_sans = true;
                possible.insert(5);
            }
            if (property == CssDeclaration::weight || property == CssDeclaration::slant) {
                auto before = possible;
                for (int face : before) {
                    int bits = face - 1;
                    possible.insert(1 + (property == CssDeclaration::weight
                                             ? ((bits & 2) | value)
                                             : ((bits & 1) | (value << 1))));
                }
            }
        }
        auto span = b.appearance.spans.begin();
        for (auto [pos, end] : grapheme_ranges(b.text)) {
            while (span != b.appearance.spans.end() && int(pos) >= span->end) {
                ++span;
            }
            bool selected[5]{};
            auto select = [&](int style) {
                if (style < 2 || style > 4) {
                    return;
                }
                if (style == 4 && fonts.bold_italic.empty()) {
                    style = fonts.italic.empty() ? 2 : 3;
                }
                if (!sources[style]->empty()) {
                    selected[style] = true;
                }
            };
            if (span != b.appearance.spans.end() && int(pos) >= span->start) {
                select(span->face);
            } else {
                for (int candidate : possible) {
                    select(candidate);
                }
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
                for (int style = 2; style <= 4; ++style) {
                    if (selected[style]) {
                        glyphs[style].insert(cp);
                    }
                }
                if (wants_sans) {
                    glyphs[5].insert(cp);
                }
            }
            if (cluster.size() > 1) {
                groups[0].insert(cluster);
                for (int style = 2; style <= 4; ++style) {
                    if (selected[style]) {
                        groups[style].insert(cluster);
                    }
                }
            }
        }
    };
    for (const auto& b : doc.blocks) {
        collect(b);
        listings |= b.component.style == NodeStyle::code;
        if (b.role == Role::table_head && b.component.continuation().empty() && non_ascii(b.text)) {
            const int locale = engine::extra(b.appearance, engine::Extra::locale, 1);
            if (locale == 3 || locale == 4) {
                Block label{};
                label.text = locale == 3 ? "续表" : "續表";
                collect(label);
            }
        }
        if (!b.component.continuation().empty()) {
            Block label{};
            label.text = b.component.continuation();
            label.component.style = NodeStyle::emphasis;
            collect(label);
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
                "/usr/share/fonts/truetype/wqy/wqy-microhei.ttc",
                "/usr/share/fonts/truetype/droid/DroidSansFallbackFull.ttf",
                "/usr/share/fonts/truetype/noto/NotoNaskhArabic-Regular.ttf",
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
        throw Error(ErrorCode::font, "Unicode text needs --font FILE.ttf or TYPISET_FONT");
    }
    doc.fonts = subset_fonts(paths, points, 0, std::move(groups[0]), doc.article);
    for (int style = 2; style <= 4; ++style) {
        for (auto& font :
             subset_fonts(*sources[style], glyphs[style], style, std::move(groups[style]))) {
            doc.fonts.push_back(std::move(font));
        }
    }
    // Keep the primary text face first for ordinary prose. Code selects
    // this fixed-pitch subset by its metrics, including after a roundtrip.
    if (listings) {
        for (const auto* path : {
#ifdef _WIN32
                 "C:/Windows/Fonts/cour.ttf",
#elif defined(__APPLE__)
                 "/System/Library/Fonts/Supplemental/Courier New.ttf",
                 "/Library/Fonts/Courier New.ttf",
#endif
                 "/usr/share/fonts/truetype/noto/NotoSansMono-Regular.ttf",
                 "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
                 "/usr/share/fonts/truetype/liberation2/LiberationMono-Regular.ttf"}) {
            if (!std::filesystem::is_regular_file(path)) {
                continue;
            }
            std::set<unsigned> ascii;
            for (unsigned c = 32; c <= 126; ++c) {
                ascii.insert(c);
            }
            for (auto& font : subset_fonts({path}, ascii, 0, {})) {
                doc.fonts.push_back(std::move(font));
            }
            break;
        }
    }
    if (!glyphs[5].empty()) {
        FontPaths sans;
#ifdef __linux__
        const char* sans_candidates[] = {
            "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
            "/usr/share/fonts/truetype/liberation2/LiberationSans-Regular.ttf",
        };
        for (auto p : sans_candidates) {
            if (std::filesystem::is_regular_file(p)) {
                sans.emplace_back(p);
            }
        }
#endif
        if (!sans.empty()) {
            for (auto& font : subset_fonts(sans, glyphs[5], 5, {})) {
                doc.fonts.push_back(std::move(font));
            }
        }
    }
}
} // namespace typiset
