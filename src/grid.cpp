#include <typiset/error.hpp>
#include "grid.hpp"
#include "pipe_row.hpp"
#include "paragraph.hpp"
#include "unicode_wrap.hpp"
#include <iomanip>
#include <sstream>
#include <ranges>

namespace typiset::flow {
// Link offsets address the encoded row, whereas wrap() measures a trimmed
// cell with Markdown escapes removed. Translate each span once, before wrapping.
Block table_cell(const Block& row, size_t begin, size_t end, size_t& link_index) {
    while (begin < end && row.text[begin] == ' ') {
        ++begin;
    }
    while (end > begin && row.text[end - 1] == ' ') {
        --end;
    }
    Block cell{};
    cell.appearance.font.letter_spacing = row.appearance.font.letter_spacing;
    cell.text.reserve(end - begin);
    for (size_t i = begin; i < end; ++i) {
        if (link_index < row.links.size() && size_t(row.links[link_index].start) == i) {
            const auto& link = row.links[link_index++];
            const int offset = static_cast<int>(cell.text.size());
            cell.links.push_back({offset, offset + link.end - link.start, link.target});
        }
        if (row.component.command.empty() && row.text[i] == '\\' && i + 1 < end &&
            row.text[i + 1] == '|') {
            ++i;
        }
        cell.text += row.text[i];
    }
    return cell;
}

namespace grid {
struct Cell {
    std::vector<Box> lines;
    bool covered = false; // owned by the cell to the left
    size_t span = 1;      // zero denotes a continuation owned by an earlier row
    int height = 0;
    char valign = 'c';
    int color = -1;
    int delim = 0;
    int span_width = 0; // 0 keeps the column width; -1 uses the natural text width
    int rowspan = 1;
};

struct Row {
    std::vector<Cell> cells;
    int height = 0;
    bool rule = false;
    bool joins = false;
    int rule_gap = 0;
    int rule_from = 0;
    int rule_to = -1;
    int rule_width = 0;
    bool rule_heavy = false;
    bool trim_left = false;
    bool trim_right = false;
    bool strut = false;
};

constexpr std::string_view kMarkBytes = "\u200b";

std::string strip_marks(std::string_view text) {
    std::string out(text);
    while (out.starts_with(kMarkBytes)) {
        auto end = out.find(kMarkBytes, kMarkBytes.size());
        if (end == std::string::npos) {
            break;
        }
        out.erase(0, end + kMarkBytes.size());
    }
    return out;
}

std::string mark_payload(std::string_view text) {
    if (!text.starts_with(kMarkBytes)) {
        return {};
    }
    auto end = text.find(kMarkBytes, kMarkBytes.size());
    if (end == std::string_view::npos) {
        return {};
    }
    return std::string(text.substr(kMarkBytes.size(), end - kMarkBytes.size()));
}

std::string meta_value(std::string_view payload, std::string_view key) {
    while (!payload.empty()) {
        auto sep = payload.find(';');
        auto item = payload.substr(0, sep);
        if (item.starts_with(key) && item.size() > key.size() && item[key.size()] == '=') {
            return std::string(item.substr(key.size() + 1));
        }
        if (sep == payload.npos) {
            break;
        }
        payload.remove_prefix(sep + 1);
    }
    return {};
}

// The outer rules are heavier than the header and group separators.
void brace(Box& box, int x, int top, int bottom) {
    const int span = bottom - top;
    if (span < 4) {
        return;
    }
    const int height = span * 100;
    const int mid = height / 2;
    const int tip = std::max(60, height / 14);
    const int arm = std::max(80, height / 5);
    const int mid_lo = std::max(tip + 30, mid - arm);
    const int mid_hi = std::min(height - tip - 30, mid + arm);
    // Path units are hundredths of a point, matching the table rules.
    Line line{x, bottom, 1, "", Face::roman};
    auto path = "0 0 m 250 " + std::to_string(tip) + " l 250 " + std::to_string(mid_lo) +
                " l 550 " + std::to_string(mid) + " l 250 " + std::to_string(mid_hi) + " l 250 " +
                std::to_string(height - tip) + " l 0 " + std::to_string(height) + " l 90 w S";
    line.runs.push_back({0, .01, path});
    box.children.push_back(std::move(line));
}

void rule(Box& box, int left, int right, int y, bool heavy, int width = 0) {
    if (left >= right) {
        return;
    }
    Line line{left, y, 1, "", Face::roman};
    auto length = std::to_string((right - left) * 100);
    auto thickness = std::to_string(width > 0 ? width : (heavy ? 85 : 45));
    line.runs.push_back(
        {0,
         .01,
         "0 0 m " + length + " 0 l " + length + " " + thickness + " l 0 " + thickness + " l h f"});
    box.children.push_back(std::move(line));
}

// Return the decimal position without converting or rounding the source value.
// An integer mantissa uses the boundary before its uncertainty or exponent.
size_t decimal_position(std::string_view text) {
    size_t pos = 0;
    auto take = [&](char c) {
        if (pos == text.size() || text[pos] != c) {
            return false;
        }
        ++pos;
        return true;
    };
    auto sign = [&] {
        if (!take('+')) {
            take('-');
        }
    };
    auto digits = [&] {
        const auto start = pos;
        while (pos < text.size() && text[pos] >= '0' && text[pos] <= '9') {
            ++pos;
        }
        return pos != start;
    };
    sign();
    bool integer = digits();
    const auto pivot = pos;
    bool fraction = take('.') && digits();
    if (!integer && !fraction) {
        return text.npos;
    }
    if (take('(') && (!digits() || !take(')'))) {
        return text.npos;
    }
    if (take('e') || take('E')) {
        sign();
        if (!digits()) {
            return text.npos;
        }
    }
    return pos == text.size() ? pivot : text.npos;
}

// A column of explicit errors aligns on the separator. Measure Unicode
// values using the same shaped advances as wrap(), including adjacent spaces.
struct Reading {
    size_t pivot = std::string_view::npos;
    int left = 0;
    int right = 0;
    bool uncertainty = false;
};

Reading reading(std::string_view text, int size, const Fonts& fonts) {
    if (text.empty() || text.size() > 128) {
        return {};
    }
    constexpr std::string_view pm = "\xc2\xb1";
    auto split = text.find(pm);
    const bool shaped = split != text.npos;
    if (!shaped) {
        split = text.find("+/-");
    }
    Reading result;
    if (split == text.npos) {
        result.pivot = decimal_position(text);
        if (result.pivot == text.npos) {
            return {};
        }
    } else {
        auto value = text.substr(0, split);
        auto error = text.substr(split + (shaped ? pm.size() : 3));
        while (value.ends_with(' ')) {
            value.remove_suffix(1);
        }
        while (error.starts_with(' ')) {
            error.remove_prefix(1);
        }
        if (error.starts_with('-') || error.starts_with('+') || text.find('(') != text.npos ||
            decimal_position(value) == text.npos || decimal_position(error) == text.npos) {
            return {};
        }
        result.uncertainty = true;
        result.pivot = split;
    }
    if (shaped) {
        if (fonts.empty()) {
            return {};
        }
        Block cell{};
        cell.text = text;
        bool rtl = false;
        for (const auto& unit : cjk::shape(cell, Face::roman, fonts, rtl)) {
            (unit.byte < result.pivot ? result.left : result.right) += unit.advance * size;
        }
    } else {
        for (size_t i = 0; i < text.size(); ++i) {
            (i < result.pivot ? result.left : result.right) += advance(Face::roman, text[i]) * size;
        }
    }
    return result;
}

// Measure both sides of the decimal before any rows are paginated. Skip
// mixed columns and keep the original alignment if the combined width would
// wrap. Integer cells use an implicit decimal at their right edge.
struct ColumnMetrics {
    int before = 0;
    int after = 0;
    int word = 0;
    int preferred = 0;

    bool automatic = false;
    bool ideographs = false;

    void observe_words(std::string_view value,
                       Face face,
                       int size,
                       int pad,
                       const Block& row,
                       size_t formula,
                       const Fonts& fonts) {
        long long total = 0;
        long long run = 0;
        auto add = [&](long long units) {
            total += units * size;
            preferred = std::max(preferred, 2 * pad + int(std::min(20000LL, (total + 999) / 1000)));
            run += units * size;
            word =
                std::max(word, 2 * pad + static_cast<int>(std::min(20000LL, (run + 999) / 1000)));
        };
        if (!fonts.empty() && std::ranges::any_of(value, [](unsigned char c) { return c > 127; })) {
            Block cell{};
            cell.text = value;
            // Shaping consumes formula advances, not their potentially large outlines.
            for (char ch : value) {
                if (ch == 1) {
                    cell.formulas.emplace_back().width = row.formulas.at(formula++).width;
                }
            }
            bool rtl = false;
            unsigned previous = 0;
            for (const auto& unit : cjk::shape(cell, face, fonts, rtl)) {
                const auto cp = unit.cp;
                ideographs |= cjk::ideograph(cp);
                if (cp == ' ') {
                    total += unit.advance * size;
                }
                if (cp == ' ' || cjk::discretionary(cp)) {
                    run = 0;
                    previous = 0;
                    continue;
                }
                if (previous && !cjk::prohibited(previous, cp) && cjk::boundary(previous, cp)) {
                    run = 0;
                } else if (previous && cjk::mixed(previous, cp)) {
                    add(100);
                }
                add(unit.advance);
                previous = cp;
            }
            return;
        }
        for (unsigned char ch : value) {
            if (ch == 1) {
                add(row.formulas.at(formula++).width);
            } else if (ch < 33 || ch > 126) {
                if (ch == ' ') {
                    total += advance(face, ' ') * size;
                }
                run = 0;
            } else {
                add(advance(face, static_cast<char>(ch)));
            }
        }
    }

    bool eligible = true;
    bool has_suffix = false;
    bool uncertainty = false;

    void observe(std::string_view s, int size, int pad, const Fonts& fonts) {
        if (!eligible || s.empty() || s == "^") {
            return;
        }
        const auto number = reading(s, size, fonts);
        if (number.pivot == s.npos || (before && uncertainty != number.uncertainty)) {
            eligible = false;
            return;
        }
        uncertainty = number.uncertainty;
        has_suffix |= number.pivot < s.size();
        before = std::max(before, pad + (number.left + 999) / 1000);
        after = std::max(after, pad + (number.right + 999) / 1000);
    }
};

// Resolve each row once. Intrinsic widths and final placement must use the
// same target-specific font size, even when a header repeats in another column.
struct RowStyle {
    int size;
    int vertical;
    int color;
    int rule_gap;
};

std::vector<ColumnMetrics> column_metrics(const std::vector<Block>& blocks,
                                          size_t first,
                                          size_t end,
                                          size_t cols,
                                          const std::vector<RowStyle>& styles,
                                          const Fonts& fonts) {
    std::vector<ColumnMetrics> info(cols);
    const bool automatic = blocks[first].component.tracks().empty() ||
                           blocks[first].component.tracks().find("auto") != std::string::npos;
    if (automatic) {
        std::string_view spec = blocks[first].component.tracks();
        for (auto& column : info) {
            if (spec.empty()) {
                column.automatic = true;
                continue;
            }
            auto comma = spec.find(',');
            column.automatic = spec.substr(0, comma) == "auto";
            if (comma == spec.npos) {
                spec = {};
                continue;
            }
            spec.remove_prefix(comma + 1);
        }
    }
    // Group titles span several tracks and do not size any one of them.
    const auto labels = first + (first + 1 < end && blocks[first + 1].component.grid == "labels");
    for (size_t i = automatic ? labels : labels + 1; i < end; ++i) {
        const auto& b = blocks[i];
        const int size = styles[i - first].size;
        size_t start = 1;
        size_t formula = 0;
        for (auto& column : info) {
            auto stop = b.text.find('|', start);
            if (stop == b.text.npos) {
                throw Error(ErrorCode::layout, "missing column");
            }
            auto raw = std::string(b.text.substr(start, stop - start));
            while (!raw.empty() && raw.front() == ' ') {
                raw.erase(raw.begin());
            }
            auto cleaned = strip_marks(raw);
            auto value = std::string_view(cleaned);
            auto lo = value.find_first_not_of(' ');
            const bool merged =
                (b.component.grid == "span" || b.component.grid == "span-rule") &&
                (value == ">" || std::string_view(b.text).substr(stop + 1).starts_with(">|"));
            if (column.automatic && !merged) {
                column.observe_words(value,
                                     i == labels ? Face::bold : Face::roman,
                                     size,
                                     std::max(2, size / 3),
                                     b,
                                     formula,
                                     fonts);
                if (i == labels) {
                    column.preferred = column.word;
                }
            }
            if (automatic && !b.formulas.empty()) {
                formula += std::count(value.begin(), value.end(), char(1));
            }
            if (!merged && i != labels && lo != value.npos) {
                column.observe(value.substr(lo, value.find_last_not_of(' ') - lo + 1),
                               size,
                               std::max(2, size / 3),
                               fonts);
            }
            start = stop + 1;
        }
    }
    return info;
}

int label_width(const std::vector<ColumnMetrics>& metrics, int width) {
    // A short CJK label beside a paragraph should not take half the measure.
    // Limit the ratio to 3:1 and keep explicit and natural tracks unchanged.
    if (metrics[0].ideographs && metrics[1].ideographs) {
        const int compact = metrics[0].preferred < metrics[1].preferred ? 0 : 1;
        const int label = metrics[compact].preferred;
        const int detail = metrics[1 - compact].preferred;
        if (label > 0 && label * 2 < width && detail > width / 2 && detail >= 2 * label) {
            const int share = std::max(width / 4, label);
            return compact == 0 ? share : width - share;
        }
    }
    return 0;
}

std::vector<int> boundaries(const Block& header,
                            int width,
                            int minimum,
                            const std::vector<ColumnMetrics>& metrics,
                            bool natural) {
    const int cols = static_cast<int>(metrics.size());
    // Positive lengths are fixed in points. Negative lengths encode weights.
    std::vector<int> sizes(cols, -1);
    std::vector<int> floors(cols, minimum);
    int fixed = 0;
    int weights = 0;
    const auto spec = std::string(header.component.tracks());
    if (!natural && spec.empty() && cols == 2) {
        if (int split = label_width(metrics, width)) {
            sizes = {-split, split - width};
        }
    }
    size_t begin = 0;
    for (int i = 0; i < cols; ++i) {
        if (spec.empty()) {
            const auto& m = metrics[i];
            // Scale flexible tracks together, keeping the longest word
            // as a lower bound when the available measure permits it.
            if (natural) {
                sizes[i] = -std::max(minimum, m.preferred);
            }
            floors[i] = std::max(minimum, m.word);
            if (m.eligible) {
                floors[i] = std::max(floors[i], m.before + m.after);
            }
        } else if (!spec.empty()) {
            auto end = spec.find(',', begin);
            if ((end == spec.npos) != (i == cols - 1)) {
                throw Error(ErrorCode::layout, "table width count mismatch");
            }
            auto token = spec.substr(begin, end - begin);
            if (token == "auto") {
                const auto& m = metrics[i];
                floors[i] = std::max(minimum, m.word);
                if (m.eligible) {
                    floors[i] = std::max(floors[i], m.before + m.after);
                }
                token = "*";
            }
            bool flex = token.ends_with('*');
            if (flex) {
                token.pop_back();
            }
            if (flex && token.empty()) {
                token = "1";
            }
            if (token.empty() || token.size() > 4 ||
                token.find_first_not_of("0123456789") != token.npos) {
                throw Error(ErrorCode::layout, "expected 1..9999 pt or a column weight");
            }
            int n = std::stoi(token);
            if (!n) {
                throw Error(ErrorCode::layout, "zero table column width");
            }
            sizes[i] = flex ? -n : n;
            if (end != spec.npos) {
                begin = end + 1;
            }
        }
        if (sizes[i] < 0) {
            weights -= sizes[i];
        } else {
            fixed += sizes[i];
        }
    }
    if (fixed > width) {
        throw Error(ErrorCode::layout, "fixed columns exceed target width");
    }
    // Shrink only the extra content allowance when the full minima do not fit.
    int extra = 0;
    int free = width - fixed;
    for (int i = 0; i < cols; ++i) {
        if (sizes[i] < 0) {
            free -= minimum;
            extra += floors[i] - minimum;
        }
    }
    if (free < 0) {
        throw Error(ErrorCode::layout, "table column too narrow for target");
    }
    if (extra > free) {
        for (auto& floor : floors) {
            floor = minimum + int(1LL * (floor - minimum) * free / extra);
        }
    }
    // Freeze undersized flexible tracks, then redistribute the remainder.
    // This preserves exact fixed tracks and existing weights whenever feasible.
    for (int pass = 0; pass < cols && weights; ++pass) {
        bool changed = false;
        for (int i = 0; i < cols; ++i) {
            auto& track = sizes[i];
            if (track >= 0 || 1LL * (width - fixed) * -track >= 1LL * floors[i] * weights) {
                continue;
            }
            weights += track;
            track = floors[i];
            fixed += track;
            if (fixed > width) {
                throw Error(ErrorCode::layout, "table column too narrow for target");
            }
            changed = true;
        }
        if (!changed) {
            break;
        }
    }
    // Round cumulative shares to avoid leaking points across many columns.
    std::vector<int> edges{0};
    int absolute = 0;
    long long share = 0;
    for (int size : sizes) {
        if (size > 0) {
            absolute += size;
        } else {
            share -= size;
        }
        int variable = weights ? int((width - fixed) * share / weights) : 0;
        edges.push_back(absolute + variable);
    }
    return edges;
}

Row measure(const Block& b,
            const std::vector<int>& edges,
            const RowStyle& style,
            const std::vector<ColumnMetrics>& numbers,
            const Fonts& fonts,
            bool groups,
            std::string_view types = {}) {
    const bool header = b.role == Role::table_head || b.component.grid == "labels";
    const int size = style.size;
    const int pad = std::max(2, size / 3);
    const int vertical = style.vertical;
    Row row;
    bool populated = false;
    row.height = 2 * vertical + size + (size + 3) / 4;
    const bool spans = b.component.grid == "span" || b.component.grid == "span-rule";
    row.rule = b.component.grid == "span-rule" || b.component.grid == "rule" ||
               b.component.grid == "labels";
    row.rule_gap = row.rule ? style.rule_gap : 0;
    std::string row_payload;
    {
        auto first_end = b.text.find('|', 1);
        size_t probe = 0;
        if (first_end != b.text.npos) {
            row_payload = mark_payload(table_cell(b, 1, first_end, probe).text);
        }
    }
    if (auto cm = meta_value(row_payload, "cm"); !cm.empty()) {
        auto dash = cm.find('-');
        if (dash == std::string::npos) {
            throw Error(ErrorCode::layout, "invalid partial rule");
        }
        row.rule_from = std::stoi(cm.substr(0, dash)) - 1;
        auto rest = cm.substr(dash + 1);
        row.rule_to = std::stoi(rest);
        auto slash = rest.find('/');
        if (slash != std::string::npos) {
            auto trim = rest.substr(slash + 1);
            row.trim_left = trim.find('l') != std::string::npos;
            row.trim_right = trim.find('r') != std::string::npos;
        }
    }
    if (auto rw = meta_value(row_payload, "rw"); !rw.empty()) {
        row.rule_width = std::stoi(rw);
    }
    if (auto rk = meta_value(row_payload, "rk"); !rk.empty()) {
        row.rule_heavy = rk == "top" || rk == "bottom";
    }
    row.strut =
        !meta_value(row_payload, "strut").empty() || row_payload.find("strut") != std::string::npos;
    if (row.strut) {
        row.height += 3 * size + 4 * vertical;
    }
    size_t cursor = 1;
    size_t link_index = 0;
    size_t formula = 0;
    for (size_t col = 0; col + 1 < edges.size(); ++col) {
        const int pitch = edges[col + 1] - edges[col];
        if (pitch < 2 * size) {
            throw Error(ErrorCode::layout, "table column too narrow for target");
        }
        auto end = b.text.find('|', cursor);
        if (end == b.text.npos) {
            throw Error(ErrorCode::layout, "missing table cell");
        }
        auto content = table_cell(b, cursor, end, link_index);
        const auto payload = mark_payload(content.text);
        content.text = strip_marks(content.text);
        size_t stop = col + 1;
        if (groups || spans) {
            if (content.text == ">") {
                if (!col) {
                    throw Error(ErrorCode::layout, "missing table group title");
                }
                row.cells.emplace_back().covered = true;
                cursor = end + 1;
                continue;
            }
            auto rest = std::string_view(b.text).substr(end + 1);
            while (stop + 1 < edges.size() && rest.starts_with(">|")) {
                ++stop;
                rest.remove_prefix(2);
            }
        }
        const bool wide = stop > col + 1;
        if (wide && (content.text.empty() || content.text == "^")) {
            throw Error(ErrorCode::layout, "missing horizontal span owner");
        }
        if (wide || groups || b.component.grid == "labels") {
            content.appearance.paragraph.alignment = TextAlign::center;
        }
        const int room = edges[stop] - edges[col] - 2 * pad;
        cursor = end + 1;
        auto& cell = row.cells.emplace_back();
        if (content.text.empty()) {
            continue;
        }
        populated = true;
        if (content.text == "^") {
            if (header) {
                throw Error(ErrorCode::layout, "a header cannot continue a body cell");
            }
            cell.span = 0;
            row.joins = true;
            if (auto valign = meta_value(row_payload, "va" + std::to_string(col));
                !valign.empty()) {
                cell.valign = valign[0];
            }
            continue;
        }
        for (char c : content.text) {
            if (c == 1) {
                content.formulas.push_back(b.formulas.at(formula++));
            }
        }
        if (auto colour = meta_value(row_payload, "fg" + std::to_string(col)); colour.size() == 6) {
            cell.color = int(std::stoul(colour, nullptr, 16));
        }
        if (auto valign = meta_value(row_payload, "va" + std::to_string(col)); !valign.empty()) {
            cell.valign = valign[0];
        }
        if (auto delim = meta_value(row_payload, "bd" + std::to_string(col)); !delim.empty()) {
            cell.delim = std::stoi(delim);
        }
        if (auto rows = meta_value(row_payload, "mr" + std::to_string(col)); !rows.empty()) {
            cell.rowspan = std::stoi(rows);
        }
        if (auto width = meta_value(row_payload, "sw" + std::to_string(col)); !width.empty()) {
            cell.span_width = width == "*" ? -1 : std::stoi(width);
        }
        if (auto valign = meta_value(row_payload, "vp" + std::to_string(col)); !valign.empty()) {
            cell.valign = valign[0];
        }
        auto align = types.empty() ? meta_value(row_payload, "ct") : std::string(types);
        if (align.size() > col) {
            const char mode = align[col];
            content.appearance.paragraph.alignment = mode == 'c'   ? TextAlign::center
                                                     : mode == 'r' ? TextAlign::right
                                                                   : TextAlign::left;
        }
        int wrap_room = room;
        if (cell.span_width > 0) {
            wrap_room = std::min(room, cell.span_width);
        } else if (cell.span_width < 0) {
            wrap_room = room;
        }
        if (cell.delim > 0) {
            wrap_room = std::max(size, wrap_room - size);
        }
        cell.lines = wrap(content, wrap_room, size, fonts, header, true);
        cell.height = 2 * vertical;
        for (auto& line : cell.lines) {
            int shift = 0;
            auto& num = numbers[col];
            const bool decimal_col = align.size() > col && align[col] == 'N';
            if (!wide && !header && num.eligible && (num.has_suffix || decimal_col) &&
                num.before + num.after <= pitch && cell.lines.size() == 1) {
                const auto number = reading(content.text, size, fonts);
                if (number.pivot != content.text.npos) {
                    if (decimal_col) {
                        shift = num.before - pad - (number.left + 500) / 1000;
                    } else {
                        shift = pitch - pad - num.after - (number.left + 500) / 1000;
                    }
                }
            } else if (types.empty() && !wide && !groups && b.component.grid != "labels" &&
                       col > 0 && line.line.runs.empty()) {
                int measure = 0;
                for (char c : line.line.text) {
                    measure += advance(line.line.face, c) * size;
                }
                shift = std::max(0, room - (measure + 999) / 1000);
            }
            line.line.color = cell.color >= 0 ? cell.color : style.color;
            line.line.x += edges[col] + pad + shift;
            cell.height += line.height;
        }
    }
    if (cursor != b.text.size() || formula != b.formulas.size() || !populated) {
        throw Error(ErrorCode::layout, "empty or inconsistent table row");
    }
    return row;
}

void place(Box& box, const Cell& cell, int top, int height) {
    if (cell.lines.empty()) {
        return;
    }
    int content = 0;
    for (auto& line : cell.lines) {
        content += line.height;
    }
    const int padding = (cell.height - content) / 2;
    int y = top + (height - content) / 2;
    if (cell.valign == 't') {
        y = top + padding;
    } else if (cell.valign == 'b') {
        y = top + std::max(padding, height - content - padding);
    }
    for (auto& line : cell.lines) {
        line.place(box.children, 0, y);
        y += line.height;
    }
}

// Assign each continuation to its cell in the first row of the span.
// A chain of overlapping spans forms one unbreakable group.
Box group(std::vector<Row>& rows,
          const std::vector<int>& edges,
          bool header,
          bool last,
          int base,
          int capacity) {
    const size_t cols = edges.size() - 1;
    std::vector<size_t> owners(cols);
    std::vector<int> offsets{0};
    // A separator owns space on both sides. Only cells starting on this
    // row move down. Cells spanning the rule keep their original top.
    auto content_top = [&](size_t i) {
        return offsets[i] + 2 * rows[i].rule_gap;
    };
    for (size_t i = 0; i < rows.size(); ++i) {
        auto& row = rows[i];
        int bottom = content_top(i) + row.height;
        for (size_t c = 0; c < cols; ++c) {
            if (c && i && rows[owners[c]].cells[c].covered &&
                bool(row.cells[c].span) != bool(row.cells[c - 1].span)) {
                throw Error(ErrorCode::layout, "partial continuation of merged cell");
            }
            if (row.cells[c].span) {
                owners[c] = i;
            }
            auto& cell = rows[owners[c]].cells[c];
            if (!row.cells[c].span) {
                if (!i || (cell.lines.empty() && !cell.covered)) {
                    throw Error(ErrorCode::layout, "no body cell above ^");
                }
                ++cell.span;
                if (row.cells[c].valign != 'c') {
                    cell.valign = row.cells[c].valign;
                }
            }
            // Impose the full cell height only at the bottom of the span.
            if (i + 1 == rows.size() || rows[i + 1].cells[c].span) {
                bottom = std::max(bottom, content_top(owners[c]) + cell.height);
            }
        }
        if (bottom > capacity) {
            throw Error(ErrorCode::layout, "table row group too tall for target");
        }
        offsets.push_back(bottom);
    }
    for (size_t c = 0; c < cols; ++c) {
        for (size_t i = 0; i < rows.size(); ++i) {
            const auto& cell = rows[i].cells[c];
            if (cell.span && cell.rowspan > 1 && int(cell.span) != cell.rowspan) {
                throw Error(ErrorCode::layout, "multirow span does not match the continued rows");
            }
        }
    }
    Box box{{}, offsets.back(), header ? base / 2 : 0, header};
    for (size_t i = 0; i < rows.size(); ++i) {
        const auto& row = rows[i];
        for (auto& cell : row.cells) {
            if (cell.span) {
                place(box, cell, content_top(i), offsets[i + cell.span] - content_top(i));
            }
        }
        // Draw only the portions of a group rule that do not cross merged cells.
        if (row.rule) {
            const int from = row.rule_to < 0 ? 0 : std::max(0, row.rule_from);
            const int to = row.rule_to < 0 ? int(cols) : std::min(int(cols), row.rule_to);
            const int inset = 22;
            size_t start = size_t(from);
            auto draw = [&](int left, int right) {
                if (row.trim_left && left == edges[from]) {
                    left += inset;
                }
                if (row.trim_right && right == edges[to]) {
                    right -= inset;
                }
                rule(box,
                     left,
                     right,
                     offsets[i] + row.rule_gap + 1,
                     row.rule_heavy,
                     row.rule_width);
            };
            for (size_t c = size_t(from); c < size_t(to); ++c) {
                if (!row.cells[c].span) {
                    draw(edges[start], edges[c]);
                    start = c + 1;
                }
            }
            if (start < size_t(to)) {
                draw(edges[start], edges[size_t(to)]);
            }
        }
        for (size_t c = 0; c < cols; ++c) {
            if (!row.cells[c].span || row.cells[c].delim <= 0) {
                continue;
            }
            const int extent = std::max(row.cells[c].delim, int(row.cells[c].span));
            const size_t last_row = std::min(rows.size(), i + size_t(extent));
            brace(box, edges[c + 1] - 6, content_top(i), offsets[last_row]);
        }
    }
    if (header) {
        rule(box, 0, edges.back(), 1, true);
    }
    if (header || last) {
        rule(box, 0, edges.back(), box.height, last);
    }
    return box;
}
} // namespace grid

std::vector<Box> advanced_grid(const std::vector<Block>& blocks,
                               size_t first,
                               size_t end,
                               int width,
                               int base,
                               int capacity,
                               const Fonts& fonts,
                               Target target) {
    if (first >= end || end > blocks.size() || blocks[first].role != Role::table_head) {
        throw Error(ErrorCode::layout, "invalid table bounds");
    }
    std::vector<grid::RowStyle> styles;
    styles.reserve(end - first);
    int minimum = 0;
    for (size_t i = first; i < end; ++i) {
        const auto& source = blocks[i].appearance;
        const auto look = source.resolved(target);
        const int size = look.size ? look.size : std::max(6, base - 1);
        const int vertical =
            look.table.row_padding < 0 ? std::max(2, size / 3) : look.table.row_padding;
        styles.push_back({size, vertical, look.color, look.table.rule_gap});
        minimum = std::max(minimum, 2 * size);
    }
    const auto cols = std::count(blocks[first].text.begin(), blocks[first].text.end(), '|') - 1;
    if (cols < 2 || cols > 16) {
        throw Error(ErrorCode::layout, "invalid table column count");
    }
    const bool grouped = first + 1 < end && blocks[first + 1].component.grid == "labels";
    auto numbers = grid::column_metrics(blocks, first, end, cols, styles, fonts);
    bool natural = false;
    int table_width = width;
    {
        auto head_end = blocks[first].text.find('|', 1);
        if (head_end != std::string::npos) {
            auto payload = grid::mark_payload(blocks[first].text.substr(1, head_end - 1));
            natural = grid::meta_value(payload, "fit") == "natural";
            auto tw = grid::meta_value(payload, "tw");
            if (!tw.empty()) {
                if (tw.ends_with('%')) {
                    table_width = std::max(minimum * int(cols), width * std::stoi(tw) / 100);
                } else if (tw.ends_with("pt")) {
                    table_width = std::stoi(tw);
                    if (table_width > width) {
                        throw Error(ErrorCode::layout, "table width exceeds target");
                    }
                }
            }
        }
    }
    auto edges = grid::boundaries(blocks[first], table_width, minimum, numbers, natural);
    std::string types;
    std::string cont_head;
    std::string foot;
    std::string last_foot;
    {
        auto head_end = blocks[first].text.find('|', 1);
        if (head_end != std::string::npos) {
            auto payload = grid::mark_payload(blocks[first].text.substr(1, head_end - 1));
            types = grid::meta_value(payload, "ct");
            cont_head = grid::meta_value(payload, "ch");
            foot = grid::meta_value(payload, "ft");
            last_foot = grid::meta_value(payload, "lf");
        }
    }
    std::vector<Box> result;
    std::vector<grid::Row> rows;
    int min_height = 0;
    for (size_t i = first; i < end; ++i) {
        auto row = grid::measure(
            blocks[i], edges, styles[i - first], numbers, fonts, grouped && i == first, types);
        if (row.joins && i == first + 1 + grouped) {
            throw Error(ErrorCode::layout, "cannot extend a header into the table body");
        }
        if (!row.joins && !rows.empty() && !(grouped && i == first + 1)) {
            result.push_back(grid::group(rows, edges, result.empty(), false, base, capacity));
            rows.clear();
            min_height = 0;
        }
        min_height += row.height;
        if (min_height > capacity) {
            throw Error(ErrorCode::layout, "table row group too tall for target");
        }
        rows.push_back(std::move(row));
    }
    result.push_back(grid::group(rows, edges, result.empty(), last_foot.empty(), base, capacity));
    auto emit_row = [&](const std::string& spec, bool header, bool last) {
        Block extra = blocks[first];
        extra.role = header ? Role::table_head : Role::table_row;
        extra.component.grid = header ? blocks[first].component.tracks() : "";
        std::string text = "|";
        std::string_view rest = spec;
        for (;;) {
            auto sep = rest.find("\u200c");
            auto cell = rest.substr(0, sep);
            while (!cell.empty() && cell.front() == ' ') {
                cell.remove_prefix(1);
            }
            while (!cell.empty() && cell.back() == ' ') {
                cell.remove_suffix(1);
            }
            text += std::string(cell);
            text += '|';
            if (sep == rest.npos) {
                break;
            }
            rest.remove_prefix(sep + 3);
        }
        extra.text = text;
        extra.links.clear();
        extra.formulas.clear();
        auto row = grid::measure(extra, edges, styles.front(), numbers, fonts, false, types);
        std::vector<grid::Row> one{std::move(row)};
        auto box = grid::group(one, edges, header, last, base, capacity);
        if (!header && last) {
            box.continuation_gap = -3;
        }
        return box;
    };
    if (!cont_head.empty()) {
        auto head = emit_row(cont_head, true, false);
        head.repeat = 0;
        result.front().gap = result.front().gap;
        // Continuation head travels in the first box's unused rise field? Store
        // it as a following box marked by avoidAfter and a negative gap sentinel.
        head.continuation_gap = -1;
        result.insert(result.begin() + 1, std::move(head));
    }
    if (!last_foot.empty()) {
        result.push_back(emit_row(last_foot, false, true));
    }
    if (!foot.empty()) {
        auto box = emit_row(foot, false, false);
        box.continuation_gap = -2;
        result.push_back(std::move(box));
    }
    return result;
}

// Cells use the same paragraph and inline-math layout as the body.
// The grid row stays together at a column boundary.
int plain_split(const Document& doc, size_t index, int width, int base) {
    if (doc.fonts.empty() || pipe_count(doc.blocks[index].text) != 3) {
        return 0;
    }
    std::vector<grid::ColumnMetrics> metrics(2);
    const int size = std::max(6, base - 1);
    for (size_t i = index; i < doc.blocks.size(); ++i) {
        const auto& row = doc.blocks[i];
        if (i != index && (row.role != Role::table_row || !row.component.command.empty())) {
            break;
        }
        if (pipe_count(row.text) != 3 || !row.formulas.empty()) {
            return 0;
        }
        size_t cursor = 1;
        size_t formula = 0;
        for (auto& column : metrics) {
            const auto end = next_pipe(row.text, cursor);
            column.observe_words(std::string_view(row.text).substr(cursor, end - cursor),
                                 i == index ? Face::bold : Face::roman,
                                 size,
                                 std::max(2, size / 3),
                                 row,
                                 formula,
                                 doc.fonts);
            cursor = end + 1;
        }
    }
    int split = grid::label_width(metrics, width);
    return std::min(split, width - split) >= 2 * size ? split : 0;
}

Box grid_row(const Block& b,
             int width,
             int base,
             bool last,
             const Fonts& fonts,
             std::string_view alignment,
             const Appearance* table_style,
             int split) {
    const bool header = b.role == Role::table_head;
    const bool plain = b.component.command.empty();
    int n = static_cast<int>(plain ? pipe_count(b.text)
                                   : std::count(b.text.begin(), b.text.end(), '|')) -
            1;
    if (n < 1 || (!alignment.empty() && alignment.size() != static_cast<size_t>(n))) {
        throw Error(ErrorCode::layout, "invalid table column count");
    }
    int pitch = width / n;
    int size = std::max(6, base - 1);
    if (pitch < 2 * size) {
        throw flow::FrameFitError("table columns too narrow for target");
    }
    int padding = std::max(2, size / 3);
    const auto& look = table_style ? *table_style : b.appearance;
    const int vertical = look.table.row_padding < 0 ? padding : look.table.row_padding;
    Box row{{}, 0, header ? base / 2 : 0, header};
    size_t cursor = 1;
    size_t link_index = 0;
    size_t formula = 0;
    for (int col = 0; col < n; col++) {
        int offset = pitch * col;
        if (split && n == 2) {
            offset = col ? split : 0;
            pitch = col ? width - split : split;
        }
        auto end = plain ? next_pipe(b.text, cursor) : b.text.find('|', cursor);
        auto cell = table_cell(b, cursor, end, link_index);
        cursor = end + 1;
        if (cell.text.empty()) {
            continue;
        }
        if (!alignment.empty()) {
            const char mode = alignment[col];
            cell.appearance.paragraph.alignment = mode == 'r'   ? TextAlign::right
                                                  : mode == 'c' ? TextAlign::center
                                                  : mode == 'l' ? TextAlign::left
                                                                : TextAlign::automatic;
        }
        for (char c : cell.text) {
            if (c == 1) {
                cell.formulas.push_back(b.formulas.at(formula++));
            }
        }
        int y = vertical;
        for (auto& line : wrap(cell, pitch - padding * 2, size, fonts, header, true)) {
            int shift = 0;
            if (!b.component.command.empty() && col > 0 && line.line.runs.empty()) {
                int measure = 0;
                for (char c : line.line.text) {
                    measure += advance(line.line.face, c) * size;
                }
                shift = std::max(0, pitch - 2 * padding - (measure + 999) / 1000);
            }
            line.line.color = look.color;
            line.place(row.children, padding + offset + shift, y);
            y += line.height;
        }
        row.height = std::max(row.height, y + vertical);
    }
    if (row.children.empty()) {
        throw Error(ErrorCode::layout, "empty table row");
    }
    auto rule = [&](int y) {
        Line l{0, y, base, "", Face::roman};
        auto x = std::to_string(width * 100);
        l.runs.push_back({0, .01, "0 0 m " + x + " 0 l " + x + " 45 l 0 45 l h f"});
        row.children.push_back(std::move(l));
    };
    if (header) {
        rule(1);
    }
    if (header || last || b.component.command.empty()) {
        rule(row.height);
    }
    const int fill = (look.background >= 0 ? look.background : b.appearance.background);
    if (fill >= 0 && row.height > 0) {
        Line box{0, 0, size, "", Face::roman};
        box.color = fill;
        std::ostringstream paint;
        paint.imbue(std::locale::classic());
        paint << std::fixed << std::setprecision(3) << ((fill >> 16) & 255) / 255.0 << ' '
              << ((fill >> 8) & 255) / 255.0 << ' ' << (fill & 255) / 255.0 << " rg 0 "
              << -row.height << ' ' << width << ' ' << row.height << " re f";
        box.runs.push_back({0, 1, paint.str()});
        row.children.insert(row.children.begin(), std::move(box));
    }
    return row;
}

} // namespace typiset::flow
