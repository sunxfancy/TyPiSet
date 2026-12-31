#include <typiset/error.hpp>
#include "document_limits.hpp"
#include "image_syntax.hpp"
#include "pipe_row.hpp"
#include "compiler_internal.hpp"
#include "style_properties.hpp"
#include "localization.hpp"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace typiset {
namespace {
// Parse fixed-arity records without locale-dependent number extraction.
// A token must be consumed in full, including the last field.
template <typename... Fields>
void integers(std::string_view input, const char* expected, Fields&... fields) {
    auto skip = [&] {
        while (input.starts_with(' ') || input.starts_with('\t')) {
            input.remove_prefix(1);
        }
    };
    auto next = [&](int& field) {
        skip();
        const auto stop = input.find_first_of(" \t");
        const auto token = input.substr(0, stop);
        if (token.empty()) {
            throw Error(ErrorCode::source, expected);
        }
        const auto* end = token.data() + token.size();
        const auto result = std::from_chars(token.data(), end, field);
        if (result.ec != std::errc{} || result.ptr != end) {
            throw Error(ErrorCode::source, expected);
        }
        input.remove_prefix(token.size());
    };
    (next(fields), ...);
    skip();
    if (!input.empty()) {
        throw Error(ErrorCode::source, expected);
    }
}

std::string_view trim(std::string_view text) {
    const auto first = text.find_first_not_of(" \t");
    if (first == text.npos) {
        return {};
    }
    return text.substr(first, text.find_last_not_of(" \t") - first + 1);
}

struct SourceLines {
    const DocumentIR& ir;
    size_t number = 0;

    bool next(std::string& line) {
        if (number == ir.flow.size()) {
            return false;
        }
        const auto& entry = ir.flow[number++];
        line = entry.prefix;
        line += entry.content(ir.nodes);
        return true;
    }
};

std::string read_separator(SourceLines& lines, size_t columns) {
    std::string alignment;
    std::string raw;
    if (!lines.next(raw)) {
        throw Error(ErrorCode::source, "missing table separator");
    }
    auto row = trim(raw);
    if (!row.starts_with('|')) {
        throw Error(ErrorCode::source, "expected |---|---| table separator");
    }
    row.remove_prefix(1);
    for (size_t cell = 0; cell < columns; ++cell) {
        const auto end = row.find('|');
        auto rule = trim(row.substr(0, end));
        const bool left = rule.starts_with(':');
        if (left) {
            rule.remove_prefix(1);
        }
        const bool right = rule.ends_with(':');
        if (right) {
            rule.remove_suffix(1);
        }
        alignment += right ? (left ? 'c' : 'r') : (left ? 'l' : 'd');
        if (end == row.npos || rule.size() < 3 || rule.find_first_not_of('-') != rule.npos) {
            throw Error(ErrorCode::source,
                        "invalid table separator in cell " + std::to_string(cell + 1));
        }
        row.remove_prefix(end + 1);
    }
    if (!row.empty()) {
        throw Error(ErrorCode::source, "too many separator cells");
    }
    return alignment.find_first_not_of('d') == alignment.npos ? std::string{} : alignment;
}

void parse_image(Block& b, const std::filesystem::path& root, size_t& remaining, int& figure) {
    auto& meta = b.component;
    std::istringstream fields(b.text);
    std::string path;
    std::string options;
    std::string caption;
    if (!std::getline(fields, path, '\t') || !std::getline(fields, options, '\t') ||
        !std::getline(fields, caption)) {
        throw Error(ErrorCode::source, "missing image parameters");
    }
    int x;
    int y;
    int w;
    int h;
    int top;
    int rotation;
    integers(options,
             "invalid image parameters",
             meta.width_percent,
             top,
             meta.panel_index,
             meta.panel_count,
             x,
             y,
             w,
             h,
             rotation);
    if (rotation < -270 || rotation > 270 || rotation % 90 != 0) {
        throw Error(ErrorCode::source, "invalid image rotation");
    }
    if (top != 0 && top != 1) {
        throw Error(ErrorCode::source, "invalid caption position");
    }
    meta.caption_top = top;
    if (auto hash = path.find('#'); hash != std::string::npos) {
        std::string_view fragment = std::string_view(path).substr(hash + 1);
        auto take = [&](std::string_view key) {
            std::string_view rest = fragment;
            while (!rest.empty()) {
                auto sep = rest.find(';');
                auto item = rest.substr(0, sep);
                rest = sep == rest.npos ? std::string_view{} : rest.substr(sep + 1);
                if (item.starts_with(key) && item.size() > key.size() && item[key.size()] == '=') {
                    return item.substr(key.size() + 1);
                }
            }
            return std::string_view{};
        };
        auto points = [](std::string_view value) {
            if (value.ends_with('%')) {
                return 0;
            }
            double n = 0;
            auto text = std::string(value);
            if (text.ends_with("pt") || text.ends_with("bp")) {
                text.resize(text.size() - 2);
            } else if (text.ends_with("mm")) {
                n = std::strtod(text.c_str(), nullptr) * 72.0 / 25.4;
                return std::max(1, int(std::lround(n)));
            } else if (text.ends_with("cm")) {
                n = std::strtod(text.c_str(), nullptr) * 72.0 / 2.54;
                return std::max(1, int(std::lround(n)));
            } else if (text.ends_with("in")) {
                n = std::strtod(text.c_str(), nullptr) * 72.0;
                return std::max(1, int(std::lround(n)));
            }
            n = std::strtod(text.c_str(), nullptr);
            return n > 0 ? std::max(1, int(std::lround(n))) : 0;
        };
        if (auto height = take("height"); !height.empty()) {
            if (height.ends_with('%')) {
                engine::set_extra(b.appearance,
                                  engine::Extra::figure_height_percent,
                                  std::max(1, std::atoi(std::string(height).c_str())));
            } else if (int pt = points(height)) {
                engine::set_extra(b.appearance, engine::Extra::figure_height, pt);
            }
        }
        if (auto total = take("totalheight"); !total.empty()) {
            if (int pt = points(total)) {
                engine::set_extra(b.appearance, engine::Extra::figure_total_height, pt);
            }
        }
        if (auto scale = take("scale"); !scale.empty()) {
            const int pct = std::max(
                1, int(std::lround(std::strtod(std::string(scale).c_str(), nullptr) * 100)));
            engine::set_extra(b.appearance, engine::Extra::figure_scale, std::min(400, pct));
        }
        if (auto widthpt = take("widthpt"); !widthpt.empty()) {
            if (widthpt.ends_with('%')) {
                meta.width_percent = std::max(1, std::atoi(std::string(widthpt).c_str()));
            } else if (int pt = points(widthpt)) {
                engine::set_extra(b.appearance, engine::Extra::figure_width, pt);
            }
        }
        if (auto align = take("capalign"); !align.empty()) {
            const int value = align == "left"     ? 1
                              : align == "center" ? 2
                              : align == "right"  ? 3
                                                  : 4;
            engine::set_extra(b.appearance, engine::Extra::caption_align, value);
        }
        if (auto style = take("capstyle"); !style.empty()) {
            const int value = style == "ruled" ? 1 : style == "hang" ? 2 : style == "plain" ? 3 : 0;
            if (value) {
                engine::set_extra(b.appearance, engine::Extra::caption_style, value);
            }
        }
        if (auto font = take("capfont"); !font.empty()) {
            const int value = font == "small" || font == "footnotesize" ? 1
                              : font == "bf" || font == "bold"          ? 2
                              : font == "it" || font == "italic"        ? 3
                                                                        : 0;
            if (value) {
                engine::set_extra(b.appearance, engine::Extra::caption_font, value);
            }
        }
        // graphicx origin= is a rotation pivot only; horizontal placement uses capalign=.
        (void)take("origin");
        if (auto margin = take("capmargin"); !margin.empty()) {
            engine::set_extra(b.appearance,
                              engine::Extra::caption_margin,
                              std::max(0, std::atoi(std::string(margin).c_str())));
        }
    }
    b.image = read_figure(root, path, remaining);
    auto& src = b.image;
    if (!x && !y && !w && !h) {
        w = src.width;
        h = src.height;
    }
    if (x < 0 || y < 0 || w < 1 || h < 1 || x > src.width - w || y > src.height - h) {
        throw Error(ErrorCode::source, "crop exceeds source dimensions: " + path);
    }
    if (rotation || w != src.width || h != src.height) {
        // Crop in source coordinates. Write straight into the final RGB buffer.
        const int turn = (rotation + 360) % 360;
        const bool transpose = turn == 90 || turn == 270;
        Raster result{transpose ? h : w, transpose ? w : h, {}};
        result.rgb.resize(3ULL * w * h);
        for (int row = 0; row < h; ++row) {
            const auto* input = src.rgb.data() + 3ULL * ((y + row) * src.width + x);
            if (!turn) {
                std::copy_n(input, 3ULL * w, result.rgb.data() + 3ULL * row * w);
                continue;
            }
            for (int col = 0; col < w; ++col) {
                const int dx = turn == 90 ? h - 1 - row : turn == 180 ? w - 1 - col : row;
                const int dy = turn == 90 ? col : turn == 180 ? h - 1 - row : w - 1 - col;
                std::copy_n(
                    input + 3 * col, 3, result.rgb.data() + 3ULL * (dy * result.width + dx));
            }
        }
        remaining += src.rgb.size() - result.rgb.size();
        src = std::move(result);
    }
    b.text = std::move(caption);
    b.role = Role::figure;
    if (meta.panel_index <= 1) {
        ++figure;
    }
}

Block parse_component(const std::string& line,
                      const Appearance& look,
                      const std::filesystem::path& root,
                      size_t& remaining,
                      int& figure) {
    std::istringstream record(line.substr(1));
    std::string type;
    std::string indent;
    Block b{};
    b.appearance = look;
    auto& meta = b.component;
    if (!std::getline(record, type, '\t') || !std::getline(record, meta.command, '\t') ||
        !std::getline(record, meta.anchor, '\t') || !std::getline(record, indent, '\t') ||
        !std::getline(record, b.text) || indent.size() != 1 || indent.front() < '0' ||
        indent.front() > '9') {
        throw Error(ErrorCode::source, "invalid component record");
    }
    meta.indent = indent.front() - '0';
    if (type == "heading") {
        meta.style = NodeStyle::heading;
    } else if (type == "emphasis") {
        meta.style = NodeStyle::emphasis;
    } else if (type == "step") {
        meta.style = NodeStyle::step;
    } else if (type == "equation") {
        meta.style = NodeStyle::equation;
    } else if (type == "aligned") {
        meta.style = NodeStyle::aligned;
    } else if (type == "code") {
        meta.style = NodeStyle::code;
    } else if (type == "drawing") {
        meta.style = NodeStyle::drawing;
        const auto pipe = b.text.find('|');
        const auto tab = b.text.find('\t');
        if (tab != std::string::npos && (pipe == std::string::npos || tab < pipe)) {
            std::istringstream extra(b.text);
            std::string path;
            std::string crop;
            std::string inset;
            std::string body;
            std::getline(extra, path, '\t');
            std::getline(extra, crop, '\t');
            std::getline(extra, inset, '\t');
            std::getline(extra, body);
            if (path.empty() || body.empty()) {
                throw Error(ErrorCode::source, "invalid plot graphic drawing");
            }
            std::string figure = path;
            if (!crop.empty() && crop != "0,0,0,0") {
                figure += "#crop=" + crop;
            }
            b.image = read_figure(root, figure, remaining);
            b.text = body;
        }
    } else if (type == "thead" || type == "tr") {
        const auto sep = b.text.find('\t');
        if (sep == b.text.npos) {
            throw Error(ErrorCode::source, "missing table metadata");
        }
        meta.grid = b.text.substr(0, sep);
        b.text.erase(0, sep + 1);
        b.role = type == "thead" && meta.grid != "labels" ? Role::table_head : Role::table_row;
    } else if (type == "image") {
        parse_image(b, root, remaining, figure);
    } else if (type != "text") {
        throw Error(ErrorCode::source, "unsupported component node");
    }
    return b;
}

enum class Kind {
    blank,
    article,
    page,
    component,
    image,
    table,
    display,
    field,
    heading,
    paragraph
};

struct Token {
    Kind kind;
    size_t offset = 0;
};

// The first matching production owns the complete line. Table separators and
// formula continuations are consumed by their production, never as directives.
Token classify(std::string_view line, bool article, bool in_table) {
    if (line.starts_with('\x1e')) {
        return {Kind::component};
    }
    if (trim(line).empty()) {
        return {Kind::blank};
    }
    if (line == "@article" || line.starts_with("@article ")) {
        return {Kind::article};
    }
    if (line.starts_with("@page ")) {
        return {Kind::page};
    }
    if (line.starts_with("![")) {
        const auto split = image_separator(line);
        if (split == line.npos) {
            throw Error(ErrorCode::source, "expected ![caption](path)");
        }
        return {Kind::image, split};
    }
    if (line.starts_with('|') && line.ends_with('|')) {
        const auto pipes = pipe_count(line, true);
        if (pipes >= 3 || in_table) {
            return {Kind::table, static_cast<size_t>(pipes - 1)};
        }
    }
    if (line.starts_with("$$") || line.starts_with("\\[")) {
        return {Kind::display};
    }
    if (article && line.starts_with('@')) {
        return {Kind::field};
    }
    const auto level = line.find_first_not_of('#');
    if (level >= 1 && level <= 6 && level < line.size() &&
        (line[level] == ' ' || line[level] == '\t')) {
        return {Kind::heading, level};
    }
    return {Kind::paragraph};
}

std::string read_display(SourceLines& lines, std::string math) {
    const std::string_view end = math.starts_with("$$") ? "$$" : "\\]";
    const auto opening = lines.number;
    std::string next;
    while (math.size() <= 2 || !math.ends_with(end)) {
        if (!lines.next(next)) {
            throw Error(ErrorCode::source,
                        "unclosed display formula starting on line " + std::to_string(opening));
        }
        auto content = trim(next);
        if (math.size() + content.size() + 1 > 8196) {
            throw Error(ErrorCode::source, "display formula too long");
        }
        math += ' ';
        math += content;
    }
    if (math.size() > 8196) {
        throw Error(ErrorCode::source, "display formula too long");
    }
    return math;
}

Profile parse_page(std::string_view line) {
    Profile page{};
    integers(line.substr(6),
             "expected @page width height margin columns size",
             page.target.width,
             page.target.height,
             page.margin,
             page.columns,
             page.size);
    return page;
}

std::string node_attr(const XmlNode& node, std::string_view name) {
    for (const auto& [key, value] : node.attributes) {
        if (key == name) {
            return value;
        }
    }
    return {};
}

int page_points(std::string_view token) {
    if (token.empty()) {
        return -1;
    }
    int value = 0;
    const auto* end = token.data() + token.size();
    if (token.ends_with("pt")) {
        token.remove_suffix(2);
        end = token.data() + token.size();
    }
    if (std::from_chars(token.data(), end, value).ec != std::errc{} || value < 0 || value > 10000) {
        throw Error(ErrorCode::source, "invalid geometry length");
    }
    return value;
}

void rewrite_caption(std::string& text, int locale) {
    if (locale <= 1) {
        return;
    }
    const auto replace_prefix = [&](std::string_view from, std::string_view to) {
        if (text.starts_with(from)) {
            text.replace(0, from.size(), to);
        }
    };
    replace_prefix("Figure ", std::string(engine::caption_word(locale, "figure")) + " ");
    replace_prefix("Table ", std::string(engine::caption_word(locale, "table")) + " ");
    replace_prefix("Abstract.  ", engine::caption_word(locale, "abstract"));
    replace_prefix("Keywords: ", engine::caption_word(locale, "keywords"));
    replace_prefix("References", engine::caption_word(locale, "references"));
    replace_prefix("Appendix ", std::string(engine::caption_word(locale, "appendix")) + " ");
    replace_prefix("Theorem ", std::string(engine::caption_word(locale, "theorem")) + " ");
    replace_prefix("Lemma ", locale == 5 ? "Lemma " : locale == 6 ? "Lemme " : "Lemma ");
    if (locale == 3) {
        replace_prefix("图 ", "图 ");
    }
}

std::string localize_date_tag(std::string_view text, int locale) {
    int year = 0;
    int month = 0;
    int day = 0;
    const auto body = trim(text);
    if (body.size() >= 10 && body[4] == '-' && body[7] == '-') {
        year = std::stoi(std::string(body.substr(0, 4)));
        month = std::stoi(std::string(body.substr(5, 2)));
        day = std::stoi(std::string(body.substr(8, 2)));
        auto formatted = engine::format_date(locale, year, month, day);
        if (!formatted.empty()) {
            return formatted;
        }
    }
    return std::string(body);
}

// Environments have no row of their own. Preserve the parent's conditional
// keep separately so a child's own break policy can still apply when it ends.
void apply_environment_breaks(Block& block, const DocumentIR& ir, NodeId id) {
    const auto& node = ir.nodes.at(id);
    if (!node.parent) {
        return;
    }
    const auto& parent = ir.nodes.at(node.parent);
    if (parent.children.empty()) {
        return;
    }
    const bool first = parent.children.front() == id;
    const bool last = parent.children.back() == id;
    const int keep = last ? 1 : 2;
    auto& style = block.appearance;
    style.group.keep = parent.css.breaks.inside ? keep : 0;
    style.group.before = first ? parent.css.breaks.before : 0;
    style.group.after = last ? parent.css.breaks.after : 0;
    for (const auto& rule : parent.css.rules) {
        const auto [property, value] = rule.declaration;
        if (property == CssDeclaration::break_inside) {
            style.rules.push_back({rule.condition, {CssDeclaration::group_keep, value ? keep : 0}});
        } else if (first && property == CssDeclaration::break_before) {
            style.rules.push_back({rule.condition, {CssDeclaration::group_before, value}});
        } else if (last && property == CssDeclaration::break_after) {
            style.rules.push_back({rule.condition, {CssDeclaration::group_after, value}});
        }
    }
}
} // namespace

static bool append_geometry(Document& doc, const XmlNode& node, const Appearance& look) {
    if (node.tag == "restoregeometry") {
        Block marker{0, "restoregeometry"};
        marker.component.command = "restoregeometry";
        marker.appearance = look;
        doc.blocks.push_back(std::move(marker));
        return true;
    }
    if (node.tag == "geometry" || node.tag == "newgeometry") {
        Block marker{0, "geometry"};
        marker.component.command = "geometry";
        marker.appearance = look;
        const int left = page_points(node_attr(node, "margin-left"));
        const int right = page_points(node_attr(node, "margin-right"));
        const int top = page_points(node_attr(node, "margin-top"));
        const int bottom = page_points(node_attr(node, "margin-bottom"));
        const int uniform = page_points(node_attr(node, "margin"));
        const int width = page_points(node_attr(node, "width"));
        const int height = page_points(node_attr(node, "height"));
        marker.text = "geometry " + std::to_string(uniform) + " " + std::to_string(top) + " " +
                      std::to_string(right) + " " + std::to_string(bottom) + " " +
                      std::to_string(left) + " 0 0 " + std::to_string(width) + " " +
                      std::to_string(height);
        doc.blocks.push_back(std::move(marker));
        return true;
    }
    return false;
}

static void append_page(Document& doc, const std::string& line) {
    // Author-year manuscripts keep a style marker before the title.
    // Page setup that follows that marker is still a profile, not a body geometry change.
    if (!doc.blocks.empty() &&
        !(doc.blocks.size() == 1 && doc.blocks.front().text == "@cite-style author-year")) {
        auto page = parse_page(line);
        Block marker{0,
                     "geometry " + std::to_string(page.margin) + " -1 -1 -1 -1 " +
                         std::to_string(page.columns) + " " + std::to_string(page.size) + " " +
                         std::to_string(page.target.width) + " " +
                         std::to_string(page.target.height)};
        marker.component.command = "geometry";
        doc.blocks.push_back(std::move(marker));
        return;
    }
    if (doc.profiles.size() >= limits::kProfiles) {
        throw Error(ErrorCode::source, "too many page profiles");
    }
    doc.profiles.push_back(parse_page(line));
    return;
}

Document parse_markdown(const DocumentIR& ir, const std::filesystem::path& root) {
    SourceLines lines{ir};
    Appearance bibliography_heading;
    std::string line;
    Document doc;
    bool paragraph = false;
    bool first = true;
    size_t table_columns = 0;
    bool chinese = false;
    int locale = 1;
    int figure = 0;
    size_t remaining = 192 * 1024 * 1024;
    int title_bib_order = 0;
    if (!ir.nodes.empty()) {
        locale = engine::extra(ir.nodes.front().css, engine::Extra::locale, 1);
        chinese = locale == 3 || locale == 4;
        title_bib_order = ir.nodes.front().css.bibliography.order;
    }
    try {
        while (lines.next(line)) {
            const auto& source = ir.flow[lines.number - 1];
            const auto& node = ir.nodes.at(source.node);
            const auto before = doc.blocks.size();
            auto look = node.css;
            const auto lang = node_attr(node, "lang");
            int active = locale;
            if (!lang.empty()) {
                const int switched = engine::locale_id(lang);
                if (switched) {
                    active = switched;
                }
            } else if (engine::extra(look, engine::Extra::locale, 0) > 0) {
                active = engine::extra(look, engine::Extra::locale, locale);
            }
            chinese = active == 3 || active == 4;
            if (active > 1 && engine::extra(look, engine::Extra::locale, 0) == 0) {
                engine::set_extra(look, engine::Extra::locale, active);
            }
            engine::apply_shorthands(line, active);
            if (node.tag == "date") {
                int dated = active;
                if (lang.empty()) {
                    const int inherited = engine::extra(look, engine::Extra::locale, active);
                    if (inherited > 0) {
                        dated = inherited;
                    }
                }
                line = localize_date_tag(line, dated > 0 ? dated : active);
            }
            if (append_geometry(doc, node, look)) {
                continue;
            }
            if (line.empty() && node.tag == "h2" && !node.text.empty()) {
                bibliography_heading = look;
            }
            if (!line.starts_with('\x1e')) {
                std::ranges::replace(line, '\t', ' ');
                const auto structural = trim(line);
                if (structural.starts_with('|') || structural.starts_with('#') ||
                    structural.starts_with("![") || structural.starts_with("$$") ||
                    structural.starts_with("\\[")) {
                    line = std::string(structural);
                }
            }
            const auto token = classify(line, doc.article, table_columns != 0);
            if (token.kind != Kind::table) {
                table_columns = 0;
            }
            if (token.kind != Kind::paragraph) {
                paragraph = false;
            }
            if (token.kind == Kind::blank) {
                continue;
            }
            if (token.kind == Kind::article && !first) {
                throw Error(ErrorCode::source, "misplaced @article");
            }
            first = false;
            switch (token.kind) {
            case Kind::blank:
                break;
            case Kind::article:
                chinese = line == "@article zh-CN" || locale == 3 || locale == 4;
                if (chinese) {
                    locale = 3;
                } else if (line.size() > 9) {
                    const int switched = engine::locale_id(trim(line.substr(9)));
                    if (!switched) {
                        throw Error(ErrorCode::source, "unknown article locale");
                    }
                    locale = switched;
                    chinese = locale == 3 || locale == 4;
                }
                doc.article = true;
                break;
            case Kind::page:
                append_page(doc, line);
                break;
            case Kind::component: {
                auto component_look = look;
                for (auto cur = node.parent; cur;) {
                    const auto& anc = ir.nodes.at(cur);
                    const int cap_align = engine::extra(anc.css, engine::Extra::caption_align, 0);
                    if (cap_align) {
                        engine::set_extra(component_look, engine::Extra::caption_align, cap_align);
                        break;
                    }
                    cur = anc.parent;
                }
                doc.blocks.push_back(
                    parse_component(line, component_look, root, remaining, figure));
                apply_environment_breaks(doc.blocks.back(), ir, ir.flow[lines.number - 1].node);
                break;
            }
            case Kind::image: {
                const auto split = token.offset;
                Block image{0,
                            std::string(engine::caption_word(chinese ? 3 : locale, "figure")) +
                                " " + std::to_string(++figure) + (chinese ? "  " : ". ") +
                                line.substr(2, split - 2),
                            Role::figure};
                image.appearance = look;
                if (node.parent) {
                    const auto& parent = ir.nodes.at(node.parent);
                    if (parent.tag == "figure") {
                        const int cap_align =
                            engine::extra(parent.css, engine::Extra::caption_align, 0);
                        if (cap_align) {
                            engine::set_extra(
                                image.appearance, engine::Extra::caption_align, cap_align);
                        }
                    }
                }
                for (const auto& [name, value] : node.attributes) {
                    if (name == "id") {
                        image.component.anchor = value;
                    }
                }
                image.image =
                    read_figure(root, line.substr(split + 2, line.size() - split - 3), remaining);
                doc.blocks.push_back(std::move(image));
                break;
            }
            case Kind::table: {
                const auto columns = token.offset;
                if (columns > 16) {
                    throw Error(ErrorCode::source, "too many table columns");
                }
                if (table_columns && table_columns != columns) {
                    throw Error(ErrorCode::source, "table row has wrong column count");
                }
                doc.blocks.push_back({0, line, table_columns ? Role::table_row : Role::table_head});
                doc.blocks.back().appearance = look;
                // The table node owns one set of conditions and flow boundaries.
                if (!table_columns) {
                    doc.blocks.back().component.grid = read_separator(lines, columns);
                }
                table_columns = columns;
                break;
            }
            case Kind::display:
                doc.blocks.push_back({0, read_display(lines, std::move(line))});
                doc.blocks.back().appearance = look;
                break;
            case Kind::field:
            case Kind::heading:
            case Kind::paragraph:
                if (paragraph) {
                    doc.blocks.back().text += " " + line;
                } else {
                    const auto level = token.offset;
                    auto text =
                        level ? std::string(trim(std::string_view(line).substr(level))) : line;
                    doc.blocks.push_back({static_cast<int>(level), std::move(text)});
                    doc.blocks.back().appearance = look;
                    if (level == 1) {
                        if (look.bibliography.order) {
                            title_bib_order = look.bibliography.order;
                        } else if (title_bib_order &&
                                   !doc.blocks.back().appearance.bibliography.order) {
                            doc.blocks.back().appearance.bibliography.order = title_bib_order;
                        }
                    }
                    if (doc.blocks.back().text.starts_with("[margin]")) {
                        engine::set_extra(
                            doc.blocks.back().appearance, engine::Extra::margin_par, 48);
                    }
                }
                paragraph = token.kind == Kind::paragraph;
                break;
            }
            if (doc.blocks.size() > before) {
                doc.blocks.back().source_line = source.source_line;
            }
            if (doc.blocks.size() > limits::kBlocks) {
                throw Error(ErrorCode::source, "too many blocks");
            }
        }
    } catch (const typiset::Error& error) {
        auto diagnostic = error.diagnostic();
        if (diagnostic.location.line || !diagnostic.location.source.empty()) {
            throw;
        }
        diagnostic.location.source = "expanded";
        diagnostic.location.line = lines.number;
        throw typiset::Error(std::move(diagnostic));
    }
    if (doc.article) {
        prepare_article(doc, chinese, bibliography_heading, title_bib_order);
    }
    if (locale > 1 && locale != 3) {
        for (auto& block : doc.blocks) {
            rewrite_caption(block.text, locale);
        }
    }
    return doc;
}
} // namespace typiset
