#include "pdf_content.hpp"
#include "text_metrics.hpp"
#include "doi.hpp"
#include <regex>
#include <cmath>

namespace typiset::pdf_detail {
using std::to_string;

namespace {
int glyph_width(unsigned char c, int face) {
    if (c < 32 || c > 126) {
        return 500;
    }
    if (face > 5) {
        face = 4;
    }
    return flow::advance(static_cast<Face>(std::max(face, 0)), static_cast<char>(c));
}

constexpr int kLinkBlue = 0x1f4e79;
constexpr int kLinkGreen = 0x0b7340;

struct LinkColours {
    std::string text;
    std::vector<int> tint;
    std::vector<double> origin;
    bool numbered;
};

LinkColours link_colours(const Line& line, bool& citation_continues) {
    std::string colour_text = line.text;
    if (colour_text.empty()) {
        for (const auto& run : line.runs) {
            if (run.scale == 0) {
                colour_text += run.content;
            }
        }
    }
    const bool numbered_entry = colour_text.size() > 3 && colour_text[0] == '[' &&
                                std::isdigit(static_cast<unsigned char>(colour_text[1])) &&
                                colour_text.find("] ") != std::string::npos;
    auto return_marker = [&](std::string_view target) {
        return numbered_entry && (target.starts_with("@bib:") || target.starts_with("@@bib:"));
    };
    std::vector<int> tint(colour_text.size(), -1);
    std::vector<double> origin(colour_text.size(), 0);
    auto mark_bytes = [&](size_t from, size_t to, int color) {
        for (size_t i = from; i < to && i < tint.size(); ++i) {
            if (tint[i] < 0 || color == kLinkGreen) {
                tint[i] = color;
            }
        }
    };
    {
        double x = 0;
        for (size_t i = 0; i < colour_text.size();) {
            const auto c = static_cast<unsigned char>(colour_text[i]);
            size_t width_bytes = 1;
            if (c >= 0xc0) {
                while (i + width_bytes < colour_text.size() &&
                       (static_cast<unsigned char>(colour_text[i + width_bytes]) & 0xc0) == 0x80) {
                    ++width_bytes;
                }
            }
            double advance = glyph_width(c, int(line.face)) * line.size / 1000.0;
            if (c == ' ' && line.face != Face::mono) {
                advance += line.spacing;
            }
            for (size_t b = 0; b < width_bytes; ++b) {
                origin[i + b] = x;
            }
            x += advance;
            i += width_bytes;
        }
        if (!line.runs.empty()) {
            // Shaped advances differ from the base-font table. Use the
            // painted run offsets, which match the link rectangles.
            size_t cursor = 0;
            for (const auto& run : line.runs) {
                if (run.scale != 0 || run.content.empty()) {
                    continue;
                }
                const auto at = colour_text.find(run.content, cursor);
                if (at == std::string::npos) {
                    continue;
                }
                cursor = at + run.content.size();
                const int face = run.face ? run.face : int(line.face);
                double x = run.offset;
                for (size_t b = 0; b < run.content.size(); ++b) {
                    const auto c = static_cast<unsigned char>(run.content[b]);
                    double width = glyph_width(c, face) * line.size / 1000.0;
                    if (run.advance > 0 && run.content.size() == 1) {
                        width = run.advance * line.size / 1000.0;
                    }
                    if (c == ' ' && line.face != Face::mono) {
                        width += line.spacing;
                    }
                    const double mid = x + width / 2;
                    for (const auto& area : line.links) {
                        if (return_marker(area.target)) {
                            continue;
                        }
                        if (mid + 0.01 >= area.left && mid < area.right) {
                            mark_bytes(at + b,
                                       at + b + 1,
                                       reference_url(area.target) ? kLinkGreen : kLinkBlue);
                        }
                    }
                    x += width;
                }
            }
        } else {
            for (size_t i = 0; i < line.text.size();) {
                const auto c = static_cast<unsigned char>(line.text[i]);
                size_t width_bytes = 1;
                if (c >= 0xc0) {
                    while (i + width_bytes < line.text.size() &&
                           (static_cast<unsigned char>(line.text[i + width_bytes]) & 0xc0) ==
                               0x80) {
                        ++width_bytes;
                    }
                }
                double advance = glyph_width(c, int(line.face)) * line.size / 1000.0;
                if (c == ' ' && line.face != Face::mono) {
                    advance += line.spacing;
                }
                const double mid = origin[i] + advance / 2;
                for (const auto& area : line.links) {
                    if (return_marker(area.target)) {
                        continue;
                    }
                    if (mid + 0.01 >= area.left && mid < area.right) {
                        mark_bytes(i,
                                   i + width_bytes,
                                   reference_url(area.target) ? kLinkGreen : kLinkBlue);
                    }
                }
                i += width_bytes;
            }
        }
        // Single-page export drops links whose destinations sit on another
        // page. Citation, URL and page-reference text stays identifiable,
        // so the same glyphs keep their colour on the extracted page.
        static const std::regex kPatterns[] = {
            std::regex(R"(https://[^\s]+)"),
            std::regex(R"(\[[0-9][^\]]*\])"),
            std::regex(R"([A-Z][A-Za-z.'-]+, [0-9]{4}[a-z]?(?:, pp\.)?)"),
            std::regex(R"([A-Z][A-Za-z.'-]+(?:\s+[A-Z][A-Za-z.'-]+)?\s+\([0-9]{4}[a-z]?\))"),
            std::regex(
                R"((?:Theorems?|Lemmas?|Figures?|Tables?|Equations?|Algorithms?|Charts?|Sections?|Claims?|Steps?)\s+[0-9]+(?:\.[0-9]+)*(?:-[0-9]+(?:\.[0-9]+)*)?)"),
            std::regex(R"(page [0-9]+)"),
        };
        // A standalone page drops jumps to other pages. Keep citation,
        // URL and page-reference colour on those linkless lines, and
        // leave bold headings alone when the same words are not links.
        if (line.links.empty() && line.face != Face::bold && line.face != Face::boldItalic) {
            static const std::regex kParenthesizedYear(R"(\([0-9]{4}[a-z]?\))");
            static const std::regex kBibliographyYear(R"(\([0-9]{4}[a-z]?\)\.)");
            static const std::regex kLocatorNumber(R"(^[0-9]+(?:-[0-9]+)?)");
            // Numeric bibliography lines start with the entry marker.
            // Author-year text later on that line is not itself a link.
            const bool bibliography = (line.text.size() > 2 && line.text[0] == '[' &&
                                       std::isdigit(static_cast<unsigned char>(line.text[1])) &&
                                       line.text.find(']') != std::string::npos) ||
                                      [&] {
                                          const auto year = line.text.find('(');
                                          return year != std::string::npos &&
                                                 line.text.find(", ") < year &&
                                                 std::regex_search(line.text, kParenthesizedYear);
                                      }();
            const bool author_year_bibliography =
                std::regex_search(line.text, kBibliographyYear) &&
                !(line.text.size() > 2 && line.text[0] == '[' &&
                  std::isdigit(static_cast<unsigned char>(line.text[1])));
            for (size_t p = 0; p < std::size(kPatterns); ++p) {
                if ((bibliography || author_year_bibliography) && (p == 1 || p == 2 || p == 3)) {
                    continue;
                }
                for (std::sregex_iterator it(line.text.begin(), line.text.end(), kPatterns[p]), end;
                     it != end;
                     ++it) {
                    mark_bytes(size_t(it->position()),
                               size_t(it->position() + it->length()),
                               p == 0 ? kLinkGreen : kLinkBlue);
                }
            }
            if (citation_continues) {
                std::smatch locator;
                if (std::regex_search(line.text, locator, kLocatorNumber)) {
                    mark_bytes(0, size_t(locator.length()), kLinkBlue);
                }
            }
            if (author_year_bibliography) {
                static const std::regex kYear(R"(\(([0-9]{4}[a-z]?)\))");
                for (std::sregex_iterator it(line.text.begin(), line.text.end(), kYear), end;
                     it != end;
                     ++it) {
                    mark_bytes(size_t(it->position(1)),
                               size_t(it->position(1) + it->length(1)),
                               kLinkBlue);
                }
            }
        }
        citation_continues = line.links.empty() && line.text.ends_with("pp.");
    }
    return {std::move(colour_text), std::move(tint), std::move(origin), numbered_entry};
}
} // namespace

static bool
paint_nontext(const Line& line, int page_w, int page_h, std::string& stream, size_t& image_index) {
    if (line.anchor == "pagesize") {
        return true;
    }
    if (line.anchor == "pagecolor" && line.color >= 0) {
        std::ostringstream rgb;
        rgb.imbue(std::locale::classic());
        rgb << std::fixed << std::setprecision(6);
        for (int shift : {16, 8, 0}) {
            rgb << ((line.color >> shift) & 255) / 255.0 << ' ';
        }
        stream += "q " + rgb.str() + "rg 0 0 " + to_string(page_w) + " " + to_string(page_h) +
                  " re f Q\n";
        return true;
    }
    if (line.anchor.starts_with("pl:")) {
        return true;
    }
    if (line.drawWidth) {
        const int img_w = line.imageDrawWidth ? line.imageDrawWidth : line.drawWidth;
        const int img_h = line.imageDrawHeight ? line.imageDrawHeight : line.drawHeight;
        const double frame_y = page_h - line.y - line.drawHeight;
        stream += "q ";
        stream += to_string(line.x) + " " + to_string(frame_y) + " " + to_string(line.drawWidth) +
                  " " + to_string(line.drawHeight) + " re W n ";
        stream += to_string(img_w) + " 0 0 " + to_string(img_h) + " " +
                  to_string(line.x + line.imageShiftX) + " " +
                  to_string(frame_y + line.imageShiftY) + " cm /Im" + to_string(image_index++) +
                  " Do Q\n";
        return true;
    }
    return false;
}

static void begin_logical_text(std::string& stream, const Line& line) {

    stream += "/Span << /ActualText <FEFF";
    for (size_t pos = 0; pos < line.text.size();) {
        unsigned cp = next_utf8(line.text, pos);
        pdf_fonts::utf16(stream, cp == 1 ? 0xfffc : cp);
    }
    stream += "> >> BDC\n";
}

static void paint_math_carrier(std::string& stream,
                               const Line& line,
                               int page_h,
                               const FontResources& resources) {
    const auto& [fonts, coverage, math_font, carrier_advance, carrier_code] =
        resources; // PDFium can reverse the replacement if it is attached to an
    // RTL glyph. Give it an independent nonpainting text object.
    // Match the number of Unicode scalars. Stretching a single
    // glyph across a column can merge adjacent lines in PDFium.
    std::string code;
    size_t count = 0;
    for (size_t pos = 0; pos < line.text.size();) {
        next_utf8(line.text, pos);
        code += carrier_code;
        ++count;
    }
    double extent = 0;
    for (const auto& part : line.runs) {
        extent = std::max(extent,
                          part.offset +
                              std::max(part.mathWidth, double(part.advance) * line.size / 1000.));
    }
    const double stretch =
        100000. * std::max(1., extent) / (line.size * double(carrier_advance) * double(count));
    begin_logical_text(stream, line);
    stream += "q BT /U" + to_string(math_font) + " " + to_string(line.size) + " Tf 3 Tr " +
              to_string(stretch) + " Tz " + to_string(line.x) + " " + to_string(page_h - line.y) +
              " Td <" + code + "> Tj ET Q EMC\n";
    // An empty ActualText span leaks the first painted character
    // in PDFium. End the logical line with a normal space instead.
    stream += "/Span << /ActualText <FEFF0020> >> BDC\n";
}

static void paint_formula_text(PageContent& content,
                               const Line& line,
                               const Run& run,
                               int page_h,
                               const FontResources& resources) {
    auto& [stream, local, blend_states] = content;
    const auto& [fonts, coverage, math_font, carrier_advance, carrier_code] = resources;
    if (!run.mathSource.empty() && !line.bidi && run.mathWidth > 0 && line.size > 0) {
        stream += "/Span << /ActualText <FEFF";
        // Keep one text glyph per scalar for selection geometry. A
        // whitespace-only carrier is ignored by PDFium.
        const auto begin = run.mathSource.find_first_not_of(" \t\r\n");
        const auto last = run.mathSource.find_last_not_of(" \t\r\n");
        std::string codes;
        int64_t nominal = 0;
        for (size_t pos = begin; pos < run.mathSource.size() && pos <= last;) {
            unsigned cp = next_utf8(run.mathSource, pos);
            if (cp < 32) {
                cp = ' ';
            }
            pdf_fonts::utf16(stream, cp);
            if (math_font < 0) {
                if (cp > 126) {
                    cp = '?';
                }
                if (cp == '(' || cp == ')' || cp == '\\') {
                    codes += '\\';
                }
                codes += char(cp);
                nominal += 600;
            } else {
                const auto index = pdf_fonts::Coverage::lookup(fonts[math_font], cp, true);
                pdf_fonts::hex16(codes, coverage[math_font].nominal.at(index));
                nominal += fonts[math_font].glyphs[index].advance;
            }
        }
        stream += "> >> BDC q BT /";
        if (math_font >= 0) {
            stream += "U" + to_string(math_font);
        } else {
            local[0] = true;
            stream += kBaseNames[0];
        }
        const double stretch =
            100000. * run.mathWidth / (double(line.size) * double(std::max<int64_t>(nominal, 1)));
        stream += " " + to_string(line.size) + " Tf 3 Tr 0 Tw " + to_string(stretch) + " Tz " +
                  to_string(line.x + run.offset) + " " + to_string(page_h - line.y) + " Td " +
                  (math_font >= 0 ? "<" + codes + ">" : "(" + codes + ")") + " Tj ET Q EMC\n";
    }
}

PageContent
paint_page(const std::vector<Line>& page, int page_w, int page_h, const FontResources& resources) {
    const auto& [fonts, coverage, math_font, carrier_advance, carrier_code] = resources;
    PageContent content;
    auto& [stream, local, blend_states] = content;
    size_t image_index = 0;
    bool citation_continues = false;
    for (auto& line : page) {
        if (paint_nontext(line, page_w, page_h, stream, image_index)) {
            continue;
        }
        // Set both fill and stroke so synthetic bold matches regular text.
        // Scope the color to one line, including its inline math outlines.
        if (line.color != -1) {
            if (line.color < 0 || line.color > 0xffffff) {
                throw std::runtime_error("invalid PDF text color");
            }
            std::ostringstream rgb;
            rgb.imbue(std::locale::classic());
            rgb << std::fixed << std::setprecision(6);
            for (int shift : {16, 8, 0}) {
                rgb << ((line.color >> shift) & 255) / 255.0 << ' ';
            }
            stream += "q " + rgb.str() + "rg " + rgb.str() + "RG\n";
        }
        if (line.anchor == "blend") {
            stream += "q /GS gs\n";
        }

        auto text = [&](double offset, const std::string& fragment, int face = 0) {
            stream += "BT /";
            const auto slot = face ? face : static_cast<int>(line.face);
            if (slot < 0 || slot >= 6) {
                throw std::runtime_error("invalid PDF font face");
            }
            local[slot] = true;
            stream += kBaseNames[slot];
            stream += " " + to_string(line.size) + " Tf ";
            if (line.face != Face::mono) {
                std::ostringstream tw;
                tw.imbue(std::locale::classic());
                tw << std::fixed << std::setprecision(4) << line.spacing << " Tw ";
                stream += tw.str();
            }
            stream += (offset == 0 ? to_string(line.x) : to_string(line.x + offset)) + " " +
                      to_string(page_h - line.y) + " Td (";
            for (char c : fragment) {
                if (c == '(' || c == ')' || c == '\\') {
                    stream += '\\';
                }
                stream += c;
            }
            stream += ") Tj ET\n";
        };
        auto colours = link_colours(line, citation_continues);
        const auto& [colour_text, tint, origin, numbered_entry] = colours;
        auto return_marker = [&](std::string_view target) {
            return numbered_entry && (target.starts_with("@bib:") || target.starts_with("@@bib:"));
        };
        auto push_tint = [&](int color) {
            std::ostringstream rgb;
            rgb.imbue(std::locale::classic());
            rgb << std::fixed << std::setprecision(6);
            for (int shift : {16, 8, 0}) {
                rgb << ((color >> shift) & 255) / 255.0 << ' ';
            }
            stream += "q " + rgb.str() + "rg " + rgb.str() + "RG\n";
        };
        if (line.runs.empty()) {
            const bool coloured =
                line.color == -1 && std::ranges::any_of(tint, [](int color) { return color >= 0; });
            if (!coloured) {
                text(0, line.text);
            } else {
                size_t i = 0;
                while (i < line.text.size()) {
                    const int color = tint[i];
                    const size_t start = i;
                    while (i < line.text.size() && tint[i] == color) {
                        ++i;
                    }
                    if (color >= 0) {
                        push_tint(color);
                    }
                    text(origin[start], line.text.substr(start, i - start));
                    if (color >= 0) {
                        stream += "Q\n";
                    }
                }
            }
        }
        // MuPDF reconciles ActualText with the first text object it sees.
        // A visual RTL line often starts with the logical suffix (e.g. "!").
        // Put the replacement on one cluster that does not match that suffix,
        // preserving paint order and the original ToUnicode fallback.

        auto anchor = line.runs.begin();
        const bool mixed_math =
            line.bidi && !line.text.empty() && math_font >= 0 && line.size > 0 &&
            std::ranges::any_of(line.runs, [](const Run& run) { return !run.mathSource.empty(); });
        if (mixed_math) {
            paint_math_carrier(stream, line, page_h, resources);
        } else if (line.bidi && !line.runs.empty()) {
            auto candidate = std::find_if(anchor, line.runs.end(), [&](const Run& r) {
                return r.scale == 0 && r.content.find_first_not_of(" ") != std::string::npos &&
                       !line.text.ends_with(r.content);
            });
            if (candidate != line.runs.end()) {
                anchor = candidate;
            }
            if (anchor != line.runs.begin()) {
                stream += "/Span << /ActualText <FEFF> >> BDC\n";
            }
        }
        size_t run_cursor = 0;
        for (auto it = line.runs.begin(); it != line.runs.end(); ++it) {
            const auto& run = *it;
            if (line.bidi && !mixed_math && it == anchor) {
                if (it != line.runs.begin()) {
                    stream += "EMC\n";
                }
                begin_logical_text(stream, line);
            } else if (line.bidi && !mixed_math && it == anchor + 1) {
                stream += "EMC\n/Span << /ActualText <FEFF> >> BDC\n";
            }
            if (run.scale == 0) {
                // Keep the visible glyph while excluding layout-only punctuation
                // from copied text. RTL lines already have a replacement span.
                const bool omit_hyphen = run.discretionaryHyphen && !line.bidi;
                if (omit_hyphen) {
                    // PDFium turns an empty replacement on a final dash into U+0002.
                    stream += "/Span << /ActualText <FEFF0020> >> BDC\n";
                }
                int color = -1;
                size_t run_at = std::string::npos;
                if (line.color == -1) {
                    if (!run.content.empty()) {
                        const auto at = colour_text.find(run.content, run_cursor);
                        run_at = at;
                        if (at != std::string::npos) {
                            bool mixed = false;
                            for (size_t b = at; b < at + run.content.size() && b < tint.size();
                                 ++b) {
                                if (tint[b] >= 0 && color < 0) {
                                    color = tint[b];
                                } else if (color >= 0 && tint[b] != color) {
                                    mixed = true;
                                }
                            }
                            if (mixed) {
                                color = -2;
                            }
                            run_cursor = at + run.content.size();
                        }
                    }
                    if (color == -1) {
                        const double right = run.advance > 0
                                                 ? run.offset + run.advance * line.size / 1000.0
                                                 : run.offset + line.size * 0.5;
                        const double mid = (run.offset + right) / 2;
                        for (const auto& area : line.links) {
                            if (return_marker(area.target)) {
                                continue;
                            }
                            if (mid + 0.01 >= area.left && mid < area.right) {
                                color = reference_url(area.target) ? kLinkGreen : kLinkBlue;
                                break;
                            }
                        }
                    }
                }
                if (color == -2 && run.font < 0) {
                    const auto at = run_at;
                    const int face = run.face ? run.face : int(line.face);
                    double x = run.offset;
                    size_t b = 0;
                    while (b < run.content.size()) {
                        const int piece =
                            at == std::string::npos || at + b >= tint.size() ? -1 : tint[at + b];
                        const size_t start = b;
                        double start_x = x;
                        while (b < run.content.size()) {
                            const int next = at == std::string::npos || at + b >= tint.size()
                                                 ? -1
                                                 : tint[at + b];
                            if (b > start && next != piece) {
                                break;
                            }
                            const auto c = static_cast<unsigned char>(run.content[b]);
                            x += glyph_width(c, face) * line.size / 1000.0;
                            if (c == ' ' && line.face != Face::mono) {
                                x += line.spacing;
                            }
                            ++b;
                        }
                        if (piece >= 0) {
                            push_tint(piece);
                        }
                        text(start_x, run.content.substr(start, b - start), run.face);
                        if (piece >= 0) {
                            stream += "Q\n";
                        }
                    }
                } else {
                    if (color >= 0) {
                        push_tint(color);
                    }
                    if (run.font >= 0) {
                        stream += pdf_fonts::show(
                            fonts[run.font], line, run, page_h - line.y, coverage[run.font]);
                    } else {
                        text(run.offset, run.content, run.face);
                    }
                    if (color >= 0) {
                        stream += "Q\n";
                    }
                }
                if (omit_hyphen) {
                    stream += "EMC\n";
                }
                continue;
            }
            paint_formula_text(content, line, run, page_h, resources);
            std::ostringstream cm;
            cm.imbue(std::locale::classic());
            cm << std::fixed << std::setprecision(9) << "q " << run.scale << " 0 0 " << run.scale
               << " " << line.x + run.offset << " " << page_h - line.y << " cm\n";
            if (line.anchor == "blend") {
                const double alpha = std::clamp(line.size, 0, 100) / 100.0;
                std::ostringstream gs;
                gs.imbue(std::locale::classic());
                gs << std::fixed << std::setprecision(3) << "/GS" << line.size
                   << (line.numberedBodyLine ? "M" : "N") << " gs\n";
                stream += cm.str() + gs.str() + run.content + "\nQ\n";
                blend_states.insert({line.size, line.numberedBodyLine});
            } else {
                stream += cm.str() + run.content + "\nQ\n";
            }
        }
        if (line.bidi && !line.runs.empty()) {
            stream += "EMC\n";
        }
        if (line.color != -1) {
            stream += "Q\n";
        }
        if ((line.anchor.starts_with("tf:") || line.anchor.starts_with("cb:") ||
             line.anchor.starts_with("ch:") || line.anchor.starts_with("bt:")) &&
            line.anchor.size() > 3) {
            double label_width = 0;
            if (!line.runs.empty()) {
                for (const auto& run : line.runs) {
                    label_width = std::max(label_width, run.offset + line.size * 0.6);
                }
            } else {
                label_width = line.size * 0.55 * double(line.text.size());
            }
            const int x1 = int(std::lround(line.x + label_width + 8));
            const int y1 = page_h - line.y - 2;
            const int box_h = std::max(12, line.size + 2);
            const int box_w = line.anchor.starts_with("cb:") ? 14 : 140;
            const char* fill = line.anchor.starts_with("bt:") ? "0.9 0.9 0.9" : "1 1 1";
            stream += std::string("q ") + fill + " rg 0 0 0 RG 1 w " + to_string(x1) + " " +
                      to_string(y1) + " " + to_string(box_w) + " " + to_string(box_h) + " re B Q\n";
        }
    }
    return content;
}
} // namespace typiset::pdf_detail
