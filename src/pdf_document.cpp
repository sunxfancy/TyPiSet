#include "pdf_document.hpp"
#include <map>
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace typiset::pdf_detail {
using std::to_string;

ResolvedLabels resolve_labels(const Layout& input) {
    ResolvedLabels result;
    auto roman = [](int value) {
        static constexpr const char* kTens[] = {
            "", "x", "xx", "xxx", "xl", "l", "lx", "lxx", "lxxx", "xc"};
        static constexpr const char* kOnes[] = {
            "", "i", "ii", "iii", "iv", "v", "vi", "vii", "viii", "ix"};
        if (value < 1 || value > 3999) {
            return std::to_string(value);
        }
        std::string out;
        out += std::string(value / 1000, 'm');
        value %= 1000;
        static constexpr const char* kHundreds[] = {
            "", "c", "cc", "ccc", "cd", "d", "dc", "dcc", "dccc", "cm"};
        out += kHundreds[value / 100];
        value %= 100;
        out += kTens[value / 10];
        out += kOnes[value % 10];
        return out;
    };
    bool needs_copy = false;
    auto& page_styles = result.styles;
    page_styles.resize(input.pages.size(), "decimal");
    std::string label_style = "decimal";
    for (size_t page_index = 0; page_index < input.pages.size(); ++page_index) {
        for (const auto& line : input.pages[page_index]) {
            if (line.text.find("\xe2\x80\xb9") != std::string::npos) {
                needs_copy = true;
            }
            if (line.anchor == "pl:roman" || line.anchor == "pl:alpha" ||
                line.anchor == "pl:decimal") {
                label_style = line.anchor.substr(3);
            }
        }
        needs_copy = needs_copy || label_style != "decimal";
        page_styles[page_index] = label_style;
    }
    if (!needs_copy) {
        return result;
    }
    auto& resolved = result.rewritten.emplace(input);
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
                const double end =
                    last + 1 < line.runs.size()
                        ? line.runs[last + 1].offset
                        : start + line.size * 0.6 * static_cast<double>(pending.size());
                const double digits = static_cast<double>(std::max<size_t>(1, pending.size()));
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
    return result;
}

void emit_forms(const Layout& doc,
                std::vector<std::string>& objects,
                const std::vector<size_t>& page_objects) {
    std::string fields;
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
}
} // namespace typiset::pdf_detail
