#include <typiset/error.hpp>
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
#include "pdf_document.hpp"
#include "pdf_content.hpp"
#include <sstream>
#include <stdexcept>
#include <typiset/typiset.hpp>
#include <vector>

namespace typiset {
namespace {
using std::to_string;

std::string decimal(int milli) {
    if (milli % 1000 == 0) {
        return to_string(milli / 1000);
    }
    const auto magnitude = std::abs(milli);
    return (milli < 0 ? "-" : "") + to_string(magnitude / 1000) + "." +
           to_string(1000 + magnitude % 1000).substr(1);
}

using Destinations = std::map<std::string, std::string>;

Destinations index_pages(const Layout& doc, size_t page_id, pdf_detail::Outlines& outlines) {
    // Each page owns its page dictionary, content stream and optional images.
    // Index the final physical positions before emitting forward links.
    std::map<std::string, std::string> destinations;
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
            if (line.draw_width) {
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
            if (line.anchor.empty() && !line.heading_level) {
                continue;
            }
            auto destination = position(line.x);
            if (line.heading_level) {
                outlines.add(line.heading_level, line.heading_text, destination);
            } else if (line.anchor.size() > 3 && line.anchor.starts_with("bm") &&
                       line.anchor[2] >= '1' && line.anchor[2] <= '6') {
                outlines.add(unsigned(line.anchor[2] - '0'), line.text, destination);
            }
            if (!line.anchor.empty() &&
                !destinations.emplace(line.anchor, std::move(destination)).second) {
                throw Error(ErrorCode::pdf, "duplicate PDF destination");
            }
        }
        page_id += 2 + images;
    }
    return destinations;
}

std::string link_annotations(const Layout& doc,
                             size_t page_index,
                             int page_width,
                             int page_height,
                             const Destinations& destinations) {
    const auto& page = doc.pages[page_index];
    std::string annotations;
    for (const auto& line : page) {
        for (const auto& area : line.links) {
            const auto dest = area.target.starts_with("@@bib:")
                                  ? destinations.find(area.target.substr(1))
                                  : destinations.find(area.target);
            std::string action;
            if (reference_url(area.target)) {
                static constexpr char kHex[] = "0123456789ABCDEF";
                action = " /A << /S /URI /URI <";
                for (unsigned char c : area.target) {
                    action += kHex[c >> 4];
                    action += kHex[c & 15];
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
                           " /Rect [" + decimal(x1) + " " + decimal(y1) + " " + decimal(x2) + " " +
                           decimal(y2) + "]" + action + " >> ";
        }
    }
    if (!annotations.empty()) {
        annotations = " /Annots [" + annotations + "]";
    }
    return annotations;
}

std::string
serialize(const std::vector<std::string>& objects, const std::string& info, bool embedded) {
    std::string bytes = "%PDF-1.4\n";
    if (embedded) {
        bytes += "%\xe2\xe3\xcf\xd3\n";
    }
    size_t capacity = bytes.size();
    for (const auto& object : objects) {
        capacity += object.size() + 48;
    }
    bytes.reserve(capacity + 128);
    std::ostringstream xref;
    xref.imbue(std::locale::classic());
    xref << "xref\n0 " << objects.size() + 1 << "\n0000000000 65535 f \n";
    size_t id = 0;
    for (auto& obj : objects) {
        xref << std::setw(10) << std::setfill('0') << bytes.size() << " 00000 n \n";
        bytes += to_string(++id) + " 0 obj\n";
        bytes += obj;
        bytes += "\nendobj\n";
    }
    const auto xref_offset = bytes.size();
    bytes += xref.str() + "trailer\n<< /Size " + to_string(objects.size() + 1) + " /Root 1 0 R" +
             info + " >>\nstartxref\n" + to_string(xref_offset) + "\n%%EOF\n";
    return bytes;
}
} // namespace

std::string pdf(const Layout& incoming, PdfOptions options) {
    using std::to_string;
    const auto [page_styles, resolved] = pdf_detail::resolve_labels(incoming);
    const Layout& doc = resolved ? *resolved : incoming;
    if (!page_units::valid(doc.target.width, doc.media.width) ||
        !page_units::valid(doc.target.height, doc.media.height)) {
        throw Error(ErrorCode::pdf, "invalid PDF page dimensions");
    }
    const int width = doc.media.width ? doc.media.width : doc.target.width * 1000;
    const int height = doc.media.height ? doc.media.height : doc.target.height * 1000;
    const int dy = height - doc.target.height * 1000;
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
                if (!run.math_source.empty() && math_font >= 0) {
                    auto& nominal = coverage[math_font].nominal;
                    nominal.try_emplace(carrier_index, 0);
                    if (!line.bidi) {
                        for (size_t pos = 0; pos < run.math_source.size();) {
                            auto cp = next_utf8(run.math_source, pos);
                            nominal.try_emplace(pdf_fonts::Coverage::lookup(
                                                    fonts[math_font], cp < 32 ? ' ' : cp, true),
                                                0);
                        }
                    }
                }
                if (run.gid && run.font < 0) {
                    throw Error(ErrorCode::pdf, "missing PDF font for shaped glyph");
                }
                if (run.font < 0) {
                    continue;
                }
                if (size_t(run.font) >= fonts.size() || run.scale != 0) {
                    throw Error(ErrorCode::pdf, "invalid PDF text run");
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
    pdf_detail::Outlines outlines;
    const auto destinations = index_pages(doc, objects.size() + 1, outlines);
    const pdf_detail::FontResources resources{
        fonts, coverage, math_font, carrier_advance, carrier_code};
    std::vector<size_t> page_objects;
    std::string kids;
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
        for (auto& l : page) {
            if (l.anchor == "pagesize") {
                continue;
            }
            if (l.draw_width) {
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
        const auto annotations =
            link_annotations(doc, page_objects.size(), page_width, page_height, destinations);
        auto page_slot = objects.size();
        page_objects.push_back(page_slot);
        objects.emplace_back();
        auto [stream, local, blend_states] =
            pdf_detail::paint_page(page, page_w, page_h, resources);
        if (page_dy) {
            stream.insert(0, "1 0 0 1 0 " + decimal(page_dy) + " cm\n");
        }
        objects.push_back("<< /Length " + to_string(stream.size()) + " >>\nstream\n" + stream +
                          "endstream");
        std::string base_fonts;
        for (int i = 0; i < 6; ++i) {
            if (local[i]) {
                used[i] = true;
                base_fonts +=
                    " /" + std::string(pdf_detail::kBaseNames[i]) + " " + to_string(i + 3) + " 0 R";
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
    if (options.include_outlines) {
        outlines.emit(objects);
    }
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
    pdf_detail::emit_forms(doc, objects, page_objects);
    const auto info =
        options.include_metadata ? pdf_detail::emit_metadata(objects, doc.paper) : std::string{};
    objects[1] =
        "<< /Type /Pages /Kids [" + kids + "] /Count " + to_string(doc.pages.size()) + " >>";
    return serialize(objects, info, !fonts.empty());
}
} // namespace typiset
