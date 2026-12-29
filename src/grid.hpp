#pragma once

// Included after wrap() in the typesetter's private namespace.
namespace grid {
struct Cell {
    std::vector<Box> lines;
    size_t span = 1; // zero denotes a continuation owned by an earlier row
    int height = 0;
};

struct Row {
    std::vector<Cell> cells;
    int height = 0;
    bool rule = false, joins = false;
};

// The outer rules are heavier than the header and group separators.
void rule(Box& box, int left, int right, int y, bool heavy) {
    if (left >= right) {
        return;
    }
    Line line{left, y, 1, "", Face::roman};
    auto length = std::to_string((right - left) * 100);
    auto thickness = heavy ? "85" : "45";
    line.runs.push_back(
        {0,
         .01,
         "0 0 m " + length + " 0 l " + length + " " + thickness + " l 0 " + thickness + " l h f"});
    box.children.push_back(std::move(line));
}

std::vector<int> boundaries(const Block& header, int width, int minimum) {
    int cols = int(std::count(header.text.begin(), header.text.end(), '|')) - 1;
    if (cols < 2 || cols > 16) {
        throw std::runtime_error("invalid table column count");
    }
    // Positive lengths are fixed in points. Negative lengths encode weights.
    std::vector<int> sizes(cols, -1);
    int fixed = 0;
    int weights = 0;
    const auto& spec = header.component.grid;
    size_t begin = 0;
    for (int i = 0; i < cols; ++i) {
        if (!spec.empty()) {
            auto end = spec.find(',', begin);
            if ((end == spec.npos) != (i == cols - 1)) {
                throw std::runtime_error("table width count mismatch");
            }
            auto token = spec.substr(begin, end - begin);
            bool flex = token.ends_with('*');
            if (flex) {
                token.pop_back();
            }
            if (flex && token.empty()) {
                token = "1";
            }
            if (token.empty() || token.size() > 4 ||
                token.find_first_not_of("0123456789") != token.npos) {
                throw std::runtime_error("expected 1..9999 pt or a column weight");
            }
            int n = std::stoi(token);
            if (!n) {
                throw std::runtime_error("zero table column width");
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
        throw std::runtime_error("fixed columns exceed target width");
    }
    // Freeze undersized flexible tracks, then redistribute the remainder.
    // This preserves exact fixed tracks and existing weights whenever feasible.
    for (int pass = 0; pass < cols && weights; ++pass) {
        bool changed = false;
        for (int& track : sizes) {
            if (track >= 0 || 1LL * (width - fixed) * -track >= 1LL * minimum * weights) {
                continue;
            }
            weights += track;
            track = minimum;
            fixed += minimum;
            if (fixed > width) {
                throw std::runtime_error("table column too narrow for target");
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

// Measure both sides of the decimal before any rows are paginated. Skip
// mixed columns and keep the original alignment if the combined width would
// wrap. Integer cells use an implicit decimal at their right edge.
struct Decimal {
    int before = 0, after = 0;
    bool eligible = true, dotted = false;

    void observe(const std::string& s, int size, int pad) {
        if (!eligible || s.empty() || s == "^") {
            return;
        }
        if (s.size() > 128) {
            eligible = false;
            return;
        }
        bool dot = false;
        bool digit = false;
        int lhs = 0;
        int rhs = 0;
        for (size_t i = 0; i < s.size(); ++i) {
            char ch = s[i];
            if (ch == '.' && !dot) {
                dot = dotted = true;
            } else if (ch >= '0' && ch <= '9') {
                digit = true;
            } else if (i || (ch != '+' && ch != '-')) {
                eligible = false;
                return;
            }
            (dot ? rhs : lhs) += advance(Face::roman, ch) * size;
        }
        eligible = digit;
        before = std::max(before, pad + (lhs + 999) / 1000);
        after = std::max(after, pad + (rhs + 999) / 1000);
    }
};

std::vector<Decimal>
decimals(const std::vector<Block>& blocks, size_t first, size_t end, size_t cols, int base) {
    std::vector<Decimal> info(cols);
    for (size_t i = first + 1; i < end; ++i) {
        const auto& b = blocks[i];
        int size = b.appearance.size ? b.appearance.size : std::max(6, base - 1);
        size_t start = 1;
        for (auto& column : info) {
            auto stop = b.text.find('|', start);
            if (stop == b.text.npos) {
                throw std::runtime_error("missing column");
            }
            auto value = b.text.substr(start, stop - start);
            auto lo = value.find_first_not_of(' ');
            if (lo != value.npos) {
                column.observe(value.substr(lo, value.find_last_not_of(' ') - lo + 1),
                               size,
                               std::max(2, size / 3));
            }
            start = stop + 1;
        }
    }
    return info;
}

Row measure(const Block& b,
            const std::vector<int>& edges,
            int base,
            const std::vector<Decimal>& numbers,
            const Fonts& fonts) {
    const bool header = b.role == Role::tableHead;
    const int size = b.appearance.size ? b.appearance.size : std::max(6, base - 1);
    const int pad = std::max(2, size / 3);
    Row row;
    bool populated = false;
    row.height = 2 * pad + size + (size + 3) / 4;
    row.rule = !header && b.component.grid == "rule";
    size_t cursor = 1;
    size_t formula = 0;
    for (size_t col = 0; col + 1 < edges.size(); ++col) {
        const int pitch = edges[col + 1] - edges[col];
        if (pitch < 2 * size) {
            throw std::runtime_error("table column too narrow for target");
        }
        const int room = pitch - 2 * pad;
        auto end = b.text.find('|', cursor);
        if (end == b.text.npos) {
            throw std::runtime_error("missing table cell");
        }
        auto value = b.text.substr(cursor, end - cursor);
        cursor = end + 1;
        auto& cell = row.cells.emplace_back();
        auto begin = value.find_first_not_of(' ');
        if (begin == value.npos) {
            continue;
        }
        Block content{0, value.substr(begin, value.find_last_not_of(' ') - begin + 1)};
        populated = true;
        if (content.text == "^") {
            if (header) {
                throw std::runtime_error("a header cannot continue a body cell");
            }
            cell.span = 0;
            row.joins = true;
            continue;
        }
        for (char c : content.text) {
            if (c == 1) {
                content.formulas.push_back(b.formulas.at(formula++));
            }
        }
        cell.lines = wrap(content, room, size, fonts, header, true);
        cell.height = 2 * pad;
        for (auto& line : cell.lines) {
            int shift = 0;
            auto& num = numbers[col];
            if (!header && num.eligible && num.dotted && num.before + num.after <= pitch &&
                cell.lines.size() == 1) {
                int left = 0;
                for (char c : line.line.text) {
                    if (c == '.') {
                        break;
                    }
                    left += advance(Face::roman, c) * size;
                }
                shift = pitch - pad - num.after - (left + 500) / 1000;
            } else if (col > 0 && line.line.runs.empty()) {
                int measure = 0;
                for (char c : line.line.text) {
                    measure += advance(line.line.face, c) * size;
                }
                shift = std::max(0, room - (measure + 999) / 1000);
            }
            line.line.color = b.appearance.color;
            line.line.x += edges[col] + pad + shift;
            cell.height += line.height;
        }
    }
    if (cursor != b.text.size() || formula != b.formulas.size() || !populated) {
        throw std::runtime_error("empty or inconsistent table row");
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
    int y = top + (height - content) / 2;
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
    for (size_t i = 0; i < rows.size(); ++i) {
        auto& row = rows[i];
        int bottom = offsets[i] + row.height;
        for (size_t c = 0; c < cols; ++c) {
            if (row.cells[c].span) {
                owners[c] = i;
            }
            auto& cell = rows[owners[c]].cells[c];
            if (!row.cells[c].span) {
                if (!i || cell.lines.empty()) {
                    throw std::runtime_error("no body cell above ^");
                }
                ++cell.span;
            }
            // Impose the full cell height only at the bottom of the span.
            if (i + 1 == rows.size() || rows[i + 1].cells[c].span) {
                bottom = std::max(bottom, offsets[owners[c]] + cell.height);
            }
        }
        if (bottom > capacity) {
            throw std::runtime_error("table row group too tall for target");
        }
        offsets.push_back(bottom);
    }
    Box box{{}, offsets.back(), header ? base / 2 : 0, header};
    for (size_t i = 0; i < rows.size(); ++i) {
        const auto& row = rows[i];
        for (auto& cell : row.cells) {
            if (cell.span) {
                place(box, cell, offsets[i], offsets[i + cell.span] - offsets[i]);
            }
        }
        // Draw only the portions of a group rule that do not cross merged cells.
        if (row.rule) {
            size_t start = 0;
            for (size_t c = 0; c < cols; ++c) {
                if (!row.cells[c].span) {
                    rule(box, edges[start], edges[c], offsets[i] + 1, false);
                    start = c + 1;
                }
            }
            rule(box, edges[start], edges.back(), offsets[i] + 1, false);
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
                               const Fonts& fonts) {
    if (first >= end || end > blocks.size() || blocks[first].role != Role::tableHead) {
        throw std::runtime_error("invalid table bounds");
    }
    int minimum = 0;
    for (size_t i = first; i < end; ++i) {
        const int size = blocks[i].appearance.size;
        minimum = std::max(minimum, 2 * (size ? size : std::max(6, base - 1)));
    }
    auto edges = grid::boundaries(blocks[first], width, minimum);
    std::vector<Box> result;
    auto numbers = grid::decimals(blocks, first, end, edges.size() - 1, base);
    std::vector<grid::Row> rows;
    int min_height = 0;
    for (size_t i = first; i < end; ++i) {
        auto row = grid::measure(blocks[i], edges, base, numbers, fonts);
        if (row.joins && i == first + 1) {
            throw std::runtime_error("cannot extend a header into the table body");
        }
        if (!row.joins && !rows.empty()) {
            result.push_back(grid::group(rows, edges, result.empty(), false, base, capacity));
            rows.clear();
            min_height = 0;
        }
        min_height += row.height;
        if (min_height > capacity) {
            throw std::runtime_error("table row group too tall for target");
        }
        rows.push_back(std::move(row));
    }
    result.push_back(grid::group(rows, edges, result.empty(), true, base, capacity));
    return result;
}
