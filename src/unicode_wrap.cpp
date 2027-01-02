#include <typiset/error.hpp>
#include "unicode_wrap.hpp"
#include "paragraph_tail.hpp"
#include "flow_internal.hpp"
#include "grapheme.hpp"
#include "hyphen.hpp"
#include "localization.hpp"
#include "utf8.hpp"
#include "line_break.hpp"
extern "C" {
#include <SheenBidi.h>
}
#include <array>
#include <cmath>
#include <numeric>

namespace typiset::flow {
namespace cjk {
// Plan justified Latin paragraphs over shaped clusters. Spaces may shrink by
// at most one third. A discretionary hyphen costs ink only at a chosen break.
inline std::vector<size_t> justified_breaks(const std::vector<Unit>& units,
                                            int first,
                                            int rest,
                                            int size,
                                            int expansion,
                                            const ParagraphTail& tail,
                                            std::string_view text) {
    struct Channel {
        double left, right;
        int depth;
    };

    struct Stop {
        size_t end;
        long long width;
        int spaces;
        double cost;
        size_t previous;
        bool hyphen;
        bool short_tail = false;
        unsigned hyphen_run = 0;
        double adjustment = 0;
        std::vector<Channel> openings{};
        long long fixed = 0;
    };

    constexpr double infinity = 1e30;
    std::vector<Stop> stops{{0, 0, 0, 0, 0, false}};
    long long width = 0;
    std::vector<long long> space_at;
    std::vector<long long> math_at;
    long long fixed = 0;
    int spaces = 0;
    int space = 0;
    size_t probes = 0;
    for (size_t i = 0; i < units.size(); ++i) {
        const auto& u = units[i];
        const bool last = i + 1 == units.size();
        const bool soft = u.cp == 0xad;
        // Typographic quotes and dashes have fixed advances like Latin letters.
        // Keep shaping controls and other scripts on the Unicode breaker.
        const bool punctuation = (u.cp >= 0x2010 && u.cp <= 0x2015) ||
                                 (u.cp >= 0x2018 && u.cp <= 0x201d) || u.cp == 0x2026;
        if ((u.cp > 0x024f && !punctuation) || u.advance < 0 || u.advance > 1000000) {
            return {};
        }
        if (u.cp == ' ') {
            if (!i || last || units[i - 1].cp == ' ' || !u.advance ||
                (spaces && space != u.advance * size)) {
                return {};
            }
            space_at.push_back(width);
            math_at.push_back(fixed);
            ++spaces;
            space = u.advance * size;
        }
        if (!soft) {
            width += u.advance * size;
            if (u.font < 0) {
                fixed += u.advance * size;
            }
        }
        if (!last && !soft && u.cp != ' ' && u.cp != '-') {
            continue;
        }
        if (stops.size() > 4096) {
            return {};
        }
        Stop best{i + 1, width, spaces, infinity, 0, soft || u.cp == '-'};
        best.fixed = fixed;
        const auto ink = width + (soft ? u.advance * size : 0) - (u.cp == ' ' ? space : 0);
        std::vector<Channel> openings;
        for (size_t j = stops.size(); j-- > 0;) {
            if (++probes > 200000) {
                return {};
            }
            const auto& prev = stops[j];
            const double measure = (j ? rest : first) * 1000.;
            const double used = static_cast<double>(ink - prev.width);
            const auto slack = measure - used;
            const int gaps = spaces - prev.spaces - (u.cp == ' ');
            const double glue = double(gaps) * space;
            // Estimate the same horizontal compression used when placing
            // shaped runs. Word glue can shrink after glyph compression.
            const double flexible = used - double(fixed - prev.fixed);
            const double compression = flexible * (expansion / 1000.);
            const double shrink = glue / 3 + compression;
            if (slack < -shrink) {
                if (j && used > std::max(first, rest) * 1000. + shrink) {
                    break;
                }
                continue;
            }
            if (prev.cost == infinity || ink <= prev.width) {
                continue;
            }
            // Charge extra beyond the preferred 0.20em of stretch. Reserve
            // emergency glue for lines that would otherwise fall short.
            const double stretch = gaps * size * 200.;
            // Charge for expanding glyphs, but apply the emergency penalty
            // only to the remaining space between words. Inline math is fixed.
            const double extra = std::max(0., slack - compression);
            double ratio = slack / std::max(1., slack < 0 ? shrink : stretch);
            if (extra > stretch && gaps > 0) {
                ratio += (extra - stretch) / (size * 1000.);
            }
            if (last && slack >= 0) {
                ratio = 0;
            }
            const auto badness = std::min(10000., 100 * std::pow(std::abs(ratio), 3));
            double cost = prev.cost + (10 + badness) * (10 + badness);
            // Capped badness otherwise ties a lone word with a nearly
            // full emergency line. Charge for space glue cannot absorb.
            if (!last && extra > gaps * size * 500.) {
                const double residual = (extra - gaps * size * 500.) / measure;
                cost += 200000000. * residual * residual;
            }
            // Project word openings in em from the selected predecessor.
            // Keep the intersecting interval, not just a chain of close centres.
            const double em = size * 1000.;
            const double scale = 1 + std::clamp(slack / std::max(1., flexible),
                                                -expansion / 1000.,
                                                last ? 0. : expansion / 1000.);
            const double adjust =
                gaps && (!last || slack < 0)
                    ? std::min(.50, (slack - flexible * (scale - 1)) / (gaps * em))
                    : 0.;
            const double delta = adjust - prev.adjustment;
            if (gaps && !last) {
                cost += 18000 * adjust * adjust + 9000 * delta * delta;
            }
            openings.clear();
            const double gap = space * scale / em + adjust;
            if (gap >= .27 && gaps >= 3 && gaps <= 64) {
                size_t k = 0;
                for (int g = 0; g < gaps; ++g) {
                    const double x = (double(space_at[prev.spaces + g] - prev.width) * scale +
                                      double(math_at[prev.spaces + g] - prev.fixed) * (1 - scale)) /
                                         em +
                                     g * adjust - measure / em;
                    Channel current{x, x + gap, 1};
                    while (k < prev.openings.size() && prev.openings[k].right < x) {
                        ++k;
                    }
                    if (k < prev.openings.size()) {
                        const auto& old = prev.openings[k];
                        const double lo = std::max(x, old.left);
                        const double hi = std::min(x + gap, old.right);
                        if (hi - lo >= .15) {
                            current = {lo, hi, old.depth + 1};
                            cost += current.depth >= 4 ? 500000 : current.depth == 3 ? 1500 : 0;
                        }
                    }
                    openings.push_back(current);
                }
            }
            if (best.hyphen) {
                // A dictionary break is cheaper in a narrow measure, but
                // discourage successive hyphens and very short prefixes.
                cost += (soft && measure < 40 * em ? 1200 : 2500) + (prev.hyphen ? 12000 : 0);
                // Prefer whole words before the final line and discourage
                // three or more consecutive hyphenated lines.
                if (soft && prev.hyphen_run >= 2) {
                    cost += 120000;
                }
                if (soft && i >= 3 && units[i - 3].cp == ' ') {
                    cost += 1800;
                }
            }
            if (last && j && !gaps) {
                cost += 2500;
            }
            const bool short_tail =
                last && j && tail.too_short(text.substr(units[prev.end].byte), used, measure);
            // A cosmetic tail should not force a line with extreme word spacing.
            // Explicit minimum widths still outrank the spacing cost.
            if (short_tail && tail.minimum < 0) {
                // Leaving a word fragment on its own is especially visible.
                cost += prev.hyphen ? 12000000 : 4000000;
                if (prev.hyphen && used < 4 * em && !gaps) {
                    cost += 40000000;
                }
            }
            const bool prioritize_tail = tail.minimum >= 0 && short_tail != best.short_tail;
            if (best.cost == infinity || (prioritize_tail ? !short_tail : cost < best.cost)) {
                best.openings.swap(openings);
                best.adjustment = adjust;
                best.hyphen_run = best.hyphen ? prev.hyphen_run + 1 : 0;
                best.short_tail = short_tail;
                best.cost = cost;
                best.previous = j;
            }
        }
        stops.push_back(best);
    }
    if (stops.back().cost == infinity) {
        return {};
    }
    std::vector<size_t> ends;
    for (size_t i = stops.size() - 1; i; i = stops[i].previous) {
        ends.push_back(stops[i].end);
    }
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
        return c == 1 || (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') ||
               (c >= 'a' && c <= 'z') || (c >= 0xc0 && c <= 0x2af && c != 0xd7 && c != 0xf7) ||
               (c >= 0x1e00 && c <= 0x1eff);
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
    if (face == Face::bold_italic) {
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
            throw Error(ErrorCode::layout,
                        "no embedded glyph for " + b.text.substr(begin, pos - begin));
        }
    }
    return units;
}

// Resolve the paragraph once. Reorder clusters only after line fitting.
std::vector<Unit> shape(const Block& b, Face face, const Fonts& fonts, bool& rtl) {
    const ShapingOptions options{
        engine::locale_tag(engine::extra(b.appearance, engine::Extra::locale, 1)),
        engine::extra(b.appearance, engine::Extra::ligatures) == 1,
        engine::extra(b.appearance, engine::Extra::small_caps) != 0};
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
        throw Error(ErrorCode::layout, "invalid bidi input");
    }
    auto para = SBAlgorithmCreateParagraph(algo, 0, cps.size(), SBLevelDefaultLTR);
    SBAlgorithmRelease(algo);
    if (!para) {
        throw Error(ErrorCode::layout, "cannot resolve paragraph direction");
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
        for (auto& c : shape_text(fonts[a.font], text, a.level % 2, options)) {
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

namespace {
struct UnicodeBreak {
    size_t next;
    size_t preferred;
    size_t fallback;
};

struct UnicodeMeasure {
    const Block& block;
    const std::vector<cjk::Unit>& units;
    int size;
    int width;
    int protrude;
    bool code;
    bool justify;
    bool active_flow;
    bool single_line;
    bool preserve;
    bool elastic;
    double fit_limit;
    std::vector<size_t>& breaks;

    UnicodeBreak fit(size_t start,
                     size_t planned,
                     double limit,
                     const auto& tracking,
                     const auto& measure) const {
        const auto count = units.size();
        size_t scan = start;
        size_t visible = start;
        size_t preferred = start;
        size_t separator = start;
        size_t fallback = start;
        double used = 0;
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
                        if (separator == start ||
                            !file_extension(block.text, units[scan].byte, units[separator].byte)) {
                            separator = scan;
                        }
                    } else if (visible < scan || cjk::boundary(prev, cp) || prev == ' ' ||
                               (code && (prev == ',' || prev == ';'))) {
                        // In mixed source strings, prefer a nearby space over
                        // splitting the first few characters of a CJK word.
                        const bool after_space = code && preferred > start &&
                                                 scan - preferred <= 3 &&
                                                 units[preferred - 1].cp == ' ' &&
                                                 cjk::ideograph(prev) && cjk::ideograph(cp);
                        const bool doi = block.role == Role::reference && visible < scan &&
                                         doi_boundary(block.text, units[scan].byte);
                        if (!after_space && !doi) {
                            preferred = scan;
                        }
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
            if (!elastic && !preserve && used > fit_limit + hang + 1e-7) {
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
        size_t next = preserve ? planned : scan;
        if (!preserve && scan < planned) {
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
        return {next, preferred, fallback};
    }
};
} // namespace

static std::vector<size_t> balance_units(const Block& b,
                                         const std::vector<cjk::Unit>& units,
                                         int size,
                                         int width,
                                         int hanging,
                                         bool centered,
                                         bool optimize,
                                         int tracking_mpt,
                                         const ParagraphTail& tail) {
    const auto count = units.size();
    std::vector<size_t> breaks;
    std::string markers;
    markers.reserve(count);
    int space = -1;
    std::vector<bool> boundaries(count + 1);
    for (size_t i = 0; i < count; ++i) {
        const auto& unit = units[i];
        if ((!optimize && unit.cp > 127) || cjk::discretionary(unit.cp) || unit.advance < 0 ||
            unit.advance > 1000000) {
            break;
        }
        if (optimize && i && unit.byte != units[i - 1].byte) {
            const auto prev = units[i - 1].cp;
            boundaries[i] = (cjk::ideograph(prev) || cjk::ideograph(unit.cp)) &&
                            !cjk::prohibited(prev, unit.cp) && cjk::boundary(prev, unit.cp);
        }
        if (unit.cp == ' ') {
            if (space >= 0 && space != unit.advance * size + b.appearance.font.word_spacing) {
                break;
            }
            space = unit.advance * size + b.appearance.font.word_spacing;
        }
        markers += unit.cp == ' ' ? ' ' : 'x';
    }
    if ((space >= 0 || optimize) && markers.size() == count) {
        const int indent =
            centered ? 0
                     : std::min(b.appearance.paragraph.first_indent, std::max(0, width - 2 * size));
        breaks = balanced_breaks(
            markers,
            (width - indent) * 1000 + tracking_mpt,
            (width - hanging) * 1000 + tracking_mpt,
            std::max(0, space) + tracking_mpt,
            [&](size_t i) {
                return units[i].advance * size + tracking_mpt +
                       (units[i].cp == ' ' ? b.appearance.font.word_spacing : 0);
            },
            tail.pretty,
            b.appearance.paragraph.hyphens,
            [&](size_t begin, int used) {
                return optimize &&
                       tail.too_short(std::string_view(b.text).substr(units[begin].byte),
                                      used - tracking_mpt,
                                      (width - hanging) * 1000);
            },
            boundaries);
    }
    return breaks;
}

static void add_discretionary_breaks(const Block& b,
                                     std::vector<cjk::Unit>& local,
                                     const std::vector<FontResource>& fonts) {
    const auto count = local.size();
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
}

static void append_glyphs(Line& line,
                          const cjk::Unit& u,
                          std::string_view literal,
                          double x,
                          double glyph_scale,
                          double hang) {
    const int size = line.size;
    double pen = x;
    bool first = true;
    for (auto& g : u.glyphs) {
        double ox = pen + g.x * size / 1000.;
        if (first) {
            ox -= hang;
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
}

static void extend_link(Line& line,
                        const Block& b,
                        const cjk::Unit& u,
                        double x,
                        double w,
                        size_t& link,
                        size_t& active) {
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
}

std::vector<Box> unicode_wrap(const Block& b,
                              int width,
                              int base,
                              int size,
                              Face face,
                              bool centered,
                              bool ref,
                              const std::vector<FontResource>& fonts,
                              bool single_line,
                              ActiveFlow* active_flow) {
    bool rtl = active_flow && active_flow->rtl;
    auto local = active_flow ? std::vector<cjk::Unit>{} : cjk::shape(b, face, fonts, rtl);
    const auto& units = active_flow ? active_flow->units : local;
    const bool code = b.component.style == NodeStyle::code;
    size_t count = units.size();
    const ParagraphTail tail{engine::extra(b.appearance, engine::Extra::min_last_line, -1),
                             b.appearance.paragraph.balance == 2};
    const bool optimize = tail.pretty || tail.minimum > 0;
    int hanging = code ? (single_line ? 0 : std::min(width / 4, 2 * size))
                       : continuation_indent(b.appearance, ref, base, width, size);
    const bool fixed_code = code && face == Face::mono && !rtl && !single_line &&
                            b.appearance.spans.empty() && !b.text.starts_with("| ");
    if (fixed_code) {
        hanging = flow::listing_indent(b.text, width * 10 / (size * 6)) * size * 6 / 10;
    }
    // CSS lengths are already resolved to thousandths of a point.
    const int tracking_mpt = b.appearance.font.letter_spacing
                                 ? b.appearance.font.letter_spacing
                                 : size * engine::extra(b.appearance, engine::Extra::tracking);
    std::vector<size_t> breaks;
    const bool pretty =
        tail.pretty && b.appearance.paragraph.alignment == TextAlign::justify &&
        std::ranges::none_of(units, [](const auto& u) { return cjk::ideograph(u.cp); }) &&
        !active_flow && !single_line && !code && !rtl &&
        b.appearance.paragraph.white_space == WhiteSpace::normal && !tracking_mpt &&
        !b.appearance.font.word_spacing && count <= 65536 &&
        !engine::extra(b.appearance, engine::Extra::microtype) &&
        !engine::extra(b.appearance, engine::Extra::extra_kern);
    if (!pretty && !active_flow && (b.appearance.paragraph.balance || optimize) &&
        b.appearance.paragraph.white_space == WhiteSpace::normal && !code && !single_line &&
        count <= 65536 && !rtl) {
        breaks =
            balance_units(b, units, size, width, hanging, centered, optimize, tracking_mpt, tail);
    }
    if (!active_flow && b.appearance.paragraph.hyphens &&
        b.appearance.paragraph.white_space == WhiteSpace::normal && !rtl && !single_line && !code &&
        breaks.empty()) {
        add_discretionary_breaks(b, local, fonts);
        count = units.size();
    }
    if (pretty) {
        const int indent =
            std::min(b.appearance.paragraph.first_indent, std::max(0, width - 2 * size));
        breaks = cjk::justified_breaks(units,
                                       width - indent,
                                       width - hanging,
                                       size,
                                       engine::extra(b.appearance, engine::Extra::expansion, 0),
                                       tail,
                                       b.text);
    }
    const bool elastic = pretty && !breaks.empty();
    std::vector<Box> rows;
    size_t link = 0;
    size_t resume = 0;
    if (active_flow) {
        resume = std::lower_bound(units.begin(),
                                  units.end(),
                                  active_flow->cursor.byte,
                                  [](const auto& u, size_t byte) { return u.byte < byte; }) -
                 units.begin();
    }
    const bool micro = engine::extra(b.appearance, engine::Extra::microtype) != 0;
    const auto [track, protrude, expand, kern, spacing] = engine::text_spacing(b.appearance);
    for (size_t start = resume; start < count;) {
        if ((b.appearance.paragraph.white_space != WhiteSpace::pre && !code &&
             units[start].cp == ' ') ||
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
            inset = std::min(b.appearance.paragraph.first_indent, std::max(0, width - 2 * size));
        }
        const double limit = width - inset;
        const bool justify = !code && justify_text(b, centered, ref);

        const double bound = expand > 0 ? expand / 1000.0 : 0;
        const double fit_limit =
            b.formulas.empty() && justify && !tracking_mpt && !micro && bound > 0 && bound <= .04
                ? limit / (1 - bound)
                : limit;
        double glyph_scale = 1;
        auto tracking = [&](size_t i) {
            double extra =
                i > start && !code && cjk::mixed(units[i - 1].cp, units[i].cp) ? size * .1 : 0.;
            if (!code && i > start && tracking_mpt) {
                extra += tracking_mpt / 1000.;
            }
            if (!code && kern && i > start && units[i - 1].cp < 128 && units[i].cp < 128) {
                const auto a = units[i - 1].cp;
                const auto c = units[i].cp;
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
            if (fixed_code && u.cp >= 32 && u.cp < 127 && u.glyphs.size() == 1) {
                return size * .6;
            }
            double w = u.advance * (size / 1000.) * (u.font < 0 ? 1. : glyph_scale);
            if (u.cp == ' ') {
                w += spacing / 10.0;
            }
            return u.font < 0 ? std::min(limit, w) : w;
        };
        const auto planned = breaks.empty() ? count : breaks.at(rows.size());
        const UnicodeMeasure breaker{b,
                                     units,
                                     size,
                                     width,
                                     protrude,
                                     code,
                                     justify,
                                     active_flow != nullptr,
                                     single_line,
                                     b.appearance.paragraph.white_space != WhiteSpace::normal,
                                     elastic,
                                     fit_limit,
                                     breaks};
        const auto [next, preferred, fallback] =
            breaker.fit(start, planned, limit, tracking, measure);
        if (!next) {
            return {};
        }
        size_t end = next;
        if (!code && b.appearance.paragraph.white_space != WhiteSpace::pre) {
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
        double used = 0;
        double fixed_width = 0;
        double elasticity = 0;
        for (size_t i = start; i < end; ++i) {
            if (hidden(i)) {
                continue;
            }
            used += tracking(i) + measure(i);
            if (units[i].font < 0) {
                fixed_width += measure(i);
            }
            if (i > start) {
                elasticity += cjk::weight(units[i - 1].cp, units[i].cp);
            }
        }
        // Keep the last line ragged. Limit automatic stretch in short columns,
        // and use actual glyph offsets instead of PDF word-space adjustments.
        double stretch = 0;
        // Keep inline equations at their native scale, even on compressed lines.
        const double flexible = used - fixed_width;
        if (bound > 0 && flexible > 0) {
            const double target_scale = (limit - fixed_width) / flexible;
            if (used > limit && tracking_mpt == 0) {
                glyph_scale = std::max(1.0 - bound, target_scale);
            } else if (justify && next < count && used < limit) {
                glyph_scale = std::min(1.0 + bound, target_scale);
            } else if (used + flexible * bound <= limit + 1e-7) {
                glyph_scale = 1.0 + bound;
            }
            used += flexible * (glyph_scale - 1);
        }
        if (elastic && elasticity > 0 && used > limit) {
            stretch = (limit - used) / elasticity;
        } else if (justify && next < count && elasticity > 0 && limit > used) {
            stretch = (limit - used) / elasticity;
            if (pretty) {
                // Allow emergency stretch after exhausting the expansion budget.
                stretch = std::min(size * .50 / cjk::weight(' ', 'a'), stretch);
            } else if (b.appearance.paragraph.alignment != TextAlign::justify) {
                stretch = std::min(size * (bound > 0 ? bound + 0.10 : .10), stretch);
            }
        }
        if (centered) {
            inset += std::max(0, int((limit - used) / 2));
        }
        auto offset = [&](size_t i) {
            return i < count ? units[i].byte : b.text.size();
        };
        if (b.appearance.paragraph.alignment == TextAlign::right ||
            (rtl && !centered && b.appearance.paragraph.alignment != TextAlign::left)) {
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
                line.runs.back().math_source = f.tex;
                line.runs.back().math_width = scale * f.width;
                fit_inline_math(up,
                                down,
                                size,
                                b.appearance.paragraph.line_height ? height : 0,
                                f,
                                scale,
                                engine::extra(b.appearance, engine::Extra::compact_math, 0));
            } else if (fixed_code && literal.size() == 1 && u.cp >= 32 && u.cp < 127 &&
                       u.glyphs.size() == 1) {
                line.runs.push_back({x, 0, std::string(literal)});
            } else if (!u.glyphs.empty()) {
                append_glyphs(line, u, literal, x, glyph_scale, i == hang_first ? left_hang : 0.);
            } else if (u.cp == 0xad) {
                line.runs.push_back({x, 0, "-", int(u.face), u.font});
                line.runs.back().discretionary_hyphen = true;
            }
            extend_link(line, b, u, x, w, link, active);
            x += w;
        }
        if (active_flow) {
            auto& state = *active_flow;
            line.x += slot->x;
            line.y = slot->y + up;
            line.source_line = b.source_line;
            state.cursor.byte = offset(next);
            if (!state.emit({state.cursor.occurrence,
                             state.ref.block,
                             offset(start),
                             offset(end),
                             slot->y,
                             state.area.bottom(),
                             std::move(line),
                             state.ref.source})) {
                state.stopped = true;
                return {};
            }
            start = next;
            continue;
        }
        const int gap = code || !rows.empty() ? 0 : (b.level ? base : base / 2);
        rows.push_back({std::move(line), up + down, gap, b.level != 0, up - size});
        rows.back().source_byte = units[start].byte;
        paint_inline_line(rows.back(), b, units[start].byte, rows.back().line.text, size);
        if (next == count && rows.size() > 1) {
            auto& row = rows.back();
            auto& item = row.children.empty() ? row.line : row.children.front();
            item.last_line_too_short = tail.too_short(item.text, used, limit);
        }
        start = next;
    }
    if (!code) {
        paragraph_breaks(rows, b.appearance);
    }
    return rows;
}

struct ShapedParagraph {
    bool rtl = false;
    std::vector<cjk::Unit> units;

    ShapedParagraph(const Block& b, Face face, const Fonts& fonts)
        : units(cjk::shape(b, face, fonts, rtl)) {}
};

bool fill_shaped(const Block& block,
                 const Fonts& fonts,
                 Position& cursor,
                 BlockRef ref,
                 RegionCursor& area,
                 int base,
                 std::shared_ptr<const ShapedParagraph>& cache,
                 const FragmentSink& emit) {
    const Face face = block.level ? Face::bold : Face::roman;
    const int size = block.level ? base + (7 - block.level) * base / 8 : base;
    if (!cache) {
        cache = std::make_shared<const ShapedParagraph>(block, face, fonts);
    }
    ActiveFlow state{cache->units, cache->rtl, cursor, ref, area, emit};
    unicode_wrap(block, 0, base, size, face, false, false, fonts, false, &state);
    if (!state.stopped || cursor.byte == block.text.size()) {
        cursor = {cursor.occurrence + 1, 0};
        cache.reset();
    }
    return !state.stopped;
}

} // namespace typiset::flow
