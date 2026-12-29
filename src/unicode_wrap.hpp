#pragma once

// Included inside the typesetter's private namespace. Source indices remain
// UTF-8 byte offsets so links and style ranges survive line and font changes.
namespace cjk {
struct Unit {
  unsigned cp;
  size_t byte;
  int font; // negative indices refer to inline formulae, starting at -1
  int advance;
  Face face;
};

bool discretionary(unsigned cp) { return cp == 0x200b || cp == 0xad; }
bool ideograph(unsigned c) {
  return (c >= 0x2e80 && c <= 0x312f) || (c >= 0x31a0 && c <= 0x31ff) ||
         (c >= 0x3400 && c <= 0x9fff) || (c >= 0xac00 && c <= 0xd7af) ||
         (c >= 0xf900 && c <= 0xfaff) || (c >= 0xff01 && c <= 0xffef) ||
         (c >= 0x20000 && c <= 0x323af);
}

bool opening(unsigned c) {
  return std::u32string_view(U"([{"
                             U"\u2018\u201c\u3008\u300a\u300c\u300e\u3010\u3014"
                             U"\u3016\u3018\u301a\uff08\uff3b\uff5b\uff62")
             .find(c) != std::u32string_view::npos;
}
bool closing(unsigned c) {
  return std::u32string_view(
             U")]}.,!?;:%"
             U"\u2019\u201d\u3001\u3002\u3009\u300b\u300d\u300f\u3011\u3015"
             U"\u3017\u3019\u301b\uff01\uff05\uff09\uff0c\uff0e\uff1a\uff1b"
             U"\uff1f\uff3d\uff5d\uff61\uff63\uff64")
             .find(c) != std::u32string_view::npos;
}
bool attached(unsigned c) {
  return (c >= 0x300 && c <= 0x36f) || (c >= 0x1ab0 && c <= 0x1aff) ||
         (c >= 0x1dc0 && c <= 0x1dff) || (c >= 0x20d0 && c <= 0x20ff) ||
         (c >= 0xfe00 && c <= 0xfe0f) || (c >= 0xfe20 && c <= 0xfe2f) ||
         (c >= 0x1f3fb && c <= 0x1f3ff) || (c >= 0xe0100 && c <= 0xe01ef);
}

// A word/decimal may be split only as an emergency. Avoid separating the
// matched halves of Chinese ellipses and em dashes, even beside Latin text.
bool prohibited(unsigned a, unsigned b) {
  return opening(a) || closing(b) || attached(b) || a == 0x200d ||
         b == 0x200d || a == 0xa0 || b == 0xa0 || a == 0x2060 || b == 0x2060 ||
         (a == b && (a == 0x2014 || a == 0x2026));
}
bool boundary(unsigned a, unsigned b) {
  return ideograph(a) || ideograph(b) || a == 1 || b == 1 || a == '-' ||
         a == '/' || a == 0x2019 || a == 0x201d || b == 0x2018 || b == 0x201c;
}

// Insert a small optical gap at a direct Han/Latin boundary, never across
// explicit spaces. Keep quotes, punctuation pairs and combining marks tight.
bool mixed(unsigned a, unsigned b) {
  auto latin = [](unsigned c) {
    return c == 1 || (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') ||
           (c >= 'a' && c <= 'z');
  };
  auto han = [](unsigned c) {
    return ideograph(c) && c != 0x3000 && !opening(c) && !closing(c);
  };
  return (latin(a) && han(b)) || (han(a) && latin(b));
}
double weight(unsigned a, unsigned b) {
  if (b == ' ' || prohibited(a, b))
    return 0;
  if (a == ' ')
    return 2.5;
  if (mixed(a, b))
    return .5;
  return ideograph(a) && ideograph(b) ? 1. : 0.;
}
bool hangs(unsigned cp) {
  return cp == 0x3001 || cp == 0x3002 || cp == 0xff0c || cp == 0xff1a ||
         cp == 0xff1b;
}

std::vector<Unit> decode_units(const Block &b, Face face,
                               const std::vector<FontResource> &fonts) {
  std::vector<Unit> units;
  size_t span = 0;
  int formula = 0;
  for (size_t pos = 0; pos < b.text.size();) {
    const size_t begin = pos;
    const unsigned cp = next_utf8(b.text, pos);
    if (cp == 1) {
      units.push_back(
          {cp, begin, -1 - formula, b.formulas.at(formula).width, face});
      ++formula;
      continue;
    }
    const auto &spans = b.appearance.spans;
    while (span < spans.size() && size_t(spans[span].end) <= begin)
      ++span;
    const Face current =
        span < spans.size() && size_t(spans[span].start) <= begin
            ? Face(spans[span].face)
            : face;
    if (cp == 0x200b) {
      units.push_back({cp, begin, 0, 0, current});
      continue;
    }
    // Soft hyphens need the real fallback face and width of a visible hyphen.
    const unsigned lookup = cp == 0xad ? '-' : cp;
    bool found = false;
    for (size_t index = 0; index < fonts.size(); ++index) {
      const auto &glyphs = fonts[index].glyphs;
      auto glyph = std::lower_bound(
          glyphs.begin(), glyphs.end(), lookup,
          [](auto &g, unsigned key) { return g.codepoint < key; });
      if (glyph != glyphs.end() && glyph->codepoint == lookup) {
        units.push_back({cp, begin, int(index), glyph->advance, current});
        found = true;
        break;
      }
    }
    if (!found)
      throw std::runtime_error("no embedded glyph for " +
                               b.text.substr(begin, pos - begin));
  }
  return units;
}
} // namespace cjk

std::vector<Box> unicode_wrap(const Block &b, int width, int base, int size,
                              Face face, bool centered, bool ref,
                              const std::vector<FontResource> &fonts,
                              bool singleLine = false) {
  const auto units = cjk::decode_units(b, face, fonts);
  const bool code = b.component.style == NodeStyle::code;
  const size_t count = units.size();
  std::vector<Box> rows;
  size_t link = 0;
  for (size_t start = 0; start < count;) {
    if ((!code && units[start].cp == ' ') ||
        cjk::discretionary(units[start].cp)) {
      ++start;
      continue;
    }
    int inset = ref && !rows.empty() ? base : 0;

    if (rows.empty() && !centered && !code)
      inset = std::min(b.appearance.firstIndent, std::max(0, width - 2 * size));
    const double limit = width - inset;
    const bool justify = !code && !centered && !ref && !b.level;
    auto tracking = [&](size_t i) {
      return i > start && !code && cjk::mixed(units[i - 1].cp, units[i].cp)
                 ? size * .1
                 : 0.;
    };
    auto measure = [&](size_t i) {
      const auto &u = units[i];
      double w = u.advance * (size / 1000.);
      return u.font < 0 ? std::min(limit, w) : w;
    };
    size_t scan = start, visible = start, preferred = start, fallback = start;
    double used = 0;
    for (; scan < count; ++scan) {
      const auto cp = units[scan].cp;
      if (cjk::discretionary(cp))
        continue;
      if (!code && cp == ' ') {
        used += measure(scan);
        continue;
      }
      if (visible > start) {
        const auto prev = units[visible - 1].cp;
        const bool fitsHyphen = units[scan - 1].cp != 0xad ||
                                used + measure(scan - 1) <= limit + 1e-7;
        if (fitsHyphen && (code || !cjk::prohibited(prev, cp))) {
          fallback = scan;
          if (visible < scan || cjk::boundary(prev, cp) || prev == ' ')
            preferred = scan;
        }
      }
      used += tracking(scan) + measure(scan);
      // Allow a fraction of a terminal punctuation's blank side bearing
      // outside the measure, without changing the ink position or advance.
      double hang = justify && width >= 8 * size && cjk::hangs(cp)
                        ? std::min(size * .35, measure(scan) * .4)
                        : 0.;
      if (used > limit + hang + 1e-7)
        break;
      visible = scan + 1;
    }
    if (singleLine && scan < count)
      return {};
    if (scan == start)
      throw std::runtime_error("column too narrow for a Unicode character");
    size_t next = scan;
    if (scan < count) {
      if (preferred > start)
        next = preferred;
      else if (fallback > start)
        next = fallback;
    }
    // Avoid leaving a lone Han character (possibly followed by a stop)
    // on a line of its own. Only borrow a legal adjacent CJK break.
    if (justify && next >= start + 5 && next < count && count - next <= 2 &&
        (next + 1 == count || cjk::closing(units.back().cp)) &&
        cjk::ideograph(units[next].cp) &&
        cjk::ideograph(units[next - 1].cp) &&
        !cjk::closing(units[next - 1].cp) &&
        !cjk::prohibited(units[next - 2].cp, units[next - 1].cp) &&
        cjk::boundary(units[next - 2].cp, units[next - 1].cp) &&
        measure(next - 1) + measure(next) +
                (next + 1 < count ? measure(next + 1) : 0.) <= width)
      --next;
    size_t end = next;
    if (!code)
      while (end > start && units[end - 1].cp == ' ')
        --end;
    auto hidden = [&](size_t i) {
      if (!cjk::discretionary(units[i].cp))
        return false;
      return !(units[i].cp == 0xad && i + 1 == next && next < count &&
               (next == preferred || next == fallback));
    };
    used = 0;
    double elasticity = 0;
    for (size_t i = start; i < end; ++i) {
      if (hidden(i))
        continue;
      used += tracking(i) + measure(i);
      if (i > start)
        elasticity += cjk::weight(units[i - 1].cp, units[i].cp);
    }
    // Keep the last line ragged. Avoid exaggerated gaps in short columns,
    // and use actual glyph offsets instead of PDF word-space adjustments.
    double stretch = 0;
    if (justify && next < count && elasticity > 0 && limit > used)
      stretch = std::min(size * .10, (limit - used) / elasticity);
    if (centered)
      inset += std::max(0, int((limit - used) / 2));
    auto offset = [&](size_t i) {
      return i < count ? units[i].byte : b.text.size();
    };
    Line line{inset, 0, size, {}, face};
    line.text.reserve(offset(end) - offset(start));
    int up = size, down = (size + 3) / 4;
    double x = 0;
    size_t active = b.links.size();
    for (size_t i = start; i < end; ++i) {
      const auto &u = units[i];
      if (hidden(i))
        continue;
      const std::string_view literal =
          u.cp == 0xad
              ? std::string_view("-")
              : std::string_view(b.text).substr(u.byte, offset(i + 1) - u.byte);
      line.text.append(literal);
      const double dx =
          tracking(i) + (i > start && stretch
                             ? stretch * cjk::weight(units[i - 1].cp, u.cp)
                             : 0.);
      x += dx;
      const double w = measure(i);
      if (u.font < 0) {
        auto &f = b.formulas.at(-1 - u.font);
        const double scale = w / f.width;
        line.runs.push_back({x, scale, f.paths});
        up = std::max(up, int(std::ceil(scale * f.ascent)) + 1);
        down = std::max(down, int(std::ceil(scale * f.descent)) + 1);
      } else {
        if (dx != 0 || line.runs.empty() || line.runs.back().font != u.font ||
            line.runs.back().face != int(u.face))
          line.runs.push_back({x, 0, {}, int(u.face), u.font});
        line.runs.back().content.append(literal);
      }
      while (link < b.links.size() && size_t(b.links[link].end) <= u.byte)
        ++link;
      if (link < b.links.size() && u.byte >= size_t(b.links[link].start)) {
        if (active != link) {
          line.links.push_back({x, x, b.links[link].target});
          active = link;
        }
        line.links.back().right = x + w;
      }
      x += w;
    }
    const int gap = code || !rows.empty() ? 0 : (b.level ? base : base / 2);
    rows.push_back({std::move(line), up + down, gap, b.level != 0, up - size});
    start = next;
  }
  if (rows.size() > 1 && !code) {
    rows.front().avoidAfter = true;
    rows[rows.size() - 2].avoidAfter = true;
  }
  return rows;
}
