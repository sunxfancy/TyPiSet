#pragma once

// Included after wrap() in the typesetter's private namespace.
namespace grid {
struct Cell {
  std::vector<Box> lines;
  int height = 0;
};

struct Row {
  std::vector<Cell> cells;
  int height = 0;
  bool rule = false;
};

// The outer rules are heavier than the header and group separators.
void rule(Box &box, int left, int right, int y, bool heavy) {
  if (left >= right)
    return;
  Line line{left, y, 1, "", Face::roman};
  auto length = std::to_string((right - left) * 100);
  auto thickness = heavy ? "85" : "45";
  line.runs.push_back({0, .01,
                       "0 0 m " + length + " 0 l " + length + " " + thickness +
                           " l 0 " + thickness + " l h f"});
  box.children.push_back(std::move(line));
}

std::vector<int> boundaries(const Block &header, int width) {
  int cols = int(std::count(header.text.begin(), header.text.end(), '|')) - 1;
  if (cols < 2 || cols > 16)
    throw std::runtime_error("invalid table column count");
  // Positive lengths are fixed in points. Negative lengths encode weights.
  std::vector<int> sizes(cols, -1);
  int fixed = 0, weights = 0;
  const auto &spec = header.component.grid;
  size_t begin = 0;
  for (int i = 0; i < cols; ++i) {
    if (!spec.empty()) {
      auto end = spec.find(',', begin);
      if ((end == spec.npos) != (i == cols - 1))
        throw std::runtime_error("table width count mismatch");
      auto token = spec.substr(begin, end - begin);
      bool flex = token.ends_with('*');
      if (flex)
        token.pop_back();
      if (flex && token.empty())
        token = "1";
      if (token.empty() || token.size() > 4 ||
          token.find_first_not_of("0123456789") != token.npos)
        throw std::runtime_error("expected 1..9999 pt or a column weight");
      int n = std::stoi(token);
      if (!n)
        throw std::runtime_error("zero table column width");
      sizes[i] = flex ? -n : n;
      if (end != spec.npos)
        begin = end + 1;
    }
    if (sizes[i] < 0)
      weights -= sizes[i];
    else
      fixed += sizes[i];
  }
  if (fixed > width)
    throw std::runtime_error("fixed columns exceed target width");
  // Round cumulative shares to avoid leaking points across many columns.
  std::vector<int> edges{0};
  int absolute = 0;
  long long share = 0;
  for (int size : sizes) {
    if (size > 0)
      absolute += size;
    else
      share -= size;
    int variable = weights ? int((width - fixed) * share / weights) : 0;
    edges.push_back(absolute + variable);
  }
  return edges;
}

Row measure(const Block &b, const std::vector<int> &edges, int base) {
  const bool header = b.role == Role::tableHead;
  const int size =
      b.appearance.size ? b.appearance.size : std::max(6, base - 1);
  const int pad = std::max(2, size / 3);
  Row row;
  row.rule = !header && b.component.grid == "rule";
  size_t cursor = 1, formula = 0;
  for (size_t col = 0; col + 1 < edges.size(); ++col) {
    const int pitch = edges[col + 1] - edges[col];
    if (pitch < 2 * size)
      throw std::runtime_error("table column too narrow for target");
    const int room = pitch - 2 * pad;
    auto end = b.text.find('|', cursor);
    if (end == b.text.npos)
      throw std::runtime_error("missing table cell");
    auto value = b.text.substr(cursor, end - cursor);
    cursor = end + 1;
    auto &cell = row.cells.emplace_back();
    auto begin = value.find_first_not_of(' ');
    if (begin == value.npos)
      continue;
    Block content{0,
                  value.substr(begin, value.find_last_not_of(' ') - begin + 1)};
    for (char c : content.text)
      if (c == 1)
        content.formulas.push_back(b.formulas.at(formula++));
    cell.lines = wrap(content, room, size, header);
    cell.height = 2 * pad;
    for (auto &line : cell.lines) {
      int shift = 0;
      if (col > 0 && line.line.runs.empty()) {
        int measure = 0;
        for (char c : line.line.text)
          measure += advance(line.line.face, c) * size;
        shift = std::max(0, room - (measure + 999) / 1000);
      }
      line.line.x += edges[col] + pad + shift;
      cell.height += line.height;
    }
    row.height = std::max(row.height, cell.height);
  }
  if (cursor != b.text.size() || formula != b.formulas.size() || !row.height)
    throw std::runtime_error("empty or inconsistent table row");
  return row;
}

void place(Box &box, const Cell &cell, int top, int height) {
  if (cell.lines.empty())
    return;
  int content = 0;
  for (auto &line : cell.lines)
    content += line.height;
  int y = top + (height - content) / 2;
  for (auto &line : cell.lines) {
    line.place(box.children, 0, y);
    y += line.height;
  }
}
} // namespace grid

std::vector<Box> advanced_grid(const std::vector<Block> &blocks, size_t first,
                               size_t end, int width, int base, int capacity) {
  if (first >= end || end > blocks.size() ||
      blocks[first].role != Role::tableHead)
    throw std::runtime_error("invalid table bounds");
  auto edges = grid::boundaries(blocks[first], width);
  std::vector<Box> result;
  for (size_t i = first; i < end; ++i) {
    bool header = i == first;
    auto row = grid::measure(blocks[i], edges, base);
    if (row.height > capacity)
      throw std::runtime_error("table row too tall for target");
    Box box{{}, row.height, header ? base / 2 : 0, header};
    for (auto &cell : row.cells)
      grid::place(box, cell, 0, row.height);
    if (header || row.rule)
      grid::rule(box, 0, edges.back(), 1, header);
    if (header || i + 1 == end)
      grid::rule(box, 0, edges.back(), box.height, !header);
    result.push_back(std::move(box));
  }
  return result;
}
