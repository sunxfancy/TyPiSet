#include "block_layout.hpp"
#include "grid.hpp"
#include "paragraph.hpp"
#include "unicode_wrap.hpp"
#include "style_properties.hpp"
#include "drawing.hpp"
#include "utf8.hpp"
#include <cmath>
#include <iomanip>
#include <locale>
#include <ranges>
#include <sstream>

namespace typiset::flow {
bool framed_listing_unicode(std::string_view text) {
    for (size_t pos = 0; pos < text.size();) {
        if (next_utf8(text, pos) > 127) {
            return true;
        }
    }
    return false;
}

Box drawing_box(const Block& b, int width, int base, int capacity, const Fonts& fonts) {
    Drawing drawing(b.text);
    double scale = std::min({double(width) / drawing.width,
                             double(std::max(1, capacity - base * 3)) / drawing.height,
                             1.3});
    int left = (width - int(drawing.width * scale)) / 2;
    Box result{{}, int(std::ceil(scale * drawing.height)), base / 2, false};
    std::ostringstream path;
    path.imbue(std::locale::classic());
    auto rgb = [&](int color, const char* fallback) {
        if (color < 0) {
            return std::string(fallback);
        }
        std::ostringstream out;
        out.setf(std::ios::fixed);
        out.precision(3);
        out << ((color >> 16) & 255) / 255.0 << ' ' << ((color >> 8) & 255) / 255.0 << ' '
            << (color & 255) / 255.0 << ' ';
        return out.str();
    };
    for (auto& [op, x, y, u, v, label] : drawing.items) {
        if (op == "text" && non_ascii(label)) {
            Block temp{0, label};
            int slot = std::max(1, int(u * scale));
            int size =
                std::min(b.appearance.size ? b.appearance.size : base, int(std::round(13 * scale)));
            for (; size >= 5; --size) {
                auto lines =
                    unicode_wrap(temp, slot, size, size, Face::roman, true, false, fonts, true);
                if (lines.size() != 1) {
                    continue;
                }
                auto& line = lines.front().line;
                line.x += left + int(x * scale) - slot / 2;
                line.y = int(y * scale) + size / 3;
                result.children.push_back(std::move(line));
                break;
            }
            if (size < 5) {
                throw flow::FrameFitError("drawing label too long for target: " + label);
            }
            continue;
        }
        if (op == "text") {
            int units = 0;
            for (char ch : label) {
                units += advance(Face::roman, ch);
            }
            int size =
                std::min(b.appearance.size ? b.appearance.size : base, int(std::round(13 * scale)));
            size = std::min(size, int(u * scale * 1000 / std::max(1, units)));
            if (size < 5) {
                throw flow::FrameFitError("drawing label too long for target: " + label);
            }
            int dx = int(x * scale - units * size / 2000.);
            result.children.push_back(
                {left + dx, int(y * scale) + size / 3, size, label, Face::roman});
            continue;
        }
        if (op == "rgbfill" || op == "rgbline") {
            const auto& spec = label;
            const auto comma = spec.find(',');
            const auto comma2 = spec.find(',', comma + 1);
            const double r = std::stoi(spec.substr(0, comma)) / 255.;
            const double g = std::stoi(spec.substr(comma + 1, comma2 - comma - 1)) / 255.;
            const double bch = std::stoi(spec.substr(comma2 + 1)) / 255.;
            if (op == "rgbfill") {
                path << r << ' ' << g << ' ' << bch << " rg " << x << " " << -v << " " << u - x
                     << " " << v - y << " re f ";
            } else {
                path << r << ' ' << g << ' ' << bch << " RG 1.45 w " << x << " " << -y << " m " << u
                     << " " << -v << " l S ";
            }
            continue;
        }
        path << (op == "grid" ? "0.82 G 0.6 w "
                              : rgb(b.appearance.color, "0.09 0.24 0.36 ") + "RG 1.45 w ");
        if (op == "fill" || op == "box") {
            path << (op == "fill" ? rgb(b.appearance.color, "0.07 0.42 0.53 ") + "rg "
                                  : rgb(b.appearance.background, "0.93 0.97 0.98 ") + "rg ")
                 << x << " " << -v << " " << u - x << " " << v - y << " re "
                 << (op == "fill" ? "f " : "B ");
        } else if (op == "circle") {
            const double cx = (x + u) / 2.;
            const double cy = -(y + v) / 2.;
            const double radius = std::max(0.5, std::min(u - x, v - y) / 2.);
            path << (rgb(b.appearance.color, "0.07 0.42 0.53 ") + "rg ");
            constexpr int segments = 12;
            for (int i = 0; i <= segments; ++i) {
                const double t = 2 * 3.14159265358979323846 * i / segments;
                const double px = cx + radius * std::cos(t);
                const double py = cy - radius * std::sin(t);
                path << px << " " << py << (i ? " l " : " m ");
            }
            path << "h f ";
        } else if (op == "diamond") {
            int mx = (x + u) / 2;
            int my = -(y + v) / 2;
            path << rgb((b.appearance.background >= 0 ? b.appearance.background
                                                      : b.appearance.color),
                        "1 0.94 0.78 ")
                 << "rg " << x << " " << my << " m " << mx << " " << -y << " l " << u << " " << my
                 << " l " << mx << " " << -v << " l h B ";
        } else {
            path << x << " " << -y << " m " << u << " " << -v << " l S ";
            if (op == "arrow") {
                path << rgb(b.appearance.color, "0.09 0.24 0.36 ") << "rg " << u << " " << -v
                     << " m " << u - 4 << " " << 6 - v << " l " << u + 4 << " " << 6 - v
                     << " l h f ";
            }
        }
    }
    if (!b.image.rgb.empty() && drawing.has_frame) {
        Line backdrop{};
        backdrop.image = b.image;
        backdrop.x = left + int(drawing.frame_l * scale);
        backdrop.y = int(drawing.frame_t * scale);
        backdrop.drawWidth = std::max(1, int((drawing.frame_r - drawing.frame_l) * scale));
        backdrop.drawHeight = std::max(1, int((drawing.frame_b - drawing.frame_t) * scale));
        result.children.insert(result.children.begin(), std::move(backdrop));
    }
    if (!b.image.rgb.empty() && drawing.has_frame) {
        std::ostringstream frame;
        frame.imbue(std::locale::classic());
        // Inset corners use drawing units; the PDF cm matrix below applies scale once.
        frame << rgb(b.appearance.color, "0.09 0.24 0.36 ") << "RG 1.45 w " << drawing.frame_l
              << " " << -drawing.frame_t << " m " << drawing.frame_r << " " << -drawing.frame_t
              << " l " << drawing.frame_r << " " << -drawing.frame_b << " l " << drawing.frame_l
              << " " << -drawing.frame_b << " l " << drawing.frame_l << " " << -drawing.frame_t
              << " l S ";
        path << frame.str();
    }
    Line layer{left, 0, base, "", Face::roman};
    layer.runs.push_back({0, scale, path.str()});
    result.children.insert(result.children.begin() + (b.image.rgb.empty() ? 0 : 1),
                           std::move(layer));
    return result;
}

// Measure numeric return labels with the same shaping as their text.
// The synthetic destination refers to the first visible callout.
void add_return_link(Block& block) {
    if (!block.text.starts_with('[') || block.component.anchor.empty()) {
        return;
    }
    const auto marker = block.text.find_first_not_of("0123456789", 1);
    if (marker > 1 && marker < 12 && block.text.compare(marker, 2, "] ") == 0 &&
        (block.links.empty() || block.links.front().start > int(marker))) {
        block.links.insert(block.links.begin(),
                           LinkSpan{0, int(marker + 1), "@" + block.component.anchor});
    }
}

static double listing_run_width(const Line& line, const Run& run);
static double listing_line_width(const Line& line);

static bool framed_bar_run(const Run& run) {
    return run.scale == 0 && (run.content == "|" || run.content == " |");
}

static void isolate_framed_bar_run(Line& line) {
    if (line.runs.empty()) {
        return;
    }
    auto& last = line.runs.back();
    if (last.scale != 0 || framed_bar_run(last)) {
        return;
    }
    if (last.content.size() >= 2 && last.content.substr(last.content.size() - 2) == " |") {
        const int bar_units = advance(Face::mono, ' ') + advance(Face::mono, '|');
        last.content.resize(last.content.size() - 2);
        if (last.advance > 0) {
            last.advance = std::max(0, last.advance - bar_units);
        }
        Run bar{last.offset + listing_run_width(line, last), 0, " |", int(Face::mono)};
        bar.advance = bar_units;
        line.runs.push_back(std::move(bar));
        return;
    }
    if (last.content.size() >= 1 && last.content.back() == '|') {
        const int pipe_units = advance(Face::mono, '|');
        const bool with_space =
            last.content.size() >= 2 && last.content[last.content.size() - 2] == ' ';
        if (with_space && last.content.size() == 2) {
            Run bar{last.offset, 0, " |", int(Face::mono)};
            bar.advance = advance(Face::mono, ' ') + pipe_units;
            last.content.clear();
            last.advance = 0;
            line.runs.back() = std::move(bar);
            return;
        }
        if (last.content.back() == '|' && last.content.size() > 1) {
            const std::string tail = with_space ? " |" : "|";
            const int bar_units = with_space ? advance(Face::mono, ' ') + pipe_units : pipe_units;
            last.content.resize(last.content.size() - tail.size());
            if (last.advance > 0) {
                last.advance = std::max(0, last.advance - bar_units);
            }
            Run bar{last.offset + listing_run_width(line, last), 0, tail, int(Face::mono)};
            bar.advance = bar_units;
            line.runs.push_back(std::move(bar));
        }
    }
}

static double listing_run_width(const Line& line, const Run& run) {
    if (run.scale != 0) {
        return 0;
    }
    if (run.advance > 0) {
        return run.advance * line.size / 1000.0;
    }
    if (!run.content.empty()) {
        const Face face = run.face ? Face(run.face) : line.face;
        int units = 0;
        for (unsigned char c : run.content) {
            units += face == Face::mono ? 600 : advance(face, static_cast<char>(c));
        }
        return units * line.size / 1000.0;
    }
    return 0;
}

static double listing_line_width(const Line& line) {
    double end = 0;
    for (const auto& run : line.runs) {
        end = std::max(end, run.offset + listing_run_width(line, run));
    }
    if (line.runs.empty()) {
        for (unsigned char c : line.text) {
            end += advance(line.face, static_cast<char>(c)) * line.size / 1000.0;
        }
    }
    return end;
}

constexpr std::string_view kBibParaSep = "\xe2\x80\xa9";

std::vector<Box> wrap_bibliography_entry(Block reference, int width, int base, const Fonts& fonts) {
    auto year = std::ranges::find(reference.links, reference.component.anchor, &LinkSpan::target);
    if (year != reference.links.end()) {
        year->target.insert(0, 1, '@');
    } else {
        add_return_link(reference);
    }
    const auto sep = reference.text.find(kBibParaSep);
    if (sep == std::string::npos) {
        return wrap(reference, width, base, fonts);
    }
    std::vector<Box> rows;
    size_t start = 0;
    bool first = true;
    const int member_inset = base * 2;
    while (start <= reference.text.size()) {
        const auto pos = reference.text.find(kBibParaSep, start);
        const auto end = pos == std::string::npos ? reference.text.size() : pos;
        if (end > start) {
            Block part = reference;
            part.text = reference.text.substr(start, end - start);
            part.links.clear();
            for (const auto& link : reference.links) {
                if (link.end <= int(start) || link.start >= int(end)) {
                    continue;
                }
                part.links.push_back({std::max(0, link.start - int(start)),
                                      std::min(int(end - start), link.end - int(start)),
                                      link.target});
            }
            const bool member = !first;
            if (member) {
                part.appearance.firstIndent = 0;
                part.appearance.hangingIndent = 0;
            }
            auto part_rows =
                wrap(part, member ? std::max(1, width - member_inset) : width, base, fonts);
            if (member) {
                for (auto& row : part_rows) {
                    row.line.x += member_inset;
                }
            }
            if (!rows.empty() && !part_rows.empty()) {
                rows.back().gap = std::max(rows.back().gap, base / 3);
            }
            rows.insert(rows.end(),
                        std::make_move_iterator(part_rows.begin()),
                        std::make_move_iterator(part_rows.end()));
            first = false;
        }
        if (pos == std::string::npos) {
            break;
        }
        start = pos + kBibParaSep.size();
    }
    return rows;
}

std::vector<Box>
make_boxes(const Block& b, int width, int base, int capacity, bool last, const Fonts& fonts) {
    if (b.component.style == NodeStyle::code) {
        int inset = std::min(width / 3, b.appearance.inset);
        const bool framed_line = b.text.size() >= 4 && b.text[0] == '|' && b.text[1] == ' ' &&
                                 b.text[b.text.size() - 1] == '|' &&
                                 b.text[b.text.size() - 2] == ' ';
        const bool frame_rule = b.text.size() >= 2 && b.text.front() == '+' && b.text.back() == '+';
        if (frame_rule) {
            int size = b.appearance.size ? b.appearance.size : std::max(7, base - 2);
            Line line{inset, 0, size, b.text, Face::mono};
            line.color = b.appearance.color;
            return {{line, line_height(b.appearance, size, size + 3, 0), 0, false}};
        }
        if (framed_line) {
            int size = b.appearance.size ? b.appearance.size : std::max(7, base - 2);
            if (framed_listing_unicode(b.text)) {
                auto rows = unicode_wrap(b,
                                         std::max(width - inset, int(b.text.size()) * size * 2),
                                         base,
                                         size,
                                         Face::mono,
                                         false,
                                         false,
                                         fonts);
                for (auto& row : rows) {
                    row.line.x += inset;
                    isolate_framed_bar_run(row.line);
                }
                return rows;
            }
            const Face base_face = Face::mono;
            if (b.appearance.spans.empty()) {
                Line line{inset, 0, size, b.text, base_face};
                line.color = b.appearance.color;
                return {{line, line_height(b.appearance, size, size + 3, 0), 0, false}};
            }
            std::vector<Face> faces(b.text.size(), base_face);
            for (auto span : b.appearance.spans) {
                if (span.start >= 0 && span.end <= int(b.text.size()) && span.face >= 1 &&
                    span.face <= 4) {
                    std::fill(
                        faces.begin() + span.start, faces.begin() + span.end, Face(span.face));
                }
            }
            auto width_of = [&](size_t from, size_t to) {
                int units = 0;
                for (size_t i = from; i < to; ++i) {
                    units += advance(faces[i], b.text[i]) * size;
                }
                return (units + 999) / 1000;
            };
            Line line{inset, 0, size, "", base_face};
            double x = 0;
            for (size_t i = 0; i < b.text.size();) {
                size_t j = i + 1;
                while (j < b.text.size() && faces[j] == faces[i]) {
                    ++j;
                }
                line.runs.push_back({x, 0, b.text.substr(i, j - i), int(faces[i])});
                x += width_of(i, j);
                i = j;
            }
            line.color = b.appearance.color;
            isolate_framed_bar_run(line);
            return {{line, line_height(b.appearance, size, size + 3, 0), 0, false}};
        }
        if (non_ascii(b.text)) {
            int size = b.appearance.size ? b.appearance.size : std::max(7, base - 2);
            auto rows =
                unicode_wrap(b, width - inset, base, size, Face::roman, false, false, fonts);
            for (auto& row : rows) {
                row.line.x += inset;
            }
            return rows;
        }
        int size = b.appearance.size ? b.appearance.size : std::max(7, base - 2);
        const Face base_face = b.appearance.face == 1 ? Face::roman : Face::mono;
        if (b.appearance.spans.empty() && base_face == Face::mono && !b.appearance.letterSpacing) {
            int chars = (width - inset) * 10 / (size * 6);
            if (chars < 1) {
                throw flow::FrameFitError("listing column too narrow");
            }
            std::vector<Box> rows;
            const auto separator = b.text.find("  ", b.text.find_first_not_of(' '));
            const int gutter = separator < 10 ? static_cast<int>(separator) + 2 : 4;
            for (size_t pos = 0; pos < b.text.size();) {
                int hanging = pos ? std::min(gutter, chars / 3) : 0;
                size_t length = std::min(b.text.size() - pos, size_t(chars - hanging));
                if (pos + length < b.text.size() && b.text[pos + length] != ' ') {
                    auto chunk = std::string_view(b.text).substr(pos, length);
                    const auto space = chunk.rfind(' ');
                    const auto start = pos ? 0U : std::min(chunk.size(), size_t(gutter));
                    if (space != chunk.npos && chunk.find_first_not_of(' ', start) < space) {
                        length = space + 1;
                    }
                }
                auto fragment = b.text.substr(pos, length);
                pos += fragment.size();
                rows.push_back(
                    {{inset + hanging * size * 6 / 10, 0, size, std::move(fragment), Face::mono},
                     line_height(b.appearance, size, size + 3, rows.size()),
                     0,
                     false});
                rows.back().line.color = b.appearance.color;
            }
            return rows;
        }
        std::vector<Face> faces(b.text.size(), base_face);
        for (auto span : b.appearance.spans) {
            if (span.start >= 0 && span.end <= int(b.text.size()) && span.face >= 1 &&
                span.face <= 4) {
                std::fill(faces.begin() + span.start, faces.begin() + span.end, Face(span.face));
            }
        }
        auto width_of = [&](size_t from, size_t to) {
            int units = 0;
            for (size_t i = from; i < to; ++i) {
                units += advance(faces[i], b.text[i]) * size;
            }
            return (units + 999) / 1000;
        };
        std::vector<Box> rows;
        const auto separator = b.text.find("  ", b.text.find_first_not_of(' '));
        const int gutter = separator < 10 ? static_cast<int>(separator) + 2 : 4;
        for (size_t pos = 0; pos < b.text.size();) {
            size_t end = pos;
            int hanging = pos ? std::min(gutter, 8) : 0;
            while (end < b.text.size() &&
                   width_of(pos, end + 1) + hanging * size * 6 / 10 <= width - inset) {
                ++end;
            }
            if (end == pos) {
                ++end;
            }
            if (end < b.text.size() && b.text[end] != ' ') {
                auto space = b.text.rfind(' ', end);
                if (space != b.text.npos && space > pos) {
                    end = space + 1;
                }
            }
            auto fragment = b.text.substr(pos, end - pos);
            Line line{inset + hanging * size * 6 / 10, 0, size, fragment, base_face};
            if (!b.appearance.spans.empty() || base_face != Face::mono ||
                b.appearance.letterSpacing) {
                double x = 0;
                size_t i = pos;
                while (i < end) {
                    size_t j = b.appearance.letterSpacing ? i + 1 : i + 1;
                    while (!b.appearance.letterSpacing && j < end && faces[j] == faces[i]) {
                        ++j;
                    }
                    Run run{x, 0, b.text.substr(i, j - i), int(faces[i])};
                    line.runs.push_back(std::move(run));
                    x += width_of(i, j);
                    if (b.appearance.letterSpacing && j < end) {
                        x += b.appearance.letterSpacing / 1000.;
                    }
                    i = j;
                }
                line.text.clear();
            }
            pos = end;
            rows.push_back({std::move(line),
                            line_height(b.appearance, size, size + 3, rows.size()),
                            0,
                            false});
            rows.back().line.color = b.appearance.color;
        }
        return rows;
    }
    if (b.component.style == NodeStyle::drawing) {
        const int left = left_inset(b.appearance, width);
        auto box = drawing_box(b, content_width(b.appearance, width), base, capacity, fonts);
        box.line.x += left;
        for (auto& child : box.children) {
            child.x += left;
        }
        return {box};
    }
    if (b.role == Role::tableRow || b.role == Role::tableHead) {
        const int left = left_inset(b.appearance, width);
        const int inner = content_width(b.appearance, width);
        auto row =
            grid_row(b, inner, b.appearance.size ? b.appearance.size + 1 : base, last, fonts);
        row.line.x += left;
        for (auto& child : row.children) {
            child.x += left;
        }
        return {row};
    }
    if (b.role != Role::figure) {
        int dx = left_inset(b.appearance, width, b.component.indent * base);
        int inner = content_width(b.appearance, width, b.component.indent * base);
        auto rows = [&] {
            const bool bibliography_entry =
                (b.role == Role::reference && b.component.anchor.starts_with("bib:")) ||
                b.text.find(kBibParaSep) != std::string::npos;
            if (bibliography_entry) {
                return wrap_bibliography_entry(b, width - dx, base, fonts);
            }
            return wrap(b, inner, base, fonts);
        }();
        for (auto& row : rows) {
            row.line.x += dx;
            // Draw nesting guides as separate vector fragments. Text keeps its own
            // baseline and reference rectangles, even when a step wraps or moves.
            if (b.component.command.ends_with(".algorithm") && b.component.indent > 1 &&
                (b.component.style == NodeStyle::step ||
                 b.component.style == NodeStyle::emphasis)) {
                auto& text = row.line;
                text.y = text.size + row.rise;
                row.children.push_back(std::move(text));
                Line guides{0, 0, base, "", Face::roman};
                for (int depth = 1; depth < b.component.indent; ++depth) {
                    int x = depth * dx / b.component.indent;
                    std::string path =
                        "0.62 0.71 0.75 RG 0.55 w 0 0 m 0 -" + std::to_string(row.height) + " l S";
                    guides.runs.push_back({double(x), 1, std::move(path)});
                }
                row.children.push_back(std::move(guides));
            }
            if (b.component.style == NodeStyle::heading) {
                row.avoid_after = true;
            }
        }
        if (!rows.empty() && b.component.style == NodeStyle::heading) {
            rows.front().gap = base;
        }
        return rows;
    }
    Box box{{}, 0, base / 2, false};
    Block caption_block = b;
    const int caption_align =
        engine::extra(b.appearance, engine::Extra::caption_align, b.appearance.alignment);
    if (caption_align) {
        caption_block.appearance.alignment = caption_align;
    }
    const int cap_style = engine::extra(b.appearance, engine::Extra::caption_style, 0);
    if (cap_style == 2) {
        const int caption_margin_probe = std::max(
            engine::extra(b.appearance, engine::Extra::caption_margin, 0), b.appearance.inset);
        const int probe_width = std::max(12, width - 2 * caption_margin_probe);
        caption_block.appearance.hangingIndent = std::min(probe_width / 4, base * 4);
    }
    const int cap_font = engine::extra(b.appearance, engine::Extra::caption_font, 0);
    const int caption_base = std::max(6, base - 1);
    if (cap_font == 1) {
        caption_block.appearance.size = std::max(6, caption_base - 2);
    } else if (cap_font == 2) {
        caption_block.appearance.face = int(Face::bold);
    } else if (cap_font == 3) {
        caption_block.appearance.face = int(Face::italic);
    }
    const int caption_margin =
        std::max(engine::extra(b.appearance, engine::Extra::caption_margin, 0), b.appearance.inset);
    const int caption_width = std::max(12, width - 2 * caption_margin);
    auto caption = wrap(caption_block, caption_width, caption_base, fonts);
    const int gap = b.appearance.captionGap < 0 ? base / 2 : b.appearance.captionGap;
    int reserved = gap;
    for (auto& line : caption) {
        reserved += line.height;
    }
    if (reserved >= capacity) {
        throw flow::FrameFitError("figure caption too tall");
    }
    auto& img = b.image;
    const int want_height = engine::extra(b.appearance, engine::Extra::figure_height, 0);
    const int want_total = engine::extra(b.appearance, engine::Extra::figure_total_height, 0);
    const int want_scale = engine::extra(b.appearance, engine::Extra::figure_scale, 0);
    const int want_width = engine::extra(b.appearance, engine::Extra::figure_width, 0);
    const int height_percent = engine::extra(b.appearance, engine::Extra::figure_height_percent, 0);
    const bool sized = want_height > 0 || want_total > 0 || want_scale > 0 || want_width > 0 ||
                       height_percent > 0 || b.component.widthPercent != 100;
    auto scale = std::min((width * b.component.widthPercent / 100.) / img.width,
                          double(capacity - reserved) / img.height);
    constexpr double k_pixel_to_point = 72.0 / 96.0;
    const double natural_w = img.width * k_pixel_to_point;
    const double natural_h = img.height * k_pixel_to_point;
    const bool scale_only = want_scale > 0 && b.component.widthPercent == 100 && want_width <= 0 &&
                            want_height <= 0 && want_total <= 0 && height_percent <= 0;
    if (scale_only) {
        // graphicx scale is relative to the natural size (96 dpi pixels → pt), not column width.
        const double factor = want_scale / 100.0;
        scale = factor * k_pixel_to_point;
        scale = std::min(scale, double(width) / img.width);
        scale = std::min(scale, double(capacity - reserved) / img.height);
    } else if (want_scale > 0) {
        scale = std::min(scale, (want_scale / 100.0));
    }
    if (want_width > 0) {
        scale = std::min(scale, double(want_width) / img.width);
    }
    if (want_height > 0) {
        scale = std::min(scale, double(want_height) / img.height);
    }
    if (height_percent > 0) {
        scale = std::min(scale, double(img.height) * height_percent / 100.0 / img.height);
        if (!sized || b.component.widthPercent == 100) {
            scale = height_percent / 100.0;
        }
        scale = std::min(scale, double(width) / img.width);
        scale = std::min(scale, double(capacity - reserved) / img.height);
    }
    if (want_total > 0) {
        scale = std::min(scale, double(want_total) / img.height);
    }
    (void)sized;
    Line item{0, 0, base, ""};
    item.image = img;
    const int frame_w = img.refWidth > 0 ? img.refWidth : img.width;
    const int frame_h = img.refHeight > 0 ? img.refHeight : img.height;
    if (scale_only) {
        const double factor = want_scale / 100.0;
        item.drawWidth = std::max(1, int(std::lround(frame_w * factor)));
        item.drawHeight = std::max(1, int(std::lround(frame_h * factor)));
        item.imageDrawWidth = std::max(1, int(std::lround(img.width * factor)));
        item.imageDrawHeight = std::max(1, int(std::lround(img.height * factor)));
    } else {
        item.drawWidth = std::max(1, int(frame_w * scale));
        item.drawHeight = std::max(1, int(frame_h * scale));
        item.imageDrawWidth = std::max(1, int(img.width * scale));
        item.imageDrawHeight = std::max(1, int(img.height * scale));
    }
    if (frame_w > 0 && frame_h > 0) {
        item.imageShiftX = int(std::lround(img.pivotX * double(item.drawWidth) / frame_w));
        item.imageShiftY = int(std::lround(img.pivotY * double(item.drawHeight) / frame_h));
    }
    const int origin_align = engine::extra(b.appearance, engine::Extra::figure_origin_align, 2);
    if (origin_align == 1) {
        item.x = caption_margin;
    } else if (origin_align == 3) {
        item.x = std::max(0, width - caption_margin - item.drawWidth);
    } else {
        item.x = (width - item.drawWidth) / 2;
    }
    const int image_height = item.drawHeight + gap;
    box.height = b.component.captionTop ? 0 : image_height;
    if (cap_style == 1 && !caption.empty()) {
        Box ruled{};
        ruled.height = 2;
        Line rule{0, 0, 1, "", Face::roman};
        const std::string path = "0 0 0 RG 0.6 w 0 0 m " + std::to_string(caption_width) + " 0 l S";
        rule.runs.push_back({0., 1., path});
        ruled.children.push_back(std::move(rule));
        ruled.place(box.children, caption_margin, box.height);
        box.height += ruled.height;
    }
    for (auto& line : caption) {
        line.place(box.children, caption_margin, box.height);
        box.height += line.height;
    }
    if (b.component.captionTop) {
        item.y = box.height + gap;
        box.height += image_height;
        box.children.push_back(std::move(item));
    } else {
        box.children.insert(box.children.begin(), std::move(item));
    }
    std::vector<Box> out;
    out.push_back(std::move(box));
    return out;
}

bool ink_line(const Line& line) {
    if (line.drawWidth) {
        return false;
    }
    if (!line.text.empty()) {
        return true;
    }
    return std::ranges::any_of(line.runs, [](const Run& run) { return run.scale == 0; });
}

void underline_line(Line& line) {
    if (!ink_line(line)) {
        return;
    }
    if (line.runs.empty() && !line.text.empty()) {
        line.runs.push_back({0, 0, line.text, int(line.face)});
        line.text.clear();
    }
    double ink = 0;
    for (const auto& run : line.runs) {
        if (run.scale == 0) {
            ink = std::max(ink, run.offset + double(run.content.size()) * line.size * 0.5);
        } else if (run.mathWidth > 0) {
            ink = std::max(ink, run.offset + run.mathWidth);
        }
    }
    const auto x2 = std::to_string(std::max(1, int(ink * 100)));
    line.runs.push_back({0, .01, "0 -80 m " + x2 + " -80 l " + x2 + " -40 l 0 -40 l h f"});
}

void decorate_box(Box& row, const Appearance& style, int width, int extra) {
    if (style.color != -1) {
        row.line.color = style.color;
        for (auto& child : row.children) {
            if (ink_line(child) && child.color < 0) {
                child.color = style.color;
            }
        }
    }
    const int left = left_inset(style, width, extra);
    const int right = right_inset(style, width);
    const int band = std::max(1, width - left - right);
    auto fill_line = [&](int height, int baseline, int text_size) {
        Line fill{left, baseline, std::max(1, text_size), "", Face::roman};
        fill.color = style.background;
        const auto w = std::to_string(band * 100);
        const auto ascent = std::to_string(std::max(1, text_size) * 100);
        const auto down = std::to_string(std::max(0, height - std::max(1, text_size)) * 100);
        fill.runs.push_back({0,
                             .01,
                             "0 -" + down + " m " + w + " -" + down + " l " + w + " " + ascent +
                                 " l 0 " + ascent + " l h f"});
        return fill;
    };
    if (row.children.empty()) {
        if (style.decoration == 1) {
            underline_line(row.line);
        }
        if (style.background >= 0 || style.borderWidth > 0) {
            const int baseline = row.line.size + row.rise;
            if (style.background >= 0) {
                row.children.push_back(fill_line(row.height, baseline, row.line.size));
            }
            row.line.y = baseline;
            row.children.push_back(row.line);
            row.line = {};
        }
    } else {
        if (style.background >= 0) {
            const int baseline =
                row.children.front().y ? row.children.front().y : row.children.front().size;
            row.children.insert(row.children.begin(),
                                fill_line(row.height, baseline, row.children.front().size));
        }
        if (style.decoration == 1) {
            for (auto& child : row.children) {
                underline_line(child);
            }
        }
    }
    if (style.borderWidth > 0 && !row.children.empty()) {
        const int baseline =
            row.children.front().y ? row.children.front().y : row.children.front().size;
        Line border{std::max(0, left - style.borderWidth),
                    baseline,
                    std::max(1, row.children.front().size),
                    "",
                    Face::roman};
        border.color =
            style.borderColor >= 0 ? style.borderColor : (style.color >= 0 ? style.color : 0);
        const auto w = std::to_string((band + 2 * style.borderWidth) * 100);
        const auto h = std::to_string(std::max(1, row.height) * 100);
        const auto t = std::to_string(style.borderWidth * 100);
        border.runs.push_back(
            {0, .01, "0 0 m " + w + " 0 l " + w + " " + t + " l 0 " + t + " l h f"});
        border.runs.push_back(
            {0,
             .01,
             "0 " + h + " m " + w + " " + h + " l " + w + " " +
                 std::to_string(std::max(1, row.height) * 100 + style.borderWidth * 100) + " l 0 " +
                 std::to_string(std::max(1, row.height) * 100 + style.borderWidth * 100) +
                 " l h f"});
        row.children.insert(row.children.begin(), std::move(border));
    }
}

void apply_block_spacing(std::vector<Box>& rows, const Appearance& style) {
    if (rows.empty()) {
        return;
    }
    const int pad_top = padding_or_zero(style.paddingTop);
    const int pad_bottom = padding_or_zero(style.paddingBottom);
    if (style.marginTop >= 0) {
        rows.front().gap = style.marginTop + pad_top;
    } else {
        rows.front().gap += pad_top;
    }
    rows.back().after = std::max(0, style.marginBottom) + pad_bottom;
}

void shift_box(Box& row, int left) {
    if (!left) {
        return;
    }
    row.line.x += left;
    for (auto& child : row.children) {
        child.x += left;
    }
}

std::vector<Box>
block_boxes(const Block& b, int width, int base, int capacity, bool last, const Fonts& fonts) {
    auto rows = make_boxes(b, width, base, capacity, last, fonts);
    apply_block_spacing(rows, b.appearance);
    for (auto& row : rows) {
        if (row.line.color < 0) {
            row.line.color = b.appearance.color;
        }
        for (auto& child : row.children) {
            if (child.color < 0) {
                child.color = b.appearance.color;
            }
        }
        const int fill = b.appearance.background;
        const int mask = engine::extra(b.appearance, engine::Extra::mask, -1);
        // A mask drops the fill when the colours match. A different mask colour
        // replaces the band so the original fill is no longer painted.
        const int painted = mask >= 0 && fill >= 0 && fill != mask ? mask : fill;
        if (painted >= 0 && fill != mask && row.height > 0) {
            Line box{0, 0, b.appearance.size ? b.appearance.size : 10, "", Face::roman};
            box.color = painted;
            std::ostringstream paint;
            paint.imbue(std::locale::classic());
            paint << std::fixed << std::setprecision(3) << ((painted >> 16) & 255) / 255.0 << ' '
                  << ((painted >> 8) & 255) / 255.0 << ' ' << (painted & 255) / 255.0 << " rg 0 "
                  << -row.height << ' ' << width << ' ' << row.height << " re f";
            box.runs.push_back({0, 1, paint.str()});
            const int opacity = engine::extra(b.appearance, engine::Extra::opacity, 100);
            const int blend = engine::extra(b.appearance, engine::Extra::blend, 0);
            if (opacity < 100 || blend == 1) {
                box.anchor = "blend";
                box.size = std::clamp(opacity, 0, 100);
                box.numberedBodyLine = blend == 1;
            }
            if (row.children.empty()) {
                Line text = row.line;
                text.y = text.size + row.rise;
                row.children.push_back(std::move(text));
            }
            row.children.insert(row.children.begin(), std::move(box));
        }
        decorate_box(row, b.appearance, width, b.component.indent * base);
        if (b.component.anchor == "marginpar") {
            row.line.anchor = "marginpar";
            for (auto& child : row.children) {
                child.anchor = "marginpar";
            }
        }
    }
    return rows;
}

// Align every relation on the same axis, reserving a right-hand number lane.
// Split only the right side and attach the number to its last fragment.
void aligned_boxes(flow::VBox& body,
                   const std::vector<Block>& blocks,
                   size_t begin,
                   size_t end,
                   int width,
                   int base) {
    const auto& head = blocks[begin].appearance;
    const int track = width;
    const int left = left_inset(head, track);
    width = content_width(head, track);
    int size = head.size ? head.size : base;
    int lhs = 0;
    int rhs = 0;
    int labels = 0;
    for (auto i = begin; i < end; ++i) {
        const auto& f = blocks[i].formulas;
        if (f.size() == 2) {
            lhs = std::max(lhs, f.front().width);
        }
        rhs = std::max(rhs, f.back().width);
        if (f.back().number) {
            labels = std::max(labels, int(std::to_string(f.back().number).size()));
        }
    }
    const int label_width = (size * (labels * 500 + 666) + 999) / 1000;
    const int room = labels ? width - label_width - size : width;
    if (room < 2 * size) {
        throw flow::FrameFitError("equation column too narrow");
    }
    const double gap = size * .32;
    const double left_scale = std::min(size / 1000., room * .43 / lhs);
    const double left_width = lhs * left_scale;
    const int margin = std::max(0, int((room - left_width - gap - rhs * size / 1000.) / 2));
    const double axis = margin + left_width + gap;
    const int available = int(room - axis);
    for (auto i = begin; i < end; ++i) {
        const auto& block = blocks[i];
        const auto& b = block.formulas.back();
        const bool continues = i + 1 < end && blocks[i + 1].formulas.size() == 1;
        auto cuts = flow::split(b, available, size);
        for (size_t j = 1; j < cuts.size(); ++j) {
            auto prev = cuts[j - 1];
            auto next = cuts[j];
            const double scale = std::min(size / 1000., double(available) / (next.x - prev.x));
            Line line{0, 0, size, "", Face::roman};
            line.color = block.appearance.color;
            double up = std::max(double(size), scale * b.ascent);
            double down = std::max(size * .25, scale * b.descent);
            if (j == 1) {
                line.anchor = block.component.anchor;
            }
            if (j == 1 && block.formulas.size() == 2) {
                const auto& a = block.formulas.front();
                line.runs.push_back({axis - gap - left_scale * a.width, left_scale, a.paths});
                line.runs.back().mathSource = a.tex;
                line.runs.back().mathWidth = left_scale * a.width;
                up = std::max(up, left_scale * a.ascent);
                down = std::max(down, left_scale * a.descent);
            }
            line.runs.push_back({axis - prev.x * scale,
                                 scale,
                                 b.paths.substr(prev.offset, next.offset - prev.offset)});
            if (j == 1) {
                line.runs.back().mathSource = b.tex;
                line.runs.back().mathWidth = scale * (next.x - prev.x);
            }
            const bool last = j + 1 == cuts.size();
            if (last && b.number) {
                auto num = std::to_string(b.number);
                double w = size * (static_cast<double>(num.size()) * .5 + .666);
                line.runs.push_back({width - w, 0, "(" + num + ")"});
            }
            int rise = int(std::ceil(up)) + size / 4;
            Box row{std::move(line),
                    rise + int(std::ceil(down)) + size / 4,
                    j == 1 ? size / 3 : 0,
                    !last || continues,
                    rise - size};
            shift_box(row, left);
            decorate_box(row, block.appearance, track);
            if (i == begin && j == 1) {
                const int pad_top = padding_or_zero(block.appearance.paddingTop);
                if (block.appearance.marginTop >= 0) {
                    row.gap = block.appearance.marginTop + pad_top;
                } else {
                    row.gap += pad_top;
                }
            }
            body.append(std::move(row));
        }
    }
}

const Block& resolve_style(const Block& source, Target target, Block& scratch) {
    if (source.appearance.rules.empty() && source.appearance.weight < 0 &&
        source.appearance.slant < 0) {
        return source;
    }
    scratch = source;
    scratch.appearance = source.appearance.resolved(target);
    return scratch;
}

// One row of panels is indivisible. At smaller widths reflow into more rows.
std::vector<Box> panel_rows(const Document& doc,
                            size_t start,
                            int width,
                            int base,
                            int capacity,
                            Target target,
                            const Block& first,
                            int caption_height) {
    const int count = doc.blocks.at(start).component.panelCount;
    int columns = std::min(count, std::max(1, (width + base) / (15 * base)));
    const auto& style = first.appearance;
    if (style.panelColumns) {
        columns = std::min(count, style.panelColumns);
    } else if (count == 4 && columns == 3) {
        columns = 2;
    }
    std::vector<Box> rows;
    for (int i = 0; i < count; i += columns) {
        const int n = std::min(count - i, columns);
        const int pitch = (width + base) / columns;
        if (pitch <= base) {
            throw flow::FrameFitError("panel columns too narrow");
        }

        // Divide only the available content width. Keep the original gutters
        // and the centered footprint of a partially occupied final row.
        int total = 0;
        std::vector<int> edges{0};
        for (int col = 0; col < n; ++col) {
            const int weight =
                i + col == 0
                    ? style.panelWeight
                    : doc.blocks.at(start + i + col).appearance.resolved(target).panelWeight;
            if (weight < 1 || weight > 100) {
                throw std::runtime_error("invalid panel weight");
            }
            total += weight;
            edges.push_back(total);
        }
        for (auto& edge : edges) {
            edge = edge * (pitch - base) * n / total;
        }

        struct Cell {
            Box box;
            int caption_y;
        };

        std::vector<Cell> cells;
        cells.reserve(n);
        int baseline = 0;
        int below = 0;
        const int row_capacity = i == 0 ? capacity - caption_height : capacity;
        Box row{{}, 0, base / 2, false};
        for (int col = 0; col < n; ++col) {
            Block scratch{};
            const auto& panel =
                i + col == 0 ? first
                             : resolve_style(doc.blocks.at(start + i + col), target, scratch);
            const int cell_width = edges[col + 1] - edges[col];
            if (cell_width < 1) {
                throw flow::FrameFitError("panel weight leaves no room for image");
            }
            auto items = block_boxes(panel, cell_width, base, capacity, true, doc.fonts);
            // Only reduce the image when a full-height first row would
            // strand its heading. Preserve the subcaption and aspect ratio.
            const auto& full = items.front();
            const auto& image =
                panel.component.captionTop ? full.children.back() : full.children.front();
            if (full.height > row_capacity && full.height - image.drawHeight < row_capacity) {
                items = block_boxes(panel, cell_width, base, row_capacity, true, doc.fonts);
            }
            auto& box = items.front();
            box.children.front().anchor = panel.component.anchor;
            row.height = std::max(row.height, box.height);
            // The first text line defines the caption baseline on either side.
            int y = 0;
            if (style.panelAlign == 3 && box.children.size() >= 2) {
                y = box.children[panel.component.captionTop ? 0 : 1].y;
                baseline = std::max(baseline, y);
            }
            if (style.panelAlign == 3) {
                below = std::max(below, box.height - y);
            }
            cells.push_back({std::move(box), y});
        }
        // Never force a row taller than the available column.
        const bool align_captions = style.panelAlign == 3 && baseline + below <= row_capacity;
        if (align_captions) {
            row.height = baseline + below;
        }
        for (int col = 0; col < n; ++col) {
            auto& [box, caption_y] = cells[col];
            int offset = 0;
            if (align_captions) {
                offset = baseline - caption_y;
            } else if (style.panelAlign == 1 || style.panelAlign == 2) {
                offset = (row.height - box.height) / (style.panelAlign == 1 ? 2 : 1);
            }
            for (auto& child : box.children) {
                child.y += offset;
                child.x += edges[col] + col * base + (columns - n) * pitch / 2;
                row.children.push_back(std::move(child));
            }
        }
        rows.push_back(std::move(row));
    }
    return rows;
}

static bool framed_listing_line(const Line& line) {
    if (line.drawWidth) {
        return false;
    }
    auto starts_bar = [](std::string_view text) {
        return text.size() >= 2 && text[0] == '|' && text[1] == ' ';
    };
    if (starts_bar(line.text)) {
        return true;
    }
    return !line.runs.empty() && starts_bar(line.runs.front().content);
}

static double framed_bar_right(const Line& line) {
    if (line.runs.empty() || !framed_bar_run(line.runs.back())) {
        return listing_line_width(line);
    }
    const auto& bar = line.runs.back();
    return bar.offset + listing_run_width(line, bar);
}

static void pad_framed_listing_line(Line& line, double target_right) {
    if (line.runs.empty() || !framed_bar_run(line.runs.back())) {
        return;
    }
    auto& bar = line.runs.back();
    bar.offset += target_right - (bar.offset + listing_run_width(line, bar));
}

void align_framed_listing_lines(Layout& layout) {
    for (auto& page : layout.pages) {
        size_t i = 0;
        while (i < page.size()) {
            if (!framed_listing_line(page[i])) {
                ++i;
                continue;
            }
            const size_t start = i;
            while (i < page.size() && framed_listing_line(page[i])) {
                ++i;
            }
            for (size_t j = start; j < i; ++j) {
                isolate_framed_bar_run(page[j]);
            }
            double target = 0;
            for (size_t j = start; j < i; ++j) {
                target = std::max(target, framed_bar_right(page[j]));
            }
            for (size_t j = start; j < i; ++j) {
                pad_framed_listing_line(page[j], target);
            }
        }
    }
}

} // namespace typiset::flow
