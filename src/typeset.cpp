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
struct Row {
  Line line;
  int height;
  int gap;
  bool avoidAfter;
  int rise = 0;
};

std::vector<Row> wrap(const Block &b, int width, int base) {
  const bool centered =
      b.level == 1 || b.role == Role::author || b.role == Role::affiliation;
  const bool ref = b.role == Role::reference;
  const auto face = b.level ? Face::bold
                    : (b.role == Role::affiliation || b.role == Role::keywords)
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
  const int height = size + (size + 3) / 4;
  std::vector<Row> rows;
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
    double scale = std::min(size / 1000., double(available) / f.width);
    int up = static_cast<int>(std::ceil(scale * f.ascent));
    int down = static_cast<int>(std::ceil(scale * f.descent));
    Line line{0, 0, size, "", face};
    double left =
        std::min((width - scale * f.width) / 2, (available - scale * f.width));
    line.runs.push_back({left, scale, f.paths});
    if (!label.empty())
      line.runs.push_back({double(width - labelWidth), 0, label});
    int rise = std::max(size, up) + size / 4;
    rows.push_back({std::move(line), rise + std::max(down, size / 4) + size / 4,
                    base / 2, false, rise - size});
    return rows;
  }
  size_t formulaIndex = 0;
  for (size_t start = 0; start < text.size();) {
    int inset = ref && start ? base : 0;
    int limit = (width - inset) * 1000;
    int used = 0;
    size_t end = start, space = start;
    size_t probe = formulaIndex;
    while (end < text.size()) {
      int next =
          used + (text[end] == 1
                      ? std::min(limit, size * b.formulas.at(probe++).width)
                      : size * advance(face, text[end]));
      if (next > limit)
        break;
      if (text[end] == ' ')
        space = end;
      used = next;
      ++end;
    }
    if (end == start)
      throw std::runtime_error("article column too narrow");
    if (end < text.size() && text[end] != ' ' && space > start)
      end = space;
    auto s = text.substr(start, end - start);
    while (!s.empty() && s.back() == ' ')
      s.pop_back();
    start = end;
    while (start < text.size() && text[start] == ' ')
      ++start;
    if (s.empty())
      continue;
    used = 0;
    probe = formulaIndex;
    for (char c : s)
      used += c == 1 ? std::min(limit, size * b.formulas.at(probe++).width)
                     : size * advance(face, c);
    auto spaces = std::count(s.begin(), s.end(), ' ');
    double extra = 0;
    if (!centered && !b.level && !ref && start < text.size() && spaces) {
      double stretch = (limit - used) / (1000.0 * spaces);
      if (stretch <= size * 0.35)
        extra = stretch;
    }
    if (centered)
      inset = (limit - used) / 2000;
    int gap = rows.empty() ? (b.level ? base : base / 2) : 0;
    if (probe != formulaIndex) {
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
          while (i < s.size() && s[i] != 1) {
            x += advance(face, s[i]) * size / 1000. + (s[i] == ' ' ? extra : 0);
            ++i;
          }
          line.runs.push_back({origin, 0, s.substr(first, i - first)});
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

// Greedily fill one column, backtracking to the latest legal break.
size_t fit(const std::vector<Row> &rows, size_t start, int capacity,
           bool force) {
  size_t end = start, legal = start;
  while (end < rows.size()) {
    auto &r = rows[end];
    capacity -= r.height + (end == start ? 0 : r.gap);
    if (capacity < 0)
      break;
    if (!r.avoidAfter)
      legal = end + 1;
    ++end;
  }
  if (end == rows.size())
    return end;
  return legal == start && force ? end : legal;
}
void place(std::vector<Line> &page, const std::vector<Row> &rows, size_t first,
           size_t end, int x, int y) {
  for (auto i = first; i < end; i++) {
    auto &r = rows[i];
    if (i != first)
      y += r.gap;
    auto line = r.line;
    line.x += x;
    line.y = y + line.size + r.rise;
    page.push_back(std::move(line));
    y += r.height;
  }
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
  std::vector<Row> body;
  for (auto &b : doc.blocks) {
    bool front =
        b.level == 1 || (b.role != Role::normal && b.role != Role::reference);
    auto rows = wrap(b, front ? full : width, base);
    if (!front) {
      for (auto &row : rows)
        body.push_back(std::move(row));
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
      row.line.x += m;
      row.line.y = top + row.line.size + row.rise;
      result.pages.back().push_back(std::move(row.line));
      top += row.height;
    }
  }
  top += base;
  size_t at = 0;
  while (at < body.size()) {
    int capacity = bottom - top;
    if (top != m && fit(body, at, capacity, false) == at) {
      result.pages.emplace_back();
      top = m;
      continue;
    }
    auto fits = [&](int height) {
      auto pos = at;
      for (int c = 0; c < p.columns && pos < body.size(); ++c)
        pos = fit(body, pos, height, false);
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
      auto end = fit(body, at, capacity, true);
      if (end == at)
        throw std::runtime_error("article content does not fit");
      place(result.pages.back(), body, at, end, m + c * (width + 16), top);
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
