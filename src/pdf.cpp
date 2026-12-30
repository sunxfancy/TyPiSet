#include "page_units.hpp"
#include "doi.hpp"
#include "pdf_fonts.hpp"
#include "pdf_outlines.hpp"
#include "pdf_metadata.hpp"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <locale>
#include <map>
#include <sstream>
#include <stdexcept>
#include <typiset/typiset.hpp>

namespace typiset {
std::string pdf(const Layout& incoming) {
    using std::to_string;
    Layout resolved = incoming;
    std::map<std::string, int> page_of;
    for (size_t page = 0; page < resolved.pages.size(); ++page) {
        for (const auto& line : resolved.pages[page]) {
            if (!line.anchor.empty()) {
                page_of.try_emplace(line.anchor, int(page) + 1);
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
            const auto found = page_of.find(id);
            const auto label = found == page_of.end() ? std::string("?") : std::to_string(found->second);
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
                const bool starts = run.scale == 0 && run.content.find("\xe2\x80\xb9") != std::string::npos;
                if (!starts) {
                    rewritten.push_back(run);
                    ++i;
                    continue;
                }
                std::string pending = run.content;
                size_t last = i;
                while (pending.find("\xe2\x80\xba") == std::string::npos && last + 1 < line.runs.size() &&
                       line.runs[last + 1].scale == 0) {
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
                const double end = last + 1 < line.runs.size() ? line.runs[last + 1].offset
                                                              : start + line.size * 0.6 * pending.size();
                const double digits = std::max<size_t>(1, pending.size());
                const double shift = (end - start) - line.size * 0.55 * digits;
                for (size_t j = last + 1; j < line.runs.size(); ++j) {
                    line.runs[j].offset -= shift;
                }
                i = last + 1;
            }
            line.runs.swap(rewritten);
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
        "<< /Type /Font /Subtype /Type1 /BaseFont /Times-BoldItalic /Encoding /WinAnsiEncoding >>"};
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
        for (const auto& line : page) {
            if (line.drawWidth) {
                ++images;
            }
            auto position = [&](int x) {
                const int y =
                    std::min(doc.target.height, doc.target.height - line.y + line.size + 2);
                return "[" + to_string(page_id) + " 0 R /XYZ " + to_string(std::max(0, x - 2)) +
                       " " + page_y(y) + " null]";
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
    static constexpr const char* names[] = {"F", "R", "B", "I", "BI"};
    bool used[5]{};
    for (auto& page : doc.pages) {
        auto id = objects.size() + 1;
        kids += to_string(id) + " 0 R ";
        std::string images;
        std::vector<std::string> streams;
        for (auto& l : page) {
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
                    throw std::runtime_error("unresolved PDF link");
                }
                // Preserve shared edges between adjacent links and stay within one em.
                const auto edge = [&](double offset) {
                    return static_cast<int>(
                        std::lround(std::clamp((line.x + offset) * 1000., 0., double(width))));
                };
                const int x1 = edge(area.left);
                const int x2 = edge(area.right);
                const int baseline = height - line.y * 1000;
                const int y1 = std::max(0, baseline - line.size * 200);
                const int y2 = std::min(height, baseline + line.size * 800);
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
        bool local[5]{};
        std::string stream;
        if (dy) {
            stream = "1 0 0 1 0 " + decimal(dy) + " cm\n";
        }
        size_t image_index = 0;
        for (auto& line : page) {
            if (line.drawWidth) {
                stream += "q " + to_string(line.drawWidth) + " 0 0 " + to_string(line.drawHeight) +
                          " " + to_string(line.x) + " " +
                          to_string(doc.target.height - line.y - line.drawHeight) + " cm /Im" +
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

            auto text = [&](double offset, const std::string& fragment, int face = 0) {
                stream += "BT /";
                const auto slot = face ? face : static_cast<int>(line.face);
                if (slot < 0 || slot >= 5) {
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
                          to_string(doc.target.height - line.y) + " Td (";
                for (char c : fragment) {
                    if (c == '(' || c == ')' || c == '\\') {
                        stream += '\\';
                    }
                    stream += c;
                }
                stream += ") Tj ET\n";
            };
            if (line.runs.empty()) {
                text(0, line.text);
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
                          to_string(doc.target.height - line.y) + " Td <" + code +
                          "> Tj ET Q EMC\n";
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
                    if (run.font >= 0) {
                        stream += pdf_fonts::show(fonts[run.font],
                                                  line,
                                                  run,
                                                  doc.target.height - line.y,
                                                  coverage[run.font]);
                    } else {
                        text(run.offset, run.content, run.face);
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
                              to_string(doc.target.height - line.y) + " Td " +
                              (math_font >= 0 ? "<" + codes + ">" : "(" + codes + ")") +
                              " Tj ET Q EMC\n";
                }
                std::ostringstream cm;
                cm.imbue(std::locale::classic());
                cm << std::fixed << std::setprecision(9) << "q " << run.scale << " 0 0 "
                   << run.scale << " " << line.x + run.offset << " " << doc.target.height - line.y
                   << " cm\n";
                stream += cm.str() + run.content + "\nQ\n";
            }
            if (line.bidi && !line.runs.empty()) {
                stream += "EMC\n";
            }
            if (line.color != -1) {
                stream += "Q\n";
            }
            if (line.anchor.starts_with("tf:") && line.anchor.size() > 3) {
                double label_width = 0;
                if (!line.runs.empty()) {
                    for (const auto& run : line.runs) {
                        label_width = std::max(label_width, run.offset + line.size * 0.6);
                    }
                } else {
                    label_width = line.size * 0.55 * double(line.text.size());
                }
                const int x1 = int(std::lround(line.x + label_width + 8));
                const int y1 = doc.target.height - line.y - 2;
                const int box_h = std::max(12, line.size + 2);
                stream += "q 1 1 1 rg 0 0 0 RG 1 w " + to_string(x1) + " " + to_string(y1) +
                          " 140 " + to_string(box_h) + " re B Q\n";
            }
        }
        objects.push_back("<< /Length " + to_string(stream.size()) + " >>\nstream\n" + stream +
                          "endstream");
        std::string base_fonts;
        for (int i = 0; i < 5; ++i) {
            if (local[i]) {
                base_fonts += " /" + std::string(names[i]) + " " + to_string(i + 3) + " 0 R";
            }
        }
        objects[page_slot] = "<< /Type /Page /Parent 2 0 R /MediaBox [0 0 " + decimal(width) + " " +
                             decimal(height) + "] /Resources << /Font << " + base_fonts +
                             unicode_fonts + " >> " + images + ">> /Contents " + to_string(id + 1) +
                             " 0 R" + annotations + " >>";
        for (auto& image : streams) {
            objects.push_back(std::move(image));
        }
    }
    for (int i = 0; i < 5; ++i) {
        if (!used[i]) {
            objects[2 + i] = "null";
        }
    }
    outlines.emit(objects);
    if (!doc.pages.empty()) {
        objects.front().insert(objects.front().rfind(">>"),
                               " /PageLabels << /Nums [0 << /S /D /St 1 >>] >> ");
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
            if (!line.anchor.starts_with("tf:") || line.anchor.size() <= 3) {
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
            const int x2 = x1 + 140;
            const int y2 = doc.target.height - line.y + line.size;
            const int y1 = doc.target.height - line.y - 2;
            const int box_w = x2 - x1;
            const int box_h = y2 - y1;
            const std::string appearance =
                "q 1 1 1 rg 0 0 0 RG 1 w 0.5 0.5 " + to_string(box_w - 1) + " " +
                to_string(box_h - 1) + " re B Q\n";
            objects.push_back("<< /Type /XObject /Subtype /Form /BBox [0 0 " + to_string(box_w) +
                              " " + to_string(box_h) + "] /Resources << >> /Length " +
                              to_string(appearance.size()) + " >>\nstream\n" + appearance +
                              "endstream");
            const auto appearance_ref = to_string(objects.size()) + " 0 R";
            objects.push_back("<< /Type /Annot /Subtype /Widget /FT /Tx /T (" + name +
                              ") /Ff 0 /Rect [" + to_string(x1) + " " + to_string(y1) + " " +
                              to_string(x2) + " " + to_string(y2) +
                              "] /F 4 /BS << /W 1 /S /S >> /MK << /BG [1 1 1] /BC [0 0 0] >> /AP << /N " +
                              appearance_ref + " >> /P " +
                              to_string(page_objects.at(page_index) + 1) + " 0 R >>");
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
                               " /AcroForm << /Fields [" + fields +
                                   "] /NeedAppearances true >> ");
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
