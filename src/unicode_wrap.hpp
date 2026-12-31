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
    unsigned level = 0;
    std::vector<ShapedGlyph> glyphs;
};

// Plan justified Latin paragraphs over shaped clusters. Spaces may shrink by
// at most one third. A discretionary hyphen costs ink only at a chosen break.
inline std::vector<size_t> justified_breaks(const std::vector<Unit>& units,
                                             int first, int rest, int size, int expansion,
                                             const ParagraphTail& tail, std::string_view text) {
    struct Stop {
        size_t end;
        long long width;
        int spaces;
        double cost;
        size_t previous;
        bool hyphen;
        bool shortTail = false;
    };
    constexpr double infinity = 1e30;
    std::vector<Stop> stops{{0, 0, 0, 0, 0, false}};
    long long width = 0;
    int spaces = 0, space = 0;
    size_t probes = 0;
    for (size_t i = 0; i < units.size(); ++i) {
        const auto& u = units[i];
        const bool last = i + 1 == units.size();
        const bool soft = u.cp == 0xad;
        if ((u.cp > 0x024f && u.cp != 0x2019) || u.advance < 0 || u.advance > 1000000)
            return {};
        if (u.cp == ' ') {
            if (!i || last || units[i - 1].cp == ' ' || !u.advance ||
                (spaces && space != u.advance * size))
                return {};
            ++spaces;
            space = u.advance * size;
        }
        if (!soft)
            width += u.advance * size;
        if (!last && !soft && u.cp != ' ' && u.cp != '-')
            continue;
        if (stops.size() > 4096)
            return {};
        Stop best{i + 1, width, spaces, infinity, 0, soft || u.cp == '-'};
        const auto ink = width + (soft ? u.advance * size : 0) - (u.cp == ' ' ? space : 0);
        for (size_t j = stops.size(); j-- > 0;) {
            if (++probes > 200000)
                return {};
            const auto& prev = stops[j];
            const auto measure = (j ? rest : first) * 1000LL;
            const auto slack = measure - (ink - prev.width);
            const int gaps = spaces - prev.spaces - (u.cp == ' ');
            const double glue = double(gaps) * space;
            // Estimate the same horizontal compression used when placing
            // shaped runs. Word glue can shrink after glyph compression.
            const double compression = (ink - prev.width) * (expansion / 1000.);
            const double shrink = glue / 3 + compression;
            if (slack < -shrink) {
                if (j && ink - prev.width > std::max(first, rest) * 1000LL + shrink)
                    break;
                continue;
            }
            if (prev.cost == infinity || ink <= prev.width)
                continue;
            double ratio = slack / std::max(1., slack < 0 ? shrink : glue / 2);
            if (last && slack >= 0)
                ratio = 0;
            const auto badness = std::min(10000., 100 * std::pow(std::abs(ratio), 3));
            double cost = prev.cost + (10 + badness) * (10 + badness);
            if (best.hyphen)
                cost += 2500 + (prev.hyphen ? 10000 : 0);
            if (last && j && !gaps)
                cost += 2500;
            const bool short_tail = last && j &&
                tail.too_short(text.substr(units[prev.end].byte), ink - prev.width, measure);
            if (best.cost == infinity || (short_tail != best.shortTail ? !short_tail : cost < best.cost)) {
                best.shortTail = short_tail;
                best.cost = cost;
                best.previous = j;
            }
        }
        stops.push_back(best);
    }
    if (stops.back().cost == infinity)
        return {};
    std::vector<size_t> ends;
    for (size_t i = stops.size() - 1; i; i = stops[i].previous)
        ends.push_back(stops[i].end);
    std::reverse(ends.begin(), ends.end());
    return ends;
}

bool discretionary(unsigned cp) {
    return cp == 0x200b || cp == 0xad;
}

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
    return std::u32string_view(U")]}.,!?;:%"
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
    return opening(a) || closing(b) || attached(b) || a == 0x200d || b == 0x200d || a == 0xa0 ||
           b == 0xa0 || a == 0x2060 || b == 0x2060 || (a == b && (a == 0x2014 || a == 0x2026));
}

bool boundary(unsigned a, unsigned b) {
    return ideograph(a) || ideograph(b) || a == 1 || b == 1 || separator_break(a, b) ||
           ((a == '-' || a == '/') && b > 127) || a == 0x2019 || a == 0x201d || b == 0x2018 ||
           b == 0x201c;
}

// Insert a small optical gap at a direct Han/Latin boundary, never across
// explicit spaces. Keep quotes, punctuation pairs and combining marks tight.
bool mixed(unsigned a, unsigned b) {
    auto latin = [](unsigned c) {
        return c == 1 || (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
    };
    auto han = [](unsigned c) {
        return ideograph(c) && c != 0x3000 && !opening(c) && !closing(c);
    };
    return (latin(a) && han(b)) || (han(a) && latin(b));
}

double weight(unsigned a, unsigned b) {
    if (b == ' ' || prohibited(a, b)) {
        return 0;
    }
    if (a == ' ') {
        return 2.5;
    }
    if (mixed(a, b)) {
        return .5;
    }
    return ideograph(a) && ideograph(b) ? 1. : 0.;
}

bool hangs(unsigned cp) {
    return cp == 0x3001 || cp == 0x3002 || cp == 0xff0c || cp == 0xff1a || cp == 0xff1b ||
           cp == '.' || cp == ',' || cp == ';' || cp == ':' || cp == '-' || cp == '\'' ||
           cp == '"' || cp == 0x2010 || cp == 0x2013 || cp == 0x2014 || cp == 0x2019 ||
           cp == 0x201d;
}

// Character protrusion as a fraction of glyph width. `auto` (350) is 1.0.
double hang_amount(unsigned cp, double width, int protrude, bool left) {
    if (protrude <= 0 || width <= 0) {
        return 0;
    }
    double factor = 0.22;
    if (cp == 'T' || cp == 'V' || cp == 'W' || cp == 'Y' || cp == 'A') {
        factor = left ? 0.55 : 0.32;
    } else if (cp == 'L' && !left) {
        factor = 0.42;
    } else if (hangs(cp) || cp == 0x2018 || cp == 0x201c || cp == 0x00ab || cp == 0x00bb) {
        factor = 0.75;
    } else if (left && (cp == 'E' || cp == 'F' || cp == 'P' || cp == 'C')) {
        factor = 0.38;
    } else if (cp == 'o' || cp == 'e' || cp == 'c' || cp == 's' || cp == 'a') {
        factor = 0.45;
    }
    return std::min(1.4, width * factor * (protrude / 350.0));
}

int extra_rule(const Appearance& style, int property, int fallback = 0) {
    int value = fallback;
    for (const auto& rule : style.rules) {
        if (static_cast<int>(rule.declaration.property) == property) {
            value = rule.declaration.value;
        }
    }
    return value;
}

const FontGlyph* lookup_glyph(const FontResource& font, unsigned cp) {
    const auto& glyphs = font.glyphs;
    auto glyph =
        std::lower_bound(glyphs.begin(), glyphs.end(), cp, [](const auto& g, unsigned key) {
            return g.codepoint < key;
        });
    return glyph != glyphs.end() && glyph->codepoint == cp ? &*glyph : nullptr;
}

// Prefer a real combined face. If unavailable, synthesize only the missing axis.
std::array<int, 4> face_order(Face face) {
    if (face == Face::boldItalic) {
        return {4, 3, 2, 0};
    }
    if (face == Face::sans) {
        return {5, 0, 0, 0};
    }
    return {int(face), 0, 0, 0};
}

// Try a whole grapheme in the requested style before regular faces.
// A missing common face preserves per-character fallback for older subsets.
int cluster_font(const Fonts& fonts, Face face, std::string_view text) {
    for (int style : face_order(face)) {
        if (style == 1) {
            continue;
        }
        for (size_t index = 0; index < fonts.size(); ++index) {
            if (fonts[index].style != style) {
                continue;
            }
            bool covered = true;
            for (size_t pos = 0; pos < text.size();) {
                unsigned cp = next_utf8(text, pos);
                if (!format_control(cp) && !lookup_glyph(fonts[index], cp)) {
                    covered = false;
                    break;
                }
            }
            if (covered) {
                return int(index);
            }
        }
        if (!style) {
            break;
        }
    }
    return -1;
}

std::vector<Unit> decode_units(const Block& b, Face face, const std::vector<FontResource>& fonts) {
    std::vector<Unit> units;
    size_t span = 0;
    int formula = 0;
    const auto ranges = grapheme_ranges(b.text);
    size_t range = 0;
    int selected = -1;
    Face cluster_face = face;
    for (size_t pos = 0; pos < b.text.size();) {
        const size_t begin = pos;
        const unsigned cp = next_utf8(b.text, pos);
        if (begin == ranges[range].second) {
            ++range;
        }
        if (cp == 1) {
            units.push_back({cp, begin, -1 - formula, b.formulas.at(formula).width, face});
            ++formula;
            continue;
        }
        const auto& spans = b.appearance.spans;
        while (span < spans.size() && size_t(spans[span].end) <= begin) {
            ++span;
        }
        Face current = span < spans.size() && size_t(spans[span].start) <= begin
                           ? Face(spans[span].face)
                           : face;
        const auto [first, end] = ranges[range];
        if (begin == first) {
            cluster_face = current;
            selected = pos < end ? cluster_font(fonts,
                                                current,
                                                std::string_view(b.text).substr(first, end - first))
                                 : -1;
        }
        if (selected >= 0) {
            const int advance = format_control(cp) ? 0 : lookup_glyph(fonts[selected], cp)->advance;
            units.push_back({cp, begin, selected, advance, cluster_face});
            continue;
        }
        if (format_control(cp)) {
            int f = units.empty() ? 0 : std::max(0, units.back().font);
            units.push_back({cp, begin, f, 0, current});
            continue;
        }
        if (cp == 0x200b) {
            units.push_back({cp, begin, 0, 0, current});
            continue;
        }
        // Soft hyphens need the real fallback face and width of a visible hyphen.
        const unsigned lookup = cp == 0xad ? '-' : cp;
        bool found = false;
        for (int style : face_order(current)) {
            if (style == 1) {
                continue;
            }
            for (size_t index = 0; index < fonts.size(); ++index) {
                if (fonts[index].style != style) {
                    continue;
                }
                if (auto glyph = lookup_glyph(fonts[index], lookup)) {
                    units.push_back({cp, begin, int(index), glyph->advance, current});
                    found = true;
                    break;
                }
            }
            if (found || !style) {
                break;
            }
        }
        if (!found) {
            throw std::runtime_error("no embedded glyph for " + b.text.substr(begin, pos - begin));
        }
    }
    return units;
}

// Resolve the paragraph once. Reorder clusters only after line fitting.
std::vector<Unit> shape(const Block& b, Face face, const Fonts& fonts, bool& rtl) {
    auto src = decode_units(b, face, fonts);
    if (src.empty()) {
        return {};
    }
    std::vector<SBUInt32> cps;
    for (auto& u : src) {
        cps.push_back(u.font < 0 ? 0xfffc : u.cp);
    }
    SBCodepointSequence seq{SBStringEncodingUTF32, cps.data(), cps.size()};
    auto algo = SBAlgorithmCreate(&seq);
    if (!algo) {
        throw std::runtime_error("invalid bidi input");
    }
    auto para = SBAlgorithmCreateParagraph(algo, 0, cps.size(), SBLevelDefaultLTR);
    SBAlgorithmRelease(algo);
    if (!para) {
        throw std::runtime_error("cannot resolve paragraph direction");
    }
    rtl = SBParagraphGetBaseLevel(para) % 2;
    for (size_t k = 0; k < SBParagraphGetLength(para); ++k) {
        src[k].level = SBParagraphGetLevelsPtr(para)[k];
    }
    SBParagraphRelease(para);
    std::vector<Unit> out;
    size_t link = 0;
    for (size_t i = 0; i < src.size();) {
        const auto& a = src[i];
        if (a.font < 0 || discretionary(a.cp)) {
            out.push_back(a);
            ++i;
            continue;
        }
        while (link < b.links.size() && size_t(b.links[link].end) <= a.byte) {
            ++link;
        }
        size_t stop = b.text.size();
        if (link < b.links.size()) {
            auto& l = b.links[link];
            stop = a.byte < size_t(l.start) ? l.start : l.end;
        }
        size_t j = i + 1;
        while (j < src.size() && src[j].byte < stop && src[j].level == a.level &&
               src[j].font == a.font && src[j].face == a.face && !discretionary(src[j].cp)) {
            ++j;
        }
        size_t limit = j < src.size() ? src[j].byte : b.text.size();
        auto text = std::string_view(b.text).substr(a.byte, limit - a.byte);
        size_t k = i;
        for (auto& c : shape_text(fonts[a.font], text, a.level % 2,
                                  engine::extra(b.appearance, engine::smallCaps) != 0)) {
            while (k + 1 < j && src[k + 1].byte <= a.byte + c.byte) {
                ++k;
            }
            auto u = src[k];
            u.advance = 0;
            for (auto& g : c.glyphs) {
                u.advance += g.advance;
            }
            u.glyphs = std::move(c.glyphs);
            out.push_back(std::move(u));
        }
        i = j;
    }
    return out;
}

std::vector<size_t> visual(const std::vector<Unit>& units, size_t start, size_t end) {
    std::vector<size_t> order(end - start);
    std::iota(order.begin(), order.end(), start);
    unsigned high = 0;
    for (auto i : order) {
        high = std::max(high, units[i].level);
    }
    for (unsigned level = high; level; --level) {
        for (auto i = order.begin(); i != order.end();) {
            if (units[*i].level < level) {
                ++i;
                continue;
            }
            auto j = i;
            while (j != order.end() && units[*j].level >= level) {
                ++j;
            }
            std::reverse(i, j);
            i = j;
        }
    }
    return order;
}
} // namespace cjk

// Variable measures reuse the shaped paragraph. Source positions remain logical
// UTF-8 offsets even when glyphs reorder within a line.
struct ActiveFlow {
    const std::vector<cjk::Unit>& units;
    bool rtl;
    flow::Position& cursor;
    BlockRef ref;
    flow::RegionCursor& area;
    const flow::FragmentSink& emit;
    bool stopped = false;
};

std::vector<Box> unicode_wrap(const Block& b,
                              int width,
                              int base,
                              int size,
                              Face face,
                              bool centered,
                              bool ref,
                              const std::vector<FontResource>& fonts,
                              bool single_line = false,
                              ActiveFlow* active_flow = nullptr) {
    bool rtl = active_flow && active_flow->rtl;
    auto locale_of = [&] {
        int id = 1;
        for (const auto& rule : b.appearance.rules) {
            if (static_cast<int>(rule.declaration.property) == 47) {
                id = rule.declaration.value;
            }
        }
        return id;
    }();
    int liga = 0;
    for (const auto& rule : b.appearance.rules) {
        if (static_cast<int>(rule.declaration.property) == 58) {
            liga = rule.declaration.value;
        }
    }
    const char* tag = locale_of == 5   ? "de"
                      : locale_of == 6 ? "fr"
                      : locale_of == 7 ? "es"
                      : locale_of == 3 ? "zh-CN"
                      : locale_of == 8 ? "ja"
                                       : "en";
    engine::set_shape_options(liga == 1, tag);
    auto local = active_flow ? std::vector<cjk::Unit>{} : cjk::shape(b, face, fonts, rtl);
    const auto& units = active_flow ? active_flow->units : local;
    const bool code = b.component.style == NodeStyle::code;
    size_t count = units.size();
    const ParagraphTail tail{engine::extra(b.appearance, engine::minLastLine, -1),
                             b.appearance.balance == 2};
    const bool optimize = tail.pretty || tail.minimum > 0;
    const int hanging = code ? 0 : continuation_indent(b.appearance, ref, base, width, size);
    // CSS lengths are already resolved to thousandths of a point.
    const int tracking_mpt = b.appearance.letterSpacing
                                 ? b.appearance.letterSpacing
                                 : size * cjk::extra_rule(b.appearance, 56, 0);
    std::vector<size_t> breaks;
    const bool pretty = tail.pretty && b.appearance.alignment == 4 &&
                        std::ranges::none_of(units, [](const auto& u) { return cjk::ideograph(u.cp); }) &&
                        !active_flow && !single_line && !code && !rtl && !b.appearance.whiteSpace &&
                        !tracking_mpt && !b.appearance.wordSpacing && count <= 65536 &&
                        !cjk::extra_rule(b.appearance, 79, 0) && !cjk::extra_rule(b.appearance, 57, 0);
    if (!pretty && !active_flow && (b.appearance.balance || optimize) && !b.appearance.whiteSpace && !code && !single_line && count <= 65536 &&
        !rtl) {
        std::string markers;
        markers.reserve(count);
        int space = -1;
        std::vector<bool> boundaries(count + 1);
        for (size_t i = 0; i < count; ++i) {
            const auto& unit = units[i];
            if ((!optimize && unit.cp > 127) || cjk::discretionary(unit.cp) ||
                unit.advance < 0 || unit.advance > 1000000) {
                break;
            }
            if (optimize && i && unit.byte != units[i - 1].byte) {
                const auto prev = units[i - 1].cp;
                boundaries[i] = (cjk::ideograph(prev) || cjk::ideograph(unit.cp)) &&
                                !cjk::prohibited(prev, unit.cp) && cjk::boundary(prev, unit.cp);
            }
            if (unit.cp == ' ') {
                if (space >= 0 && space != unit.advance * size + b.appearance.wordSpacing) {
                    break;
                }
                space = unit.advance * size + b.appearance.wordSpacing;
            }
            markers += unit.cp == ' ' ? ' ' : 'x';
        }
        if ((space >= 0 || optimize) && markers.size() == count) {
            const int indent =
                centered ? 0 : std::min(b.appearance.firstIndent, std::max(0, width - 2 * size));
            breaks = balanced_breaks(
                markers,
                (width - indent) * 1000 + tracking_mpt,
                (width - hanging) * 1000 + tracking_mpt,
                std::max(0, space) + tracking_mpt,
                [&](size_t i) {
                    return units[i].advance * size + tracking_mpt +
                           (units[i].cp == ' ' ? b.appearance.wordSpacing : 0);
                },
                tail.pretty,
                b.appearance.hyphens,
                [&](size_t begin, int used) {
                    return optimize && tail.too_short(
                        std::string_view(b.text).substr(units[begin].byte), used - tracking_mpt,
                        (width - hanging) * 1000);
                },
                boundaries);
        }
    }
    if (!active_flow && b.appearance.hyphens && !b.appearance.whiteSpace && !rtl && !single_line && !code &&
        breaks.empty()) {
        const auto marks = english::opportunities(b);
        std::vector<cjk::Unit> expanded;
        expanded.reserve(count);
        for (auto& unit : local) {
            if (marks[unit.byte] && !expanded.empty() && expanded.back().font >= 0) {
                const auto& prev = expanded.back();
                if (auto glyph = cjk::lookup_glyph(fonts[prev.font], '-')) {
                    expanded.push_back({0xad, unit.byte, prev.font, glyph->advance, prev.face});
                }
            }
            expanded.push_back(std::move(unit));
        }
        local = std::move(expanded);
        count = units.size();
    }
    if (pretty) {
        const int indent = std::min(b.appearance.firstIndent, std::max(0, width - 2 * size));
        breaks = cjk::justified_breaks(units, width - indent, width - hanging, size,
                                       cjk::extra_rule(b.appearance, 55, 0), tail, b.text);
    }
    const bool elastic = pretty && !breaks.empty();
    std::vector<Box> rows;
    size_t link = 0;
    size_t resume = 0;
    if (active_flow) {
        resume = std::lower_bound(units.begin(), units.end(), active_flow->cursor.byte,
                                  [](const auto& u, size_t byte) { return u.byte < byte; }) -
                 units.begin();
    }
    for (size_t start = resume; start < count;) {
        if ((b.appearance.whiteSpace != 2 && !code && units[start].cp == ' ') ||
            cjk::discretionary(units[start].cp)) {
            ++start;
            continue;
        }
        std::optional<flow::Rect> slot;
        if (active_flow) {
            const int step = size + (size + 3) / 4;
            const int minimum = std::max(1, (units[start].advance * size + 999) / 1000);
            const int gap = active_flow->cursor.byte ? 0 : (b.level ? base : base / 2);
            slot = active_flow->area.take(step, minimum, gap);
            if (!slot) {
                active_flow->stopped = true;
                return {};
            }
            width = slot->width;
        }
        int inset = rows.empty() ? 0 : hanging;

        if (rows.empty() && !centered && !code) {
            inset = std::min(b.appearance.firstIndent, std::max(0, width - 2 * size));
        }
        const double limit = width - inset;
        const bool justify = !code && justify_text(b, centered, ref);
        const bool micro = cjk::extra_rule(b.appearance, 79, 0) != 0;
        const int kern = cjk::extra_rule(b.appearance, 57, micro ? 1 : 0);
        const int protrude = cjk::extra_rule(b.appearance, 54, micro ? 350 : 0);
        const int expand = cjk::extra_rule(b.appearance, 55, micro ? 20 : 0);
        const int spacing = b.appearance.wordSpacing ? b.appearance.wordSpacing / 100 : (micro ? 40 : 0);
        const double bound = expand > 0 ? expand / 1000.0 : 0;
        const double fit_limit = justify && !tracking_mpt && !micro && bound > 0 && bound <= .04
                                     ? limit / (1 - bound) : limit;
        double glyph_scale = 1;
        auto tracking = [&](size_t i) {
            double extra = i > start && !code && cjk::mixed(units[i - 1].cp, units[i].cp) ? size * .1
                                                                                        : 0.;
            if (!code && i > start && tracking_mpt) {
                extra += tracking_mpt / 1000.;
            }
            if (!code && kern && i > start && units[i - 1].cp < 128 && units[i].cp < 128) {
                const auto a = units[i - 1].cp, c = units[i].cp;
                if ((a == 'A' && (c == 'V' || c == 'W' || c == 'Y')) ||
                    (a == 'T' && (c == 'o' || c == 'e' || c == 'a')) || (a == 'V' && c == 'a') ||
                    (a == 'W' && c == 'A')) {
                    extra -= size * .04;
                }
            }
            return extra;
        };
        auto measure = [&](size_t i) {
            const auto& u = units[i];
            double w = u.advance * (size / 1000.) * glyph_scale;
            if (u.cp == ' ') {
                w += spacing / 10.0;
            }
            return u.font < 0 ? std::min(limit, w) : w;
        };
        size_t scan = start;
        size_t visible = start;
        size_t preferred = start;
        size_t separator = start;
        size_t fallback = start;
        double used = 0;
        const auto planned = breaks.empty() ? count : breaks.at(rows.size());
        for (; scan < planned; ++scan) {
            const auto cp = units[scan].cp;
            if (cjk::discretionary(cp)) {
                continue;
            }
            if (!code && cp == ' ') {
                used += tracking(scan) + measure(scan);
                continue;
            }
            if (visible > start) {
                const auto prev = units[visible - 1].cp;
                const bool fits_hyphen =
                    units[scan - 1].cp != 0xad || used + measure(scan - 1) <= fit_limit + 1e-7;
                if (fits_hyphen && (code || !cjk::prohibited(prev, cp))) {
                    fallback = scan;
                    if (!code && visible == scan && separator_break(prev, cp)) {
                        separator = scan;
                    } else if (visible < scan || cjk::boundary(prev, cp) || prev == ' ') {
                        preferred = scan;
                    }
                }
            }
            used += tracking(scan) + measure(scan);
            // Allow a fraction of a terminal punctuation's blank side bearing
            // outside the measure, without changing the ink position or advance.
            double hang = 0.;
            if (!active_flow && width >= 8 * size) {
                if (protrude > 0 && (cjk::hangs(cp) || scan + 1 == planned)) {
                    hang = std::min(size * (protrude / 1000.), measure(scan) * .5);
                } else if (justify && cjk::hangs(cp)) {
                    hang = std::min(size * .35, measure(scan) * .4);
                }
            }
            if (!elastic && !b.appearance.whiteSpace && used > fit_limit + hang + 1e-7) {
                break;
            }
            visible = scan + 1;
        }
        if (single_line && scan < count) {
            return {};
        }
        if (scan == start) {
            throw flow::FrameFitError("column too narrow for a Unicode character");
        }
        size_t next = b.appearance.whiteSpace ? planned : scan;
        if (!b.appearance.whiteSpace && scan < planned) {
            breaks.clear();
            if (preferred > start) {
                next = preferred;
            } else if (separator > start) {
                next = separator;
            } else if (fallback > start) {
                next = fallback;
            }
        }
        // Avoid leaving a lone Han character (possibly followed by a stop)
        // on a line of its own. Only borrow a legal adjacent CJK break.
        if (breaks.empty() && justify && next >= start + 5 && next < count && count - next <= 2 &&
            (next + 1 == count || cjk::closing(units.back().cp)) &&
            cjk::ideograph(units[next].cp) && cjk::ideograph(units[next - 1].cp) &&
            !cjk::closing(units[next - 1].cp) &&
            !cjk::prohibited(units[next - 2].cp, units[next - 1].cp) &&
            cjk::boundary(units[next - 2].cp, units[next - 1].cp) &&
            measure(next - 1) + measure(next) + (next + 1 < count ? measure(next + 1) : 0.) <=
                width) {
            --next;
        }
        size_t end = next;
        if (!code && b.appearance.whiteSpace != 2) {
            while (end > start && units[end - 1].cp == ' ') {
                --end;
            }
        }
        auto hidden = [&](size_t i) {
            if (!cjk::discretionary(units[i].cp)) {
                return false;
            }
            return !(units[i].cp == 0xad && i + 1 == next && next < count &&
                     (elastic || next == preferred || next == fallback));
        };
        used = 0;
        double elasticity = 0;
        for (size_t i = start; i < end; ++i) {
            if (hidden(i)) {
                continue;
            }
            used += tracking(i) + measure(i);
            if (i > start) {
                elasticity += cjk::weight(units[i - 1].cp, units[i].cp);
            }
        }
        // Keep the last line ragged. Limit automatic stretch in short columns,
        // and use actual glyph offsets instead of PDF word-space adjustments.
        double stretch = 0;
        if (bound > 0 && used > 0) {
            if (used > limit && tracking_mpt == 0) {
                glyph_scale = std::max(1.0 - bound, limit / used);
            } else if (justify && next < count && used < limit) {
                glyph_scale = std::min(1.0 + bound, limit / used);
            } else if (used * (1.0 + bound) <= limit + 1e-7) {
                glyph_scale = 1.0 + bound;
            }
            used *= glyph_scale;
        }
        if (elastic && elasticity > 0 && used > limit) {
            stretch = (limit - used) / elasticity;
        } else if (justify && next < count && elasticity > 0 && limit > used) {
            stretch = (limit - used) / elasticity;
            if (b.appearance.alignment != 4) {
                stretch = std::min(size * (bound > 0 ? bound + 0.10 : .10), stretch);
            }
        }
        if (centered) {
            inset += std::max(0, int((limit - used) / 2));
        }
        auto offset = [&](size_t i) {
            return i < count ? units[i].byte : b.text.size();
        };
        if (b.appearance.alignment == 3 || (rtl && !centered && b.appearance.alignment != 1)) {
            inset += std::max(0, int(limit - used - stretch * elasticity + 1e-7));
        }
        Line line{inset, 0, size, {}, face};
        double left_hang = 0;
        size_t hang_first = start;
        if (protrude > 0 && !code) {
            while (hang_first < end && (units[hang_first].cp == ' ' || hidden(hang_first))) {
                ++hang_first;
            }
            if (hang_first < end) {
                left_hang =
                    cjk::hang_amount(units[hang_first].cp, measure(hang_first), protrude, true);
            }
        }
        line.text.reserve(offset(end) - offset(start));
        // ActualText replaces a bidi line as a whole. Expand formula slots in
        // logical order before the visual pass reorders runs for painting.
        line.bidi = std::any_of(units.begin() + static_cast<std::ptrdiff_t>(start),
                                units.begin() + static_cast<std::ptrdiff_t>(end),
                                [](const auto& unit) { return unit.level % 2 != 0; });
        int up = size;
        const int height = line_height(b.appearance, size, size + (size + 3) / 4, rows.size());
        int down = height - size;
        // Hang only the first glyph into the margin. Interior positions stay
        // put so the line width grows instead of the whole line sliding.
        double x = 0;
        size_t active = b.links.size();
        for (size_t i = start; i < end; ++i) {
            if (!hidden(i)) {
                if (line.bidi && units[i].font < 0) {
                    line.text += b.formulas.at(-1 - units[i].font).tex;
                } else if (units[i].cp == 0xad) {
                    line.text += '-';
                } else {
                    line.text.append(b.text, offset(i), offset(i + 1) - offset(i));
                }
            }
        }
        for (size_t i : cjk::visual(units, start, end)) {
            const auto& u = units[i];
            if (hidden(i)) {
                continue;
            }
            const std::string_view literal =
                u.cp == 0xad ? std::string_view("-")
                             : std::string_view(b.text).substr(u.byte, offset(i + 1) - u.byte);

            const double dx =
                tracking(i) +
                (i > start && stretch != 0.0 ? stretch * cjk::weight(units[i - 1].cp, u.cp) : 0.);
            x += dx;
            const double w = measure(i);
            if (u.font < 0) {
                auto& f = b.formulas.at(-1 - u.font);
                const double scale = w / f.width;
                line.runs.push_back({x, scale, f.paths});
                line.runs.back().mathSource = f.tex;
                line.runs.back().mathWidth = scale * f.width;
                fit_inline_math(up, down, size, b.appearance.lineHeight ? height : 0, f, scale,
                                engine::extra(b.appearance, engine::compactMath, 0));
            } else if (!u.glyphs.empty()) {
                double pen = x;
                bool first = true;
                for (auto& g : u.glyphs) {
                    double ox = pen + g.x * size / 1000.;
                    if (first && i == hang_first) {
                        ox -= left_hang;
                    }
                    line.runs.push_back({ox,
                                         0,
                                         first ? std::string(literal) : std::string{},
                                         int(u.face),
                                         u.font,
                                         g.gid,
                                         g.y * size / 1000.,
                                         int(std::lround(g.advance * glyph_scale))});
                    first = false;
                    pen += g.advance * size / 1000. * glyph_scale;
                }
            } else if (u.cp == 0xad) {
                line.runs.push_back({x, 0, "-", int(u.face), u.font});
                line.runs.back().discretionaryHyphen = true;
            }
            while (link && size_t(b.links[link - 1].end) > u.byte) {
                --link;
            }
            while (link < b.links.size() && size_t(b.links[link].end) <= u.byte) {
                ++link;
            }
            if (link < b.links.size() && u.byte >= size_t(b.links[link].start)) {
                if (active != link) {
                    line.links.push_back({x, x, b.links[link].target});
                    active = link;
                }
                line.links.back().right = x + w;
            } else {
                active = b.links.size();
            }
            x += w;
        }
        if (active_flow) {
            auto& state = *active_flow;
            line.x += slot->x;
            line.y = slot->y + up;
            state.cursor.byte = offset(next);
            if (!state.emit({state.cursor.occurrence, state.ref.block, offset(start), offset(end),
                             slot->y, state.area.bottom(), std::move(line), state.ref.source})) {
                state.stopped = true;
                return {};
            }
            start = next;
            continue;
        }
        const int gap = code || !rows.empty() ? 0 : (b.level ? base : base / 2);
        rows.push_back({std::move(line), up + down, gap, b.level != 0, up - size});
        rows.back().sourceByte = units[start].byte;
        paint_inline_line(rows.back(), b, units[start].byte, rows.back().line.text, size);
        if (next == count && rows.size() > 1) {
            auto& row = rows.back();
            auto& item = row.children.empty() ? row.line : row.children.front();
            item.lastLineTooShort = tail.too_short(item.text, used, limit);
        }
        start = next;
    }
    if (!code) {
        paragraph_breaks(rows, b.appearance);
    }
    return rows;
}
