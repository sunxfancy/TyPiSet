#include <typiset/error.hpp>
#include "article_layout.hpp"
#include "pagination.hpp"
#include "block_layout.hpp"
#include "flow_internal.hpp"
#include "style_properties.hpp"
#include "paragraph.hpp"
#include "unicode_wrap.hpp"

namespace typiset::flow {
namespace {
// Running heads are margin furniture. Derive them after pagination so they
// cannot change the flow, duplicate a destination or introduce a new outline.
std::string running_text(const Document& doc, std::string_view anchor) {
    for (const auto& block : doc.blocks) {
        if (block.component.anchor == anchor) {
            return block.text;
        }
    }
    return {};
}

void add_running_heads(Layout& result,
                       const Document& doc,
                       const PageGeometry& geometry,
                       int mode) {
    const auto& p = geometry.profile;
    if (!mode || p.margin < 12 || (mode < 3 && result.pages.size() < 2)) {
        return;
    }
    if (mode >= 3) {
        const auto left = running_text(doc, "run:left");
        const auto right = running_text(doc, "run:right");
        const int size = std::clamp(p.size - 2, 6, 9);
        for (size_t n = 0; n < result.pages.size(); ++n) {
            if (mode == 3 && !n) {
                continue;
            }
            auto& lines = result.pages[n];
            const int baseline = std::max(size + 2, p.margin / 2);
            const int origin = geometry.left(n + 1);
            if (!left.empty()) {
                Line head{origin, baseline, size, left, Face::roman};
                lines.insert(lines.begin(), std::move(head));
            }
            std::string tail = mode == 4 ? std::to_string(n + 1) : right;
            if (!tail.empty()) {
                int width = 0;
                for (unsigned char c : tail) {
                    if (c >= 32 && c <= 126) {
                        width += advance(Face::roman, static_cast<char>(c)) * size;
                    }
                }
                Line head{origin + geometry.content_width - (width + 999) / 1000,
                          baseline,
                          size,
                          std::move(tail),
                          Face::roman};
                lines.insert(lines.begin(), std::move(head));
            }
        }
        return;
    }
    size_t current = 0;
    size_t measured = doc.blocks.size();
    Line head{};
    bool fits = false;
    for (size_t n = 0; n < result.pages.size(); ++n) {
        auto& lines = result.pages[n];
        auto source = current;
        bool found = false;
        if (mode == 2) {
            for (const auto& line : lines) {
                if (line.heading_level != 1) {
                    continue;
                }
                current = line.heading_source;
                if (!found) {
                    source = current;
                }
                found = true;
            }
        }
        if (!n) {
            continue;
        }
        if (measured != source) {
            measured = source;
            fits = false;
            Block label{};
            label.text = doc.blocks.at(source).text;
            label.formulas = doc.blocks[source].formulas;
            label.appearance.paragraph.alignment = TextAlign::center;
            // Keep the entire title legible. Leave a tight margin empty
            // instead of overlapping content or cutting a shaping cluster.
            for (int size = std::clamp(p.size - 2, 6, 10); size >= 6; --size) {
                label.appearance.size = size;
                auto rows = wrap(label, geometry.content_width, p.size, doc.fonts);
                if (rows.size() != 1 || rows.front().height + 2 > p.margin) {
                    continue;
                }
                auto& row = rows.front();
                head = std::move(row.line);
                head.y = (p.margin - row.height) / 2 + row.rise + size;
                fits = true;
                break;
            }
        }
        if (fits) {
            lines.insert(lines.begin(), head);
            lines.front().x += geometry.left(n + 1);
        }
    }
}

void add_page_numbers(Layout& result, const Profile& profile) {
    const auto [w, h] = profile.target;
    const int base = profile.size;
    const int margin = profile.bottom_margin();
    int number = 0;
    for (auto& page : result.pages) {
        auto label = std::to_string(++number);
        int size = std::max(6, base - 2);
        const auto offset = profile.left_margin() - profile.right_margin() +
                            (number % 2 ? profile.gutter : -profile.gutter);
        page.push_back({(w + offset - static_cast<int>(label.size()) * size / 2) / 2,
                        h - std::max(base / 2, margin / 2),
                        size,
                        label,
                        Face::roman});
    }
}

// Labels and table cells can originate outside the body shaper. Preserve
// their measured width and column alignment when using an embedded face.
static void embed_labels(Layout& layout) {
    if (layout.fonts.empty()) {
        return;
    }
    auto select = [&](Run& run, Face base) {
        if (run.font >= 0 || run.scale != 0 || run.content.empty()) {
            return;
        }
        const auto face = run.face ? static_cast<Face>(run.face) : base;
        if (face < Face::mono || face > Face::bold_italic) {
            return;
        }
        // Listing keywords and comments paint styled spans on a mono line.
        // Courier/Helvetica base slots stay visibly bold or italic; embedded
        // regular Latin faces would ignore the span style in export.
        if (base == Face::mono && face != Face::mono) {
            return;
        }
        int64_t width = 0;
        for (unsigned char c : run.content) {
            if (c < 32 || c > 126) {
                return;
            }
            width += face == Face::mono ? 600 : advance(face, static_cast<char>(c));
        }
        if (width <= 0 || width > 1000000) {
            return;
        }
        for (int style : {int(face), 0}) {
            for (size_t i = 0; i < layout.fonts.size(); ++i) {
                auto& font = layout.fonts[i];
                if (font.style != style) {
                    continue;
                }
                // Never stretch a proportional face to the aggregate width
                // of a code line. Keep Courier if no fixed face was embedded.
                if (face == Face::mono) {
                    const auto* thin = cjk::lookup_glyph(font, 'i');
                    const auto* wide = cjk::lookup_glyph(font, 'W');
                    if (!thin || !wide || thin->advance != wide->advance) {
                        continue;
                    }
                }
                int64_t natural = 0;
                for (unsigned char c : run.content) {
                    const auto* g = cjk::lookup_glyph(font, c);
                    if (!g) {
                        natural = 0;
                        break;
                    }
                    natural += g->advance;
                }
                if (natural > 0) {
                    run.font = static_cast<int>(i);
                    run.advance = static_cast<int>(width);
                    return;
                }
            }
        }
    };
    for (auto& page : layout.pages) {
        for (auto& line : page) {
            if (line.runs.empty() && !line.text.empty() && !line.draw_width) {
                Run run{0, 0, line.text};
                select(run, line.face);
                if (run.font >= 0) {
                    line.runs.push_back(std::move(run));
                }
            } else {
                for (auto& run : line.runs) {
                    select(run, line.face);
                }
            }
        }
    }
}

// A return link must not silently move to a later citation when a page is
// opened in isolation. Distinguish local (@bib:) from remote (@@bib:)
// destinations in the page record. Compressed ranges may hide a number
// entirely, in which case the measured marker stays plain text.
static void bind_reference_returns(Layout& result) {
    std::map<std::string, size_t, std::less<>> first;
    for (size_t page = 0; page < result.pages.size(); ++page) {
        for (auto& line : result.pages[page]) {
            for (auto it = line.links.begin(); it != line.links.end();) {
                if (it->target.starts_with("bib:")) {
                    first.try_emplace(it->target, page);
                } else if (it->target.starts_with("@bib:")) {
                    const auto call = first.find(std::string_view(it->target).substr(1));
                    if (call == first.end()) {
                        it = line.links.erase(it);
                        continue;
                    }
                    if (call->second != page) {
                        it->target.insert(0, 1, '@');
                    }
                }
                ++it;
            }
        }
    }
}

// Append margin labels after column balancing. Neither the measurements nor
// the order of the original lines changes, including on cached reflows.
static void add_line_numbers(Layout& layout, const PageGeometry& page, int mode) {
    if (page.profile.columns > 2) {
        throw Error(ErrorCode::layout, "line numbers require one or two columns");
    }
    size_t number = 0;
    for (size_t i = 0; i < layout.pages.size(); ++i) {
        if (mode == 1) {
            number = 0;
        }
        auto& lines = layout.pages[i];
        const int left = page.left(i + 1);
        const int right = left + page.content_width;
        const auto count = lines.size();
        for (size_t j = 0; j < count; ++j) {
            const auto& row = lines[j];
            if (!row.numbered_body_line) {
                continue;
            }
            const bool second =
                page.regions.size() == 2 && row.x >= left + page.regions[1].bounds.x;
            auto digits = std::to_string(++number);
            const int width = 4 * static_cast<int>(digits.size());
            const int x = second ? right + 4 : left - 4 - width;
            if (x < 0 || x + width > page.profile.target.width) {
                throw Error(ErrorCode::layout, "increase page margins for line numbers");
            }
            Line label{x, row.y, 6, std::move(digits), Face::mono};
            label.color = 0x666666;
            lines.push_back(std::move(label));
        }
    }
}

} // namespace

void finish_story(Layout& layout) {
    bind_reference_returns(layout);
    embed_labels(layout);
}

void finish_article(Layout& result,
                    const Document& doc,
                    const PageGeometry& page,
                    const Appearance& title,
                    Target origin,
                    std::span<const Profile> page_profiles) {
    const auto& profile = page.profile;
    if (title.line_numbers) {
        add_line_numbers(result, page, title.line_numbers);
    }
    add_running_heads(result, doc, page, title.running_head);
    if (!title.folio) {
        add_page_numbers(result, profile);
    }
    const Appearance furniture =
        doc.blocks.empty() ? Appearance{} : doc.blocks.front().appearance.resolved(profile.target);
    const auto setting = [&](engine::Extra property, int fallback = 0) {
        return engine::extra(furniture, property, engine::extra(title, property, fallback));
    };
    const int page_color = setting(engine::Extra::page_color, -1);
    const bool frame = setting(engine::Extra::show_frame) != 0;
    const int margin_notes = setting(engine::Extra::margin_par);
    const bool sided = setting(engine::Extra::twoside) != 0;
    const bool show_crop = setting(engine::Extra::show_crop) != 0;
    const bool reverse_notes = setting(engine::Extra::reverse_notes) != 0;
    for (size_t n = 0; n < result.pages.size(); ++n) {
        auto& lines = result.pages[n];
        const Profile& sheet = page_profiles[n];
        if (frame) {
            const int inset = 2;
            const int left =
                std::max(0, sheet.left_margin() + ((n + 1) % 2 ? sheet.gutter : 0) - inset);
            const int top = std::max(0, sheet.margin - inset);
            Line box{left, top, 0, "", Face::roman};
            box.anchor = "showframe";
            const int fw = std::min(sheet.target.width - left,
                                    sheet.target.width - sheet.left_margin() -
                                        sheet.right_margin() - sheet.gutter + inset * 2);
            const int fh =
                std::min(sheet.target.height - top,
                         sheet.target.height - sheet.margin - sheet.bottom_margin() + inset * 2);
            box.runs.push_back({0,
                                1,
                                "0.8 0.1 0.1 RG 0.6 w 0 0 " + std::to_string(fw) + " " +
                                    std::to_string(-fh) + " re S"});
            lines.insert(lines.begin(), std::move(box));
        }
        if (show_crop) {
            const int mark = 14;
            const int w = sheet.target.width;
            const int h = sheet.target.height;
            Line crop{0, 0, 0, "", Face::roman};
            crop.anchor = "showframe";
            auto stroke = [&](int x1, int y1, int x2, int y2) {
                return std::to_string(x1) + " " + std::to_string(-y1) + " m " + std::to_string(x2) +
                       " " + std::to_string(-y2) + " l S ";
            };
            crop.runs.push_back({0,
                                 1,
                                 "0 0 0 RG 0.5 w " + stroke(0, 8, mark, 8) + stroke(8, 0, 8, mark) +
                                     stroke(w - mark, 8, w, 8) + stroke(w - 8, 0, w - 8, mark) +
                                     stroke(0, h - 8, mark, h - 8) + stroke(8, h - mark, 8, h) +
                                     stroke(w - mark, h - 8, w, h - 8) +
                                     stroke(w - 8, h - mark, w - 8, h)});
            lines.insert(lines.begin(), std::move(crop));
        }
        if (page_color >= 0) {
            Line fill{0, 0, 0, "", Face::roman};
            fill.anchor = "pagecolor";
            fill.color = page_color;
            lines.insert(lines.begin(), std::move(fill));
        }
        if (sided && n % 2 == 1) {
            const int shift = sheet.left_margin() - sheet.right_margin();
            for (auto& line : lines) {
                if (line.anchor != "pagecolor" && line.anchor != "showframe" &&
                    line.anchor != "marginpar") {
                    line.x -= shift;
                }
            }
        }
        const int note_width = std::max(margin_notes, 36);
        const int body_right = sheet.target.width - sheet.right_margin();
        for (auto& line : lines) {
            if (line.anchor != "marginpar") {
                continue;
            }
            line.face = Face::italic;
            int note_x = body_right + 8;
            if (reverse_notes || (sided && n % 2 == 1)) {
                note_x = 2;
            }
            if (note_x + note_width > sheet.target.width - 2) {
                note_x = std::max(2, sheet.target.width - note_width - 2);
            }
            line.x = note_x;
            line.color = line.color < 0 ? 0x555555 : line.color;
            line.anchor.clear();
        }
        if (sheet.target != origin) {
            Line size_mark{sheet.target.width, sheet.target.height, 0, "", Face::roman};
            size_mark.anchor = "pagesize";
            lines.insert(lines.begin(), std::move(size_mark));
        }
    }
    finish_story(result);
    align_framed_listing_lines(result);
}
} // namespace typiset::flow
