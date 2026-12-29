#include "boxes.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <typiset/typiset.hpp>

namespace typiset {
namespace {
// PDF base fonts, ASCII advance widths in thousandths of an em.
// Rows correspond to Times Roman, Bold and Italic in WinAnsi encoding.
constexpr int widths[3][95] = {
    {250, 333, 408, 500, 500, 833, 778, 180, 333, 333, 500, 564, 250, 333,
     250, 278, 500, 500, 500, 500, 500, 500, 500, 500, 500, 500, 278, 278,
     564, 564, 564, 444, 921, 722, 667, 667, 722, 611, 556, 722, 722, 333,
     389, 722, 611, 889, 722, 722, 556, 722, 667, 556, 611, 722, 722, 944,
     722, 722, 611, 333, 278, 333, 469, 500, 333, 444, 500, 444, 500, 444,
     333, 500, 500, 278, 278, 500, 278, 778, 500, 500, 500, 500, 333, 389,
     278, 500, 500, 722, 500, 500, 444, 480, 200, 480, 541},
    {250, 333, 555, 500, 500, 1000, 833, 278, 333, 333, 500, 570, 250, 333,
     250, 278, 500, 500, 500, 500,  500, 500, 500, 500, 500, 500, 333, 333,
     570, 570, 570, 500, 930, 722,  667, 722, 722, 667, 611, 778, 778, 389,
     500, 778, 667, 944, 722, 778,  611, 778, 722, 556, 667, 722, 722, 1000,
     722, 722, 667, 333, 278, 333,  581, 500, 333, 500, 556, 444, 556, 444,
     333, 500, 556, 278, 333, 556,  278, 833, 556, 500, 556, 556, 444, 389,
     333, 556, 500, 722, 500, 500,  444, 394, 220, 394, 520},
    {250, 333, 420, 500, 500, 833, 778, 214, 333, 333, 500, 675, 250, 333,
     250, 278, 500, 500, 500, 500, 500, 500, 500, 500, 500, 500, 333, 333,
     675, 675, 675, 500, 920, 611, 611, 667, 722, 611, 611, 722, 722, 333,
     444, 667, 556, 833, 667, 722, 611, 722, 611, 500, 556, 722, 611, 833,
     611, 556, 556, 389, 278, 389, 422, 500, 333, 500, 500, 444, 500, 444,
     278, 500, 500, 278, 278, 444, 278, 722, 500, 500, 500, 500, 389, 389,
     278, 500, 444, 667, 444, 444, 389, 400, 275, 400, 541}};
int advance(Face face, char c) {
  return widths[static_cast<int>(face) - 1][c - 32];
}
using namespace flow;
std::vector<Box> wrap(const Block &b, int width, int base, bool bold = false) {
  const bool centered =
      b.level == 1 || b.role == Role::author || b.role == Role::affiliation;
  const bool ref = b.role == Role::reference;
  const auto face =
      b.appearance.face ? Face(b.appearance.face)
      : (bold || b.level || b.component.style == NodeStyle::heading)
          ? Face::bold
      : (b.component.style == NodeStyle::emphasis ||
         b.role == Role::affiliation || b.role == Role::keywords)
          ? Face::italic
          : Face::roman;
  int size = base;
  if (b.level == 1)
    size = 2 * base;
  else if (b.level == 2)
    size += base / 3;
  else if (b.level || b.role == Role::author)
    size += base / 6;
  else if (ref || b.role == Role::affiliation)
    size = std::max(6, base - 1);
  if (b.appearance.size)
    size = b.appearance.size;
  const int height = size + (size + 3) / 4;
  std::vector<Box> rows;
  auto &text = b.text;
  if (!b.formulas.empty() && b.formulas.front().display) {
    const auto &f = b.formulas.front();
    auto label = f.number ? "(" + std::to_string(f.number) + ")" : "";
    int labelWidth = 0;
    for (char c : label)
      labelWidth += advance(face, c) * size;
    labelWidth = (labelWidth + 999) / 1000;
    int available = width - (label.empty() ? 0 : labelWidth + size);
    if (available <= 0)
      throw std::runtime_error("no room for equation number");
    auto cuts = flow::split(f, available, size);
    for (size_t i = 1; i < cuts.size(); i++) {
      auto prev = cuts[i - 1], end = cuts[i];
      int span = end.x - prev.x;
      double scale = std::min(size / 1000., double(available) / span);
      int up = static_cast<int>(std::ceil(scale * f.ascent));
      int down = static_cast<int>(std::ceil(scale * f.descent));
      Line line{0, 0, size, "", face};
      double left =
          std::min((width - scale * span) / 2, available - scale * span);
      line.runs.push_back(
          {left - scale * prev.x, scale,
           f.paths.substr(prev.offset, end.offset - prev.offset)});
      if (i + 1 == cuts.size() && !label.empty())
        line.runs.push_back({double(width - labelWidth), 0, label});
      int rise = std::max(size, up) + size / 4;
      rows.push_back({std::move(line),
                      rise + std::max(down, size / 4) + size / 4,
                      i == 1 ? base / 2 : 0, i + 1 < cuts.size(), rise - size});
    }
    return rows;
  }
  std::vector<Face> faces;
  if (!b.appearance.spans.empty()) {
    faces.assign(text.size(), face);
    for (auto span : b.appearance.spans)
      std::fill(faces.begin() + span.start, faces.begin() + span.end,
                Face(span.face));
  }
  auto at = [&](size_t pos) { return faces.empty() ? face : faces[pos]; };
  size_t formulaIndex = 0;
  for (size_t start = 0; start < text.size();) {
    int inset = ref && start ? base : 0;
    int limit = (width - inset) * 1000;
    HBox h{limit};
    const Glue glue{advance(face, ' ') * size, size * 350, size * 60};
    size_t end = start, space = start;
    size_t probe = formulaIndex;
    while (end < text.size()) {
      const auto c = text[end];
      Atom atom{c == 1 ? std::min(limit, size * b.formulas.at(probe++).width)
                : c == ' ' ? glue.natural
                           : size * advance(at(end), c),
                c == ' '};
      if (!h.append(atom))
        break;
      if (atom.space)
        space = end;
      ++end;
    }
    if (end == start)
      throw std::runtime_error("article column too narrow");
    if (end < text.size() && text[end] != ' ' && space > start)
      end = space;
    size_t offset = start;
    auto s = text.substr(start, end - start);
    while (!s.empty() && s.back() == ' ')
      s.pop_back();
    start = end;
    while (start < text.size() && text[start] == ' ')
      ++start;
    if (s.empty())
      continue;
    int used = 0;
    probe = formulaIndex;
    size_t cursor = offset;
    for (char c : s) {
      used += c == 1 ? std::min(limit, size * b.formulas.at(probe++).width)
                     : size * advance(at(cursor), c);
      ++cursor;
    }
    auto spaces = std::count(s.begin(), s.end(), ' ');
    double extra = 0;
    if (!centered && !b.level && !ref && start < text.size() && spaces) {
      extra = glue.adjustment(limit - used, static_cast<int>(spaces));
    }
    if (centered)
      inset = (limit - used) / 2000;
    int gap = rows.empty() ? (b.level ? base : base / 2) : 0;
    if (!faces.empty() || probe != formulaIndex) {
      Line line{inset, 0, size, "", face, extra};
      double x = 0;
      int up = size, down = height - size;
      for (size_t i = 0; i < s.size();) {
        if (s[i] == 1) {
          auto &f = b.formulas.at(formulaIndex++);
          double scale = std::min(size / 1000., limit / (1000. * f.width));
          line.runs.push_back({x, scale, f.paths});
          x += scale * f.width;
          up = std::max(up, static_cast<int>(std::ceil(scale * f.ascent)) + 1);
          down = std::max(down,
                          static_cast<int>(std::ceil(scale * f.descent)) + 1);
          ++i;
        } else {
          auto first = i;
          auto origin = x;
          auto current = at(offset + i);
          while (i < s.size() && s[i] != 1 && at(offset + i) == current) {
            x += advance(current, s[i]) * size / 1000. +
                 (s[i] == ' ' ? extra : 0);
            ++i;
          }
          line.runs.push_back(
              {origin, 0, s.substr(first, i - first), int(current)});
        }
      }
      rows.push_back(
          {std::move(line), up + down, gap, b.level != 0, up - size});
      continue;
    }
    rows.push_back({{inset, 0, size, std::move(s), face, extra},
                    height,
                    gap,
                    b.level != 0});
  }
  // Avoid leaving a single line at either end of a split paragraph.
  if (rows.size() > 1) {
    rows.front().avoidAfter = true;
    rows[rows.size() - 2].avoidAfter = true;
  }
  return rows;
}

// Cells use the same paragraph and inline-math layout as the body.
// The grid row stays together at a column boundary.
Box grid_row(const Block &b, int width, int base) {
  const bool header = b.role == Role::tableHead;
  int n = static_cast<int>(std::count(b.text.begin(), b.text.end(), '|')) - 1;
  int pitch = width / n;
  int size = std::max(6, base - 1);
  if (pitch < 2 * size)
    throw std::runtime_error("table columns too narrow for target");
  int padding = std::max(2, size / 3);
  Box row{{}, 0, header ? base / 2 : 0, header};
  size_t cursor = 1, formula = 0;
  for (int col = 0; col < n; col++) {
    auto end = b.text.find('|', cursor);
    auto value = b.text.substr(cursor, end - cursor);
    cursor = end + 1;
    auto begin = value.find_first_not_of(' ');
    if (begin == std::string::npos)
      continue;
    Block cell{0, value.substr(begin, value.find_last_not_of(' ') - begin + 1)};
    for (char c : cell.text)
      if (c == 1)
        cell.formulas.push_back(b.formulas.at(formula++));
    int y = padding;
    for (auto &line : wrap(cell, pitch - padding * 2, size, header)) {
      line.place(row.children, padding + pitch * col, y);
      y += line.height;
    }
    row.height = std::max(row.height, y + padding);
  }
  if (row.children.empty())
    throw std::runtime_error("empty table row");
  auto rule = [&](int y) {
    Line l{0, y, base, "", Face::roman};
    auto x = std::to_string(width * 100);
    l.runs.push_back({0, .01, "0 0 m " + x + " 0 l " + x + " 45 l 0 45 l h f"});
    row.children.push_back(std::move(l));
  };
  if (header)
    rule(1);
  rule(row.height);
  return row;
}

std::vector<Box> block_boxes(const Block &b, int width, int base,
                             int capacity) {
  if (b.role == Role::tableRow || b.role == Role::tableHead)
    return {grid_row(b, width, base)};
  if (b.role != Role::figure) {
    int dx =
        std::min(width / 3, b.component.indent * base + b.appearance.inset);
    auto rows = wrap(b, width - dx, base);
    for (auto &row : rows) {
      row.line.x += dx;
      if (b.component.style == NodeStyle::heading)
        row.avoidAfter = true;
    }
    if (!rows.empty() && b.component.style == NodeStyle::heading)
      rows.front().gap = base;
    return rows;
  }
  Box box{{}, 0, base / 2, false};
  auto caption = wrap(b, width, std::max(6, base - 1));
  int reserved = base / 2;
  for (auto &line : caption)
    reserved += line.height;
  if (reserved >= capacity)
    throw std::runtime_error("figure caption too tall");
  auto &img = b.image;
  auto scale = std::min(double(width) / img.width,
                        double(capacity - reserved) / img.height);
  Line item{0, 0, base, ""};
  item.image = img;
  item.drawWidth = std::max(1, int(img.width * scale));
  item.drawHeight = std::max(1, int(img.height * scale));
  item.x = (width - item.drawWidth) / 2;
  box.height = item.drawHeight + base / 2;
  box.children.push_back(std::move(item));
  for (auto &line : caption) {
    line.place(box.children, 0, box.height);
    box.height += line.height;
  }
  std::vector<Box> out;
  out.push_back(std::move(box));
  return out;
}

} // namespace
Layout typeset(const Document &doc, Profile p) {
  auto [w, h] = p.target;
  int base = p.size, m = p.margin, full = w - 2 * m,
      width = (full - 16 * (p.columns - 1)) / p.columns;
  int bottom = h - std::max(m, base * 2);
  if (bottom - m < base * 3)
    throw std::runtime_error("article page too short");
  Layout result{p.target, {{}}};
  int top = m;
  flow::VBox body;
  for (auto &b : doc.blocks) {
    bool front =
        b.level == 1 || (b.role > Role::normal && b.role < Role::reference);
    auto rows = block_boxes(b, front ? full : width, base, bottom - m);
    if (!front) {
      for (auto &row : rows)
        body.append(std::move(row));
      continue;
    }
    for (auto &row : rows) {
      if (row.height > bottom - m)
        throw std::runtime_error("front matter too tall");
      if (top != m)
        top += row.gap;
      if (top + row.height > bottom) {
        result.pages.emplace_back();
        top = m;
      }
      row.place(result.pages.back(), m, top);
      top += row.height;
    }
  }
  top += base;
  size_t at = 0;
  while (at < body.size()) {
    int capacity = bottom - top;
    if (top != m && body.fit(at, capacity, false) == at) {
      result.pages.emplace_back();
      top = m;
      continue;
    }
    auto fits = [&](int height) {
      auto pos = at;
      for (int c = 0; c < p.columns && pos < body.size(); ++c)
        pos = body.fit(pos, height, false);
      return pos == body.size();
    };
    // Minimize the height of the last page's columns without relaxing keeps.
    if (p.columns > 1 && fits(capacity)) {
      int low = 0;
      while (low < capacity) {
        int mid = (low + capacity) / 2;
        if (fits(mid))
          capacity = mid;
        else
          low = mid + 1;
      }
    }
    for (int c = 0; c < p.columns && at < body.size(); ++c) {
      auto end = body.fit(at, capacity, true);
      if (end == at)
        throw std::runtime_error("article content does not fit");
      body.place(result.pages.back(), at, end, m + c * (width + 16), top);
      at = end;
    }
    if (at < body.size()) {
      result.pages.emplace_back();
      top = m;
    }
  }
  int number = 0;
  for (auto &page : result.pages) {
    auto label = std::to_string(++number);
    int size = std::max(6, base - 2);
    page.push_back({(w - static_cast<int>(label.size()) * size / 2) / 2,
                    h - std::max(base / 2, m / 2), size, label, Face::roman});
  }
  return result;
}
} // namespace typiset
