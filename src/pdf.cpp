#include "page_units.hpp"
#include "doi.hpp"
#include "pdf_fonts.hpp"
#include "pdf_outlines.hpp"
#include "pdf_metadata.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <iomanip>
#include <locale>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <stdexcept>
#include <typiset/typiset.hpp>
#include <vector>

namespace typiset {
std::string pdf(const Layout& incoming) {
    using std::to_string;
    Layout resolved = incoming;
    auto roman = [](int value) {
        static constexpr const char* tens[] = {
            "", "x", "xx", "xxx", "xl", "l", "lx", "lxx", "lxxx", "xc"};
        static constexpr const char* ones[] = {
            "", "i", "ii", "iii", "iv", "v", "vi", "vii", "viii", "ix"};
        if (value < 1 || value > 3999) {
            return std::to_string(value);
        }
        std::string out;
        out += std::string(value / 1000, 'm');
        value %= 1000;
        static constexpr const char* hundreds[] = {
            "", "c", "cc", "ccc", "cd", "d", "dc", "dcc", "dccc", "cm"};
        out += hundreds[value / 100];
        value %= 100;
        out += tens[value / 10];
        out += ones[value % 10];
        return out;
    };
    std::vector<std::string> page_styles(resolved.pages.size(), "decimal");
    std::string label_style = "decimal";
    for (size_t page_index = 0; page_index < resolved.pages.size(); ++page_index) {
        for (const auto& line : resolved.pages[page_index]) {
            if (line.anchor == "pl:roman" || line.anchor == "pl:alpha" ||
                line.anchor == "pl:decimal") {
                label_style = line.anchor.substr(3);
            }
        }
        page_styles[page_index] = label_style;
    }
    auto page_label = [&](int number) {
        if (number < 1 || number > int(page_styles.size())) {
            return std::to_string(number);
        }
        const auto& style = page_styles[size_t(number - 1)];
        if (style == "roman") {
            return roman(number);
        }
        if (style == "alpha" && number >= 1 && number <= 26) {
            return std::string(1, char('a' + number - 1));
        }
        return std::to_string(number);
    };
    std::map<std::string, int> page_of;
    std::map<std::string, std::vector<int>> cite_pages;
    for (size_t page = 0; page < resolved.pages.size(); ++page) {
        for (const auto& line : resolved.pages[page]) {
            if (!line.anchor.empty()) {
                page_of.try_emplace(line.anchor, int(page) + 1);
            }
            for (const auto& area : line.links) {
                if (area.target.starts_with("bib:")) {
                    auto& pages = cite_pages[area.target.substr(4)];
                    if (pages.empty() || pages.back() != int(page) + 1) {
                        pages.push_back(int(page) + 1);
                    }
                }
            }
        }
    }
    auto fill_pages = [&](std::string& text) {
        for (size_t at = 0; (at = text.find("\xe2\x80\xb9", at)) != std::string::npos;) {
            const auto end = text.find("\xe2\x80\xba", at + 3);
            if (end == std::string::npos) {
                break;
            }
            const auto id = text.substr(at + 3, end - at - 3);
            std::string label = "?";
            if (id.starts_with("cite:")) {
                const auto found = cite_pages.find(id.substr(5));
                if (found != cite_pages.end() && !found->second.empty()) {
                    label.clear();
                    for (size_t i = 0; i < found->second.size(); ++i) {
                        if (i) {
                            label += ", ";
                        }
                        label += page_label(found->second[i]);
                    }
                }
            } else {
                const auto found = page_of.find(id);
                if (found != page_of.end()) {
                    label = page_label(found->second);
                }
            }
            text.replace(at, end + 3 - at, label);
            at += label.size();
        }
    };
    for (auto& page : resolved.pages) {
        for (auto& line : page) {
            if (line.text.find("\xe2\x80\xb9") == std::string::npos) {
                continue;
            }
            fill_pages(line.text);
            if (line.runs.empty()) {
                continue;
            }
            // Keep shaped runs so accented reference text stays in the
            // embedded face. Embedded lines often store one scalar per run.
            std::vector<Run> rewritten;
            for (size_t i = 0; i < line.runs.size();) {
                auto& run = line.runs[i];
                const bool starts =
                    run.scale == 0 && run.content.find("\xe2\x80\xb9") != std::string::npos;
                if (!starts) {
                    rewritten.push_back(run);
                    ++i;
                    continue;
                }
                std::string pending = run.content;
                size_t last = i;
                while (pending.find("\xe2\x80\xba") == std::string::npos &&
                       last + 1 < line.runs.size() && line.runs[last + 1].scale == 0) {
                    pending += line.runs[++last].content;
                }
                fill_pages(pending);
                Run number = run;
                number.content = pending;
                number.font = -1;
                number.gid = 0;
                number.advance = 0;
                rewritten.push_back(std::move(number));
                const double start = run.offset;
                const double end = last + 1 < line.runs.size()
                                       ? line.runs[last + 1].offset
                                       : start + line.size * 0.6 * pending.size();
                const double digits = std::max<size_t>(1, pending.size());
                const double shift = (end - start) - line.size * 0.55 * digits;
                for (size_t j = last + 1; j < line.runs.size(); ++j) {
                    line.runs[j].offset -= shift;
                }
                // Link boxes were measured before the page number replaced its
                // placeholder. Move them with the shortened line so the coloured
                // glyphs stay inside the annotation.
                const double placed = end - shift;
                for (auto& area : line.links) {
                    if (area.left >= end - 0.01) {
                        area.left -= shift;
                        area.right -= shift;
                    } else if (area.right > start + 0.01) {
                        if (area.left > start) {
                            area.left = start;
                        }
                        area.right = area.right >= end - 0.01 ? area.right - shift : placed;
                    }
                }
                i = last + 1;
            }
            line.runs.swap(rewritten);
        }
    }
    for (size_t page_index = 0; page_index < resolved.pages.size(); ++page_index) {
        auto& page = resolved.pages[page_index];
        if (page.empty() || page_styles[page_index] == "decimal") {
            continue;
        }
        auto& folio = page.back();
        if (folio.text.empty() || folio.text.find_first_not_of("0123456789") != std::string::npos) {
            continue;
        }
        const int number = std::stoi(folio.text);
        std::string label = page_styles[page_index] == "alpha" && number >= 1 && number <= 26
                                ? std::string(1, char('a' + number - 1))
                                : roman(number);
        folio.text = label;
        if (folio.runs.size() == 1) {
            folio.runs.front().content = label;
        } else {
            folio.runs.clear();
        }
    }
    const Layout& doc = resolved;
    if (!page_units::valid(doc.target.width, doc.media.width) ||
        !page_units::valid(doc.target.height, doc.media.height)) {
        throw std::runtime_error("invalid PDF page dimensions");
    }
    const int width = doc.media.width ? doc.media.width : doc.target.width * 1000;
    const int height = doc.media.height ? doc.media.height : doc.target.height * 1000;
    const int dy = height - doc.target.height * 1000;
    auto decimal = [](int milli) {
        if (milli % 1000 == 0) {
            return to_string(milli / 1000);
        }
        const auto magnitude = std::abs(milli);
        return (milli < 0 ? "-" : "") + to_string(magnitude / 1000) + "." +
               to_string(1000 + magnitude % 1000).substr(1);
    };
    // Keep top-origin layout coordinates stable. Annotations and named
    // destinations use page coordinates outside the content transform.
    auto page_y = [&](int y) {
        return decimal(std::clamp(y, 0, doc.target.height) * 1000 + dy);
    };
    std::vector<std::string> objects = {
        "<< /Type /Catalog /Pages 2 0 R >>",
        "",
        "<< /Type /Font /Subtype /Type1 /BaseFont /Courier >>",
        "<< /Type /Font /Subtype /Type1 /BaseFont /Times-Roman /Encoding "
        "/WinAnsiEncoding >>",
        "<< /Type /Font /Subtype /Type1 /BaseFont /Times-Bold /Encoding "
        "/WinAnsiEncoding >>",
        "<< /Type /Font /Subtype /Type1 /BaseFont /Times-Italic /Encoding "
        "/WinAnsiEncoding >>",
        "<< /Type /Font /Subtype /Type1 /BaseFont /Times-BoldItalic /Encoding /WinAnsiEncoding >>",
        "<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica /Encoding /WinAnsiEncoding >>"};
    const auto& fonts = doc.font_resources();
    std::vector<pdf_fonts::Coverage> coverage(fonts.size());
    // Use an existing subset for the nonpainting TeX layer when possible.
    int math_font = -1;
    int carrier_advance = 0;
    std::string carrier_code;
    size_t carrier_index = 0;
    for (size_t i = 0; i < fonts.size(); ++i) {
        const auto& glyphs = fonts[i].glyphs;
        auto glyph = std::find_if(glyphs.begin(), glyphs.end(), [](const auto& g) {
            return g.codepoint == '?' && g.advance > 0;
        });
        if (glyph != glyphs.end()) {
            math_font = int(i);
            carrier_advance = glyph->advance;
            carrier_index = size_t(glyph - glyphs.begin());
            break;
        }
    }
    for (const auto& page : doc.pages) {
        for (const auto& line : page) {
            for (const auto& run : line.runs) {
                if (!run.mathSource.empty() && math_font >= 0) {
                    auto& nominal = coverage[math_font].nominal;
                    nominal.try_emplace(carrier_index, 0);
                    if (!line.bidi) {
                        for (size_t pos = 0; pos < run.mathSource.size();) {
                            auto cp = next_utf8(run.mathSource, pos);
                            nominal.try_emplace(pdf_fonts::Coverage::lookup(
                                                    fonts[math_font], cp < 32 ? ' ' : cp, true),
                                                0);
                        }
                    }
                }
                if (run.gid && run.font < 0) {
                    throw std::runtime_error("missing PDF font for shaped glyph");
                }
                if (run.font < 0) {
                    continue;
                }
                if (size_t(run.font) >= fonts.size() || run.scale != 0) {
                    throw std::runtime_error("invalid PDF text run");
                }
                auto& used = coverage[run.font];
                if (run.gid) {
                    used.shaped.try_emplace(pdf_fonts::Coverage::key(run), 0);
                } else {
                    for (size_t pos = 0; pos < run.content.size();) {
                        const auto cp = next_utf8(run.content, pos);
                        used.nominal.try_emplace(pdf_fonts::Coverage::lookup(fonts[run.font], cp),
                                                 0);
                    }
                }
            }
        }
    }
    std::string unicode_fonts;
    for (size_t i = 0; i < fonts.size(); ++i) {
        unicode_fonts += pdf_fonts::embed(objects, fonts[i], i, coverage[i]);
    }
    if (math_font >= 0 && coverage[math_font].nominal.contains(carrier_index)) {
        pdf_fonts::hex16(carrier_code, coverage[math_font].nominal.at(carrier_index));
    }
    // Each page owns its page dictionary, content stream and optional images.
    // Index the final physical positions before emitting forward links.
    std::map<std::string, std::string> destinations;
    pdf_detail::Outlines outlines;
    size_t page_id = objects.size() + 1;
    for (const auto& page : doc.pages) {
        size_t images = 0;
        int dest_h = doc.target.height;
        for (const auto& mark : page) {
            if (mark.anchor == "pagesize" && mark.y >= 120) {
                dest_h = mark.y;
                break;
            }
        }
        for (const auto& line : page) {
            if (line.anchor == "pagesize") {
                continue;
            }
            if (line.drawWidth) {
                ++images;
            }
            auto position = [&](int x) {
                const int y = std::min(dest_h, dest_h - line.y + line.size + 2);
                return "[" + to_string(page_id) + " 0 R /XYZ " + to_string(std::max(0, x - 2)) +
                       " " + decimal(std::clamp(y, 0, dest_h) * 1000) + " null]";
            };
            // Repeated references share the return address of the first callout.
            for (const auto& area : line.links) {
                if (area.target.starts_with("fn:") || area.target.starts_with("bib:") ||
                    (!area.target.empty() && area.target[0] != '@' &&
                     !reference_url(area.target))) {
                    destinations.try_emplace("@" + area.target,
                                             position(line.x + int(std::floor(area.left))));
                }
            }
            if (line.anchor == "showframe" || line.anchor == "pagecolor" ||
                line.anchor == "pagesize" || line.anchor == "blend") {
                continue;
            }
            if (line.anchor.empty() && !line.headingLevel) {
                continue;
            }
            auto destination = position(line.x);
            if (line.headingLevel) {
                outlines.add(line.headingLevel, line.headingText, destination);
            } else if (line.anchor.size() > 3 && line.anchor.starts_with("bm") &&
                       line.anchor[2] >= '1' && line.anchor[2] <= '6') {
                outlines.add(unsigned(line.anchor[2] - '0'), line.text, destination);
            }
            if (!line.anchor.empty() &&
                !destinations.emplace(line.anchor, std::move(destination)).second) {
                throw std::runtime_error("duplicate PDF destination");
            }
        }
        page_id += 2 + images;
    }
    std::string kids;
    size_t first_page = 0;
    static constexpr const char* names[] = {"F", "R", "B", "I", "BI", "S"};
    bool used[6]{};
    for (auto& page : doc.pages) {
        auto id = objects.size() + 1;
        kids += to_string(id) + " 0 R ";
        int page_w = doc.target.width;
        int page_h = doc.target.height;
        int page_width = width;
        int page_height = height;
        int page_dy = dy;
        for (const auto& mark : page) {
            if (mark.anchor == "pagesize" && mark.x >= 120 && mark.y >= 120) {
                page_w = mark.x;
                page_h = mark.y;
                page_width = page_w * 1000;
                page_height = page_h * 1000;
                page_dy = 0;
                break;
            }
        }
        std::string images;
        std::vector<std::string> streams;
        std::set<std::pair<int, bool>> blend_states;
        for (auto& l : page) {
            if (l.anchor == "pagesize") {
                continue;
            }
            if (l.drawWidth) {
                images += "/Im" + to_string(streams.size()) + " " +
                          to_string(id + 2 + streams.size()) + " 0 R ";
                streams.push_back(
                    "<< /Type /XObject /Subtype /Image /Width " + to_string(l.image.width) +
                    " /Height " + to_string(l.image.height) +
                    " /ColorSpace /DeviceRGB /BitsPerComponent 8 /Length " +
                    to_string(l.image.rgb.size()) + " >>\nstream\n" + l.image.rgb + "\nendstream");
            }
        }
        if (!images.empty()) {
            images = "/XObject << " + images + ">> ";
        }
        std::string annotations;
        const size_t page_index = static_cast<size_t>(&page - doc.pages.data());
        for (const auto& line : page) {
            for (const auto& area : line.links) {
                const auto dest = area.target.starts_with("@@bib:")
                                      ? destinations.find(area.target.substr(1))
                                      : destinations.find(area.target);
                std::string action;
                if (reference_url(area.target)) {
                    static constexpr char hex[] = "0123456789ABCDEF";
                    action = " /A << /S /URI /URI <";
                    for (unsigned char c : area.target) {
                        action += hex[c >> 4];
                        action += hex[c & 15];
                    }
                    action += "> >>";
                } else if (dest != destinations.end()) {
                    action = " /Dest " + dest->second;
                } else if (area.target.starts_with("@") &&
                           destinations.contains(area.target.substr(1))) {
                    action = " /Dest " + destinations.at(area.target.substr(1));
                } else {
                    // A standalone page keeps the link rectangles so the label
                    // colour matches the full document, but a destination on
                    // another page cannot be annotated here.
                    continue;
                }
                if (area.target.starts_with("@@bib:")) {
                    // The page record marks a return whose first citation lives
                    // on another page. A standalone export can still see a later
                    // citation of the same key, which must not become the target.
                    const auto key = "bib:" + area.target.substr(6);
                    size_t call_page = doc.pages.size();
                    for (size_t earlier = 0;
                         earlier < doc.pages.size() && call_page == doc.pages.size();
                         ++earlier) {
                        for (const auto& other : doc.pages[earlier]) {
                            for (const auto& call : other.links) {
                                if (call.target == key) {
                                    call_page = earlier;
                                }
                            }
                        }
                    }
                    if (call_page == page_index) {
                        continue;
                    }
                }
                // Preserve shared edges between adjacent links and stay within one em.
                const auto edge = [&](double offset) {
                    return static_cast<int>(
                        std::lround(std::clamp((line.x + offset) * 1000., 0., double(page_width))));
                };
                const int x1 = edge(area.left);
                const int x2 = edge(area.right);
                const int baseline = page_height - line.y * 1000;
                const int y1 = std::max(0, baseline - line.size * 200);
                const int y2 = std::min(page_height, baseline + line.size * 800);
                if (x1 >= x2 || y1 >= y2) {
                    continue;
                }
                const bool external = reference_url(area.target);
                annotations += "<< /Type /Annot /Subtype /Link /Border [0 0 0] /C " +
                               std::string(external ? "[0.0 0.45 0.2]" : "[0.05 0.25 0.75]") +
                               " /Rect [" + decimal(x1) + " " + decimal(y1) + " " + decimal(x2) +
                               " " + decimal(y2) + "]" + action + " >> ";
            }
        }
        if (!annotations.empty()) {
            annotations = " /Annots [" + annotations + "]";
        }
        auto page_slot = objects.size();
        if (!first_page) {
            first_page = page_slot;
        }
        objects.emplace_back();
        bool local[6]{};
        std::string stream;
        if (page_dy) {
            stream = "1 0 0 1 0 " + decimal(page_dy) + " cm\n";
        }
        size_t image_index = 0;
        bool citation_continues = false;
        for (auto& line : page) {
            if (line.anchor == "pagesize") {
                continue;
            }
            if (line.anchor == "pagecolor" && line.color >= 0) {
                std::ostringstream rgb;
                rgb.imbue(std::locale::classic());
                rgb << std::fixed << std::setprecision(6);
                for (int shift : {16, 8, 0}) {
                    rgb << ((line.color >> shift) & 255) / 255.0 << ' ';
                }
                stream += "q " + rgb.str() + "rg 0 0 " + to_string(page_w) + " " +
                          to_string(page_h) + " re f Q\n";
                continue;
            }
            if (line.anchor.starts_with("pl:")) {
                continue;
            }
            if (line.drawWidth) {
                const int img_w = line.imageDrawWidth ? line.imageDrawWidth : line.drawWidth;
                const int img_h = line.imageDrawHeight ? line.imageDrawHeight : line.drawHeight;
                const double frame_y = page_h - line.y - line.drawHeight;
                stream += "q ";
                stream += to_string(line.x) + " " + to_string(frame_y) + " " +
                          to_string(line.drawWidth) + " " + to_string(line.drawHeight) + " re W n ";
                stream += to_string(img_w) + " 0 0 " + to_string(img_h) + " " +
                          to_string(line.x + line.imageShiftX) + " " +
                          to_string(frame_y + line.imageShiftY) + " cm /Im" +
                          to_string(image_index++) + " Do Q\n";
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
                used[slot] = local[slot] = true;
                stream += names[slot];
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
            // PDF base-font advances, matching the layout tables for each face.
            auto glyph_width = [&](unsigned char c, int face) {
                static constexpr int widths[4][95] = {
                    {250, 333, 408, 500, 500, 833, 778, 180, 333, 333, 500, 564, 250, 333, 250, 278,
                     500, 500, 500, 500, 500, 500, 500, 500, 500, 500, 278, 278, 564, 564, 564, 444,
                     921, 722, 667, 667, 722, 611, 556, 722, 722, 333, 389, 722, 611, 889, 722, 722,
                     556, 722, 667, 556, 611, 722, 722, 944, 722, 722, 611, 333, 278, 333, 469, 500,
                     333, 444, 500, 444, 500, 444, 333, 500, 500, 278, 278, 500, 278, 778, 500, 500,
                     500, 500, 333, 389, 278, 500, 500, 722, 500, 500, 444, 480, 200, 480, 541},
                    {250, 333, 555, 500, 500, 1000, 833, 278, 333, 333, 500, 570, 250, 333,
                     250, 278, 500, 500, 500, 500,  500, 500, 500, 500, 500, 500, 333, 333,
                     570, 570, 570, 500, 930, 722,  667, 722, 722, 667, 611, 778, 778, 389,
                     500, 778, 667, 944, 722, 778,  611, 778, 722, 556, 667, 722, 722, 1000,
                     722, 722, 667, 333, 278, 333,  581, 500, 333, 500, 556, 444, 556, 444,
                     333, 500, 556, 278, 333, 556,  278, 833, 556, 500, 556, 556, 444, 389,
                     333, 556, 500, 722, 500, 500,  444, 394, 220, 394, 520},
                    {250, 333, 420, 500, 500, 833, 778, 214, 333, 333, 500, 675, 250, 333, 250, 278,
                     500, 500, 500, 500, 500, 500, 500, 500, 500, 500, 333, 333, 675, 675, 675, 500,
                     920, 611, 611, 667, 722, 611, 611, 722, 722, 333, 444, 667, 556, 833, 667, 722,
                     611, 722, 611, 500, 556, 722, 611, 833, 611, 556, 556, 389, 278, 389, 422, 500,
                     333, 500, 500, 444, 500, 444, 278, 500, 500, 278, 278, 444, 278, 722, 500, 500,
                     500, 500, 389, 389, 278, 500, 444, 667, 444, 444, 389, 400, 275, 400, 541},
                    {250, 389, 555, 500, 500, 833, 778, 278, 333, 333, 500, 570, 250, 333, 250, 278,
                     500, 500, 500, 500, 500, 500, 500, 500, 500, 500, 333, 333, 570, 570, 570, 500,
                     832, 667, 667, 667, 722, 667, 667, 722, 778, 389, 500, 667, 611, 889, 722, 722,
                     611, 722, 667, 556, 611, 722, 667, 889, 667, 611, 611, 333, 278, 333, 570, 500,
                     333, 500, 500, 444, 500, 444, 333, 500, 556, 278, 278, 500, 278, 778, 556, 500,
                     500, 500, 389, 389, 278, 556, 444, 667, 500, 444, 389, 348, 220, 348, 570}};
                static constexpr int sans[95] = {
                    278,  278, 355, 556, 556, 889, 667, 191, 333, 333, 389, 584, 278, 333, 278, 278,
                    556,  556, 556, 556, 556, 556, 556, 556, 556, 556, 278, 278, 584, 584, 584, 556,
                    1015, 667, 667, 722, 722, 667, 611, 778, 722, 278, 500, 667, 556, 833, 722, 778,
                    667,  778, 722, 667, 611, 722, 667, 944, 667, 667, 611, 278, 278, 278, 469, 556,
                    333,  556, 556, 500, 556, 556, 278, 556, 556, 222, 222, 500, 222, 833, 556, 556,
                    556,  556, 333, 500, 278, 556, 500, 722, 500, 500, 500, 334, 260, 334, 584};
                if (c < 32 || c > 126) {
                    return 500;
                }
                if (face <= 0) {
                    return 600;
                }
                if (face == 5) {
                    return sans[c - 32];
                }
                return widths[std::min(face, 4) - 1][c - 32];
            };
            constexpr int link_blue = 0x1f4e79;
            constexpr int link_green = 0x0b7340;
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
                return numbered_entry &&
                       (target.starts_with("@bib:") || target.starts_with("@@bib:"));
            };
            std::vector<int> tint(colour_text.size(), -1);
            std::vector<double> origin(colour_text.size(), 0);
            auto mark_bytes = [&](size_t from, size_t to, int color) {
                for (size_t i = from; i < to && i < tint.size(); ++i) {
                    if (tint[i] < 0 || color == link_green) {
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
                               (static_cast<unsigned char>(colour_text[i + width_bytes]) & 0xc0) ==
                                   0x80) {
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
                                               reference_url(area.target) ? link_green : link_blue);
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
                                   (static_cast<unsigned char>(line.text[i + width_bytes]) &
                                    0xc0) == 0x80) {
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
                                           reference_url(area.target) ? link_green : link_blue);
                            }
                        }
                        i += width_bytes;
                    }
                }
                // Single-page export drops links whose destinations sit on another
                // page. Citation, URL and page-reference text stays identifiable,
                // so the same glyphs keep their colour on the extracted page.
                static const std::regex patterns[] = {
                    std::regex(R"(https://[^\s]+)"),
                    std::regex(R"(\[[0-9][^\]]*\])"),
                    std::regex(R"([A-Z][A-Za-z.'-]+, [0-9]{4}[a-z]?(?:, pp\.)?)"),
                    std::regex(
                        R"([A-Z][A-Za-z.'-]+(?:\s+[A-Z][A-Za-z.'-]+)?\s+\([0-9]{4}[a-z]?\))"),
                    std::regex(
                        R"((?:Theorems?|Lemmas?|Figures?|Tables?|Equations?|Algorithms?|Charts?|Sections?|Claims?|Steps?)\s+[0-9]+(?:\.[0-9]+)*(?:-[0-9]+(?:\.[0-9]+)*)?)"),
                    std::regex(R"(page [0-9]+)"),
                };
                // A standalone page drops jumps to other pages. Keep citation,
                // URL and page-reference colour on those linkless lines, and
                // leave bold headings alone when the same words are not links.
                if (line.links.empty() && line.face != Face::bold &&
                    line.face != Face::boldItalic) {
                    // Numeric bibliography lines start with the entry marker.
                    // Author-year text later on that line is not itself a link.
                    const bool bibliography =
                        (line.text.size() > 2 && line.text[0] == '[' &&
                         std::isdigit(static_cast<unsigned char>(line.text[1])) &&
                         line.text.find(']') != std::string::npos) ||
                        [&] {
                            const auto year = line.text.find('(');
                            return year != std::string::npos && line.text.find(", ") < year &&
                                   std::regex_search(line.text,
                                                     std::regex(R"(\([0-9]{4}[a-z]?\))"));
                        }();
                    const bool author_year_bibliography =
                        std::regex_search(line.text, std::regex(R"(\([0-9]{4}[a-z]?\)\.)")) &&
                        !(line.text.size() > 2 && line.text[0] == '[' &&
                          std::isdigit(static_cast<unsigned char>(line.text[1])));
                    for (size_t p = 0; p < std::size(patterns); ++p) {
                        if ((bibliography || author_year_bibliography) &&
                            (p == 1 || p == 2 || p == 3)) {
                            continue;
                        }
                        for (std::sregex_iterator
                                 it(line.text.begin(), line.text.end(), patterns[p]),
                             end;
                             it != end;
                             ++it) {
                            mark_bytes(size_t(it->position()),
                                       size_t(it->position() + it->length()),
                                       p == 0 ? link_green : link_blue);
                        }
                    }
                    if (citation_continues) {
                        std::smatch locator;
                        if (std::regex_search(
                                line.text, locator, std::regex(R"(^[0-9]+(?:-[0-9]+)?)"))) {
                            mark_bytes(0, size_t(locator.length()), link_blue);
                        }
                    }
                    if (author_year_bibliography) {
                        static const std::regex year(R"(\(([0-9]{4}[a-z]?)\))");
                        for (std::sregex_iterator it(line.text.begin(), line.text.end(), year), end;
                             it != end;
                             ++it) {
                            mark_bytes(size_t(it->position(1)),
                                       size_t(it->position(1) + it->length(1)),
                                       link_blue);
                        }
                    }
                }
                citation_continues = line.links.empty() && line.text.ends_with("pp.");
            }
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
                const bool coloured = line.color == -1 && std::ranges::any_of(tint, [](int color) {
                                          return color >= 0;
                                      });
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
            auto begin_logical_text = [&]() {
                stream += "/Span << /ActualText <FEFF";
                for (size_t pos = 0; pos < line.text.size();) {
                    unsigned cp = next_utf8(line.text, pos);
                    pdf_fonts::utf16(stream, cp == 1 ? 0xfffc : cp);
                }
                stream += "> >> BDC\n";
            };
            auto anchor = line.runs.begin();
            const bool mixed_math =
                line.bidi && !line.text.empty() && math_font >= 0 && line.size > 0 &&
                std::ranges::any_of(line.runs,
                                    [](const Run& run) { return !run.mathSource.empty(); });
            if (mixed_math) {
                // PDFium can reverse the replacement if it is attached to an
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
                    extent =
                        std::max(extent,
                                 part.offset + std::max(part.mathWidth,
                                                        double(part.advance) * line.size / 1000.));
                }
                const double stretch = 100000. * std::max(1., extent) /
                                       (line.size * double(carrier_advance) * double(count));
                begin_logical_text();
                stream += "q BT /U" + to_string(math_font) + " " + to_string(line.size) +
                          " Tf 3 Tr " + to_string(stretch) + " Tz " + to_string(line.x) + " " +
                          to_string(page_h - line.y) + " Td <" + code + "> Tj ET Q EMC\n";
                // An empty ActualText span leaks the first painted character
                // in PDFium. End the logical line with a normal space instead.
                stream += "/Span << /ActualText <FEFF0020> >> BDC\n";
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
                    begin_logical_text();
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
                                    color = reference_url(area.target) ? link_green : link_blue;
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
                            const int piece = at == std::string::npos || at + b >= tint.size()
                                                  ? -1
                                                  : tint[at + b];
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
                            const auto index =
                                pdf_fonts::Coverage::lookup(fonts[math_font], cp, true);
                            pdf_fonts::hex16(codes, coverage[math_font].nominal.at(index));
                            nominal += fonts[math_font].glyphs[index].advance;
                        }
                    }
                    stream += "> >> BDC q BT /";
                    if (math_font >= 0) {
                        stream += "U" + to_string(math_font);
                    } else {
                        used[0] = local[0] = true;
                        stream += names[0];
                    }
                    const double stretch =
                        100000. * run.mathWidth /
                        (double(line.size) * double(std::max<int64_t>(nominal, 1)));
                    stream += " " + to_string(line.size) + " Tf 3 Tr 0 Tw " + to_string(stretch) +
                              " Tz " + to_string(line.x + run.offset) + " " +
                              to_string(page_h - line.y) + " Td " +
                              (math_font >= 0 ? "<" + codes + ">" : "(" + codes + ")") +
                              " Tj ET Q EMC\n";
                }
                std::ostringstream cm;
                cm.imbue(std::locale::classic());
                cm << std::fixed << std::setprecision(9) << "q " << run.scale << " 0 0 "
                   << run.scale << " " << line.x + run.offset << " " << page_h - line.y << " cm\n";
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
                          to_string(y1) + " " + to_string(box_w) + " " + to_string(box_h) +
                          " re B Q\n";
            }
        }
        objects.push_back("<< /Length " + to_string(stream.size()) + " >>\nstream\n" + stream +
                          "endstream");
        std::string base_fonts;
        for (int i = 0; i < 6; ++i) {
            if (local[i]) {
                base_fonts += " /" + std::string(names[i]) + " " + to_string(i + 3) + " 0 R";
            }
        }
        objects[page_slot] = "<< /Type /Page /Parent 2 0 R /MediaBox [0 0 " + decimal(page_width) +
                             " " + decimal(page_height) + "] /Resources << /Font << " + base_fonts +
                             unicode_fonts +
                             " >> /ExtGState << /GS << /ca 0.45 /CA 0.45 /BM /Multiply >> ";
        for (const auto& state : blend_states) {
            const double alpha = std::clamp(state.first, 0, 100) / 100.0;
            std::ostringstream gs;
            gs.imbue(std::locale::classic());
            gs << std::fixed << std::setprecision(3) << "/GS" << state.first
               << (state.second ? "M" : "N") << " << /ca " << alpha << " /CA " << alpha << " /BM /"
               << (state.second ? "Multiply" : "Normal") << " >> ";
            objects[page_slot] += gs.str();
        }
        objects[page_slot] +=
            ">> " + images + ">> /Contents " + to_string(id + 1) + " 0 R" + annotations + " >>";
        for (auto& image : streams) {
            objects.push_back(std::move(image));
        }
    }
    for (int i = 0; i < 6; ++i) {
        if (!used[i]) {
            objects[2 + i] = "null";
        }
    }
    outlines.emit(objects);
    if (!doc.pages.empty()) {
        std::string labels = " /PageLabels << /Nums [";
        std::string previous;
        for (size_t page_index = 0; page_index < page_styles.size(); ++page_index) {
            const auto& style = page_styles[page_index];
            if (style == previous) {
                continue;
            }
            previous = style;
            const char* code = style == "roman" ? "r" : style == "alpha" ? "a" : "D";
            labels += std::to_string(page_index) + " << /S /" + code + " /St " +
                      std::to_string(page_index + 1) + " >> ";
        }
        labels += "] >> ";
        objects.front().insert(objects.front().rfind(">>"), labels);
    }
    std::string fields;
    std::vector<size_t> page_objects;
    {
        size_t cursor = 0;
        for (size_t i = 0; i < objects.size(); ++i) {
            if (objects[i].starts_with("<< /Type /Page ")) {
                page_objects.push_back(i);
            }
        }
        (void)cursor;
    }
    for (size_t page_index = 0; page_index < doc.pages.size(); ++page_index) {
        std::string page_fields;
        for (const auto& line : doc.pages[page_index]) {
            const bool text_field = line.anchor.starts_with("tf:") && line.anchor.size() > 3;
            const bool check_box = line.anchor.starts_with("cb:") && line.anchor.size() > 3;
            const bool choice = line.anchor.starts_with("ch:") && line.anchor.size() > 3;
            const bool button = line.anchor.starts_with("bt:") && line.anchor.size() > 3;
            if (!text_field && !check_box && !choice && !button) {
                continue;
            }
            const auto name = line.anchor.substr(3);
            double label_width = 0;
            if (!line.runs.empty()) {
                for (const auto& run : line.runs) {
                    label_width = std::max(label_width, run.offset + line.size * 0.6);
                }
            } else {
                label_width = line.size * 0.55 * double(line.text.size());
            }
            const int x1 = int(std::lround(line.x + label_width + 8));
            const int box_w = check_box ? 14 : 140;
            const int x2 = x1 + box_w;
            const int y2 = doc.target.height - line.y + line.size;
            const int y1 = doc.target.height - line.y - 2;
            const int box_h = y2 - y1;
            std::string appearance = "q 1 1 1 rg 0 0 0 RG 1 w 0.5 0.5 " + to_string(box_w - 1) +
                                     " " + to_string(std::max(1, box_h - 1)) + " re B Q\n";
            if (button) {
                appearance = "q 0.9 0.9 0.9 rg 0 0 0 RG 1 w 0.5 0.5 " + to_string(box_w - 1) + " " +
                             to_string(std::max(1, box_h - 1)) + " re B Q\n";
            }
            objects.push_back("<< /Type /XObject /Subtype /Form /BBox [0 0 " + to_string(box_w) +
                              " " + to_string(box_h) + "] /Resources << >> /Length " +
                              to_string(appearance.size()) + " >>\nstream\n" + appearance +
                              "endstream");
            const auto appearance_ref = to_string(objects.size()) + " 0 R";
            std::string widget =
                "<< /Type /Annot /Subtype /Widget /T (" + name + ") /Rect [" + to_string(x1) + " " +
                to_string(y1) + " " + to_string(x2) + " " + to_string(y2) +
                "] /F 4 /BS << /W 1 /S /S >> /MK << /BG [1 1 1] /BC [0 0 0] >> /AP << /N " +
                appearance_ref + " >> /P " + to_string(page_objects.at(page_index) + 1) + " 0 R";
            if (text_field) {
                widget += " /FT /Tx /Ff 0";
            } else if (check_box) {
                widget += " /FT /Btn /Ff 0 /V /Off /AS /Off";
            } else if (choice) {
                widget +=
                    " /FT /Ch /Ff 131072 /V (" + line.text.substr(0, line.text.find(" / ")) + ")";
                widget += " /Opt [";
                for (size_t at = 0; at < line.text.size();) {
                    const auto split = line.text.find(" / ", at);
                    const auto option = line.text.substr(
                        at, split == std::string::npos ? std::string::npos : split - at);
                    widget += " (" + option + ")";
                    if (split == std::string::npos) {
                        break;
                    }
                    at = split + 3;
                }
                widget += "]";
            } else {
                widget += " /FT /Btn /Ff 65536";
            }
            objects.push_back(widget + " >>");
            const auto ref = to_string(objects.size()) + " 0 R";
            if (!fields.empty()) {
                fields += ' ';
            }
            fields += ref;
            if (!page_fields.empty()) {
                page_fields += ' ';
            }
            page_fields += ref;
        }
        if (!page_fields.empty() && page_index < page_objects.size()) {
            auto& page = objects[page_objects[page_index]];
            const auto annots = page.find("/Annots [");
            if (annots == std::string::npos) {
                page.insert(page.rfind(">>"), " /Annots [" + page_fields + "] ");
            } else {
                page.insert(page.find(']', annots), " " + page_fields);
            }
        }
    }
    if (!fields.empty()) {
        objects.front().insert(objects.front().rfind(">>"),
                               " /AcroForm << /Fields [" + fields + "] /NeedAppearances true >> ");
    }
    const auto info = pdf_detail::emit_metadata(objects, doc.paper);
    objects[1] =
        "<< /Type /Pages /Kids [" + kids + "] /Count " + to_string(doc.pages.size()) + " >>";
    std::string bytes = "%PDF-1.4\n";
    if (!fonts.empty()) {
        bytes += "%\xe2\xe3\xcf\xd3\n";
    }
    std::ostringstream xref;
    xref.imbue(std::locale::classic());
    xref << "xref\n0 " << objects.size() + 1 << "\n0000000000 65535 f \n";
    size_t id = 0;
    for (auto& obj : objects) {
        xref << std::setw(10) << std::setfill('0') << bytes.size() << " 00000 n \n";
        bytes += to_string(++id) + " 0 obj\n" + obj + "\nendobj\n";
    }
    return bytes + xref.str() + "trailer\n<< /Size " + to_string(objects.size() + 1) +
           " /Root 1 0 R" + info + " >>\nstartxref\n" + to_string(bytes.size()) + "\n%%EOF\n";
}
} // namespace typiset
