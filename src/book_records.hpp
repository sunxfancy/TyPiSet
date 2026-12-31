#pragma once
#include <typiset/error.hpp>
#include "page_units.hpp"
#include <typiset/book.hpp>
#include "utf8.hpp"
#include <bit>
#include <cmath>
#include <functional>
#include <stdexcept>
#include <type_traits>

namespace typiset::book {
inline void require(bool ok, const char* reason = "invalid TYPS book record") {
    if (!ok) {
        throw Error(ErrorCode::book, reason);
    }
}

constexpr unsigned kMaxChunk = 32 * 1024 * 1024;
constexpr unsigned kGroupSize = 128;

inline void put(std::string& s, uint64_t v, unsigned width = 4) {
    for (unsigned i = 0; i < width; ++i) {
        s.push_back(static_cast<char>(v & 255));
        v >>= 8;
    }
}

inline unsigned
get(std::string_view s, size_t pos, const char* reason = "invalid TYPS book record") {
    require(pos <= s.size() && s.size() - pos >= 4, reason);
    unsigned v = 0;
    for (int i = 3; i >= 0; --i) {
        v = (v << 8) | static_cast<unsigned char>(s[pos + i]);
    }
    return v;
}

// One field definition serves both directions. Bound allocation before resize.
class Record {
    bool reading_ = false;
    const std::string* borrowed_ = nullptr;

    const std::string& input() const {
        return borrowed_ ? *borrowed_ : bytes;
    }

    size_t pos_ = 0;
    size_t budget_ = 64 * 1024 * 1024;

    void reserve(size_t bytes) {
        require(bytes <= budget_, "book record allocation limit");
        budget_ -= bytes;
    }

    void field(unsigned& n) {
        if (reading_) {
            n = get(input(), pos_, "truncated book field");
            pos_ += 4;
        } else {
            put(bytes, n);
        }
    }

    void field(int& v) {
        auto n = std::bit_cast<unsigned>(v);
        field(n);
        v = std::bit_cast<int>(n);
    }

    void field(bool& v) {
        unsigned n = v;
        field(n);
        require(n <= 1);
        v = n != 0;
    }

    void field(double& v) {
        auto bits = std::bit_cast<uint64_t>(v);
        unsigned lo = static_cast<unsigned>(bits);
        unsigned hi = static_cast<unsigned>(bits >> 32);
        field(lo);
        field(hi);
        v = std::bit_cast<double>((uint64_t(hi) << 32) | lo);
        require(std::isfinite(v) && std::abs(v) <= 100000000, "invalid geometry");
    }

    void field(std::string& v) {
        unsigned n = static_cast<unsigned>(v.size());
        field(n);
        require(n <= kMaxChunk);
        reserve(n);
        if (reading_) {
            require(n <= input().size() - pos_, "truncated book string");
            v.assign(input(), pos_, n);
            pos_ += n;
        } else {
            bytes += v;
        }
    }

  public:
    std::string bytes;
    Record() = default;

    // The caller keeps the cached record alive until decoding finishes.
    explicit Record(std::reference_wrapper<const std::string> data)
        : reading_(true), borrowed_(&data.get()) {}

    explicit Record(std::string data) : reading_(true), bytes(std::move(data)) {}

    template <class... T> void operator()(T&... v) {
        (field(v), ...);
    }

    bool more() const {
        return pos_ < input().size();
    }

    void finish() const {
        require(!reading_ || pos_ == input().size(), "trailing book data");
    }

    template <class T, class F> void list(std::vector<T>& items, unsigned limit, F visit) {
        unsigned n = static_cast<unsigned>(items.size());
        field(n);
        require(n <= limit);
        reserve(sizeof(T) * n);
        if (reading_) {
            require(n <= (input().size() - pos_) / 4);
            items.resize(n);
        }
        for (auto& item : items) {
            visit(item);
        }
    }

    void node(XmlNode& n) {
        (*this)(n.parent, n.tag, n.text, n.inline_element);
        list(n.children, 200000, [&](auto& v) { field(v); });
        list(n.attributes, 1024, [&](auto& a) { (*this)(a.first, a.second); });
        auto& s = n.css;
        (*this)(s.size, s.face, s.inset, s.color, s.paragraph.first_indent);
        list(s.spans, 65536, [&](Span& v) { (*this)(v.start, v.end, v.face); });
        s.validate_style();
        auto encoded = s.wire_rules();
        list(encoded, 256, [&](StyleRule& r) {
            int property = r.declaration.property;
            auto& c = r.condition;
            (*this)(c.min_width,
                    c.max_width,
                    c.min_height,
                    c.max_height,
                    property,
                    r.declaration.value);
            if (reading_) {
                r.declaration.property = static_cast<CssDeclaration::Property>(property);
                s.append_rule(r);
            }
        });
        s.validate_style();
    }

    void flow(FlowLine& line) {
        bool has = line.payload.has_value();
        (*this)(line.node, line.prefix, has);
        if (has) {
            if (reading_) {
                line.payload.emplace();
            }
            field(*line.payload);
        }
    }

    void dimensions(Target& target, MediaSize& media) {
        int w = reading_ ? 0 : page_units::encode(target.width, media.width);
        int h = reading_ ? 0 : page_units::encode(target.height, media.height);
        (*this)(w, h);
        if (reading_) {
            target.width = page_units::decode(w, media.width);
            target.height = page_units::decode(h, media.height);
        }
    }

    void profiles(std::vector<Profile>& items) {
        list(items, 256, [&](Profile& p) {
            int columns = p.column_gap != 16 ? Profile::gap_marker : p.columns;
            int tag = p.separate_edges() ? Profile::edge_marker : columns;
            dimensions(p.target, p.media);
            (*this)(p.margin, tag);
            if (tag == Profile::edge_marker) {
                int right = p.right_margin();
                int bottom = p.bottom_margin();
                int left = p.left_margin();
                (*this)(right, bottom, left, columns);
                require(right >= 0 && right <= 10000 && bottom >= 0 && bottom <= 10000 &&
                        left >= 0 && left <= 10000);
                p.right = right;
                p.bottom = bottom;
                p.left = left;
            } else {
                columns = tag;
            }
            if (columns == Profile::gap_marker) {
                (*this)(p.column_gap, p.columns);
                require(p.column_gap >= 0 && p.column_gap <= 72);
            } else {
                p.columns = columns;
            }
            require(p.columns >= 1 && p.columns <= 4);
            (*this)(p.size, p.gutter);
        });
    }

    void page(std::vector<Line>& lines) {
        list(lines, 100000, [&](Line& l) {
            unsigned face = static_cast<unsigned>(l.face);
            (*this)(l.x,
                    l.y,
                    l.size,
                    l.text,
                    face,
                    l.spacing,
                    l.image.width,
                    l.image.height,
                    l.image.rgb,
                    l.draw_width,
                    l.draw_height,
                    l.anchor,
                    l.color,
                    l.bidi);
            require(face <= 5 && l.size >= 0 && l.size <= 20000 && l.x >= -1000000 &&
                    l.x <= 1000000 && l.y >= -1000000 && l.y <= 1000000);
            l.face = static_cast<Face>(face);
            auto& im = l.image;
            require(im.width >= 0 && im.height >= 0 && im.width <= 8388608 &&
                    im.height <= 8388608 && 3ULL * im.width * im.height == im.rgb.size() &&
                    l.draw_width >= 0 && l.draw_width <= 1000000 && l.draw_height >= 0 &&
                    l.draw_height <= 1000000);
            require(l.color >= -1 && l.color <= 0xffffff);
            list(l.runs, 262144, [&](Run& r) {
                // Bit 2 of the face word identifies a layout-only hyphen.
                constexpr int discretionary = 4;
                constexpr int math = 16;
                if (!reading_) {
                    require(r.face >= 0 && r.face <= 5);
                }
                // Bit 2 is already used by older archives, so encode face 4 in bit 3
                // and face 5 in bit 5.
                int flags = (r.face == 4   ? 8
                             : r.face == 5 ? 32
                                           : r.face) |
                            (r.discretionary_hyphen ? discretionary : 0) |
                            (r.math_source.empty() ? 0 : math);
                (*this)(r.offset, r.scale, r.content, flags, r.font, r.gid, r.rise, r.advance);
                r.discretionary_hyphen = (flags & discretionary) != 0;
                if (flags & math) {
                    (*this)(r.math_source, r.math_width);
                    require(r.scale > 0 && !r.math_source.empty() && r.math_source.size() <= 8192 &&
                            r.math_width > 0 && r.math_width <= 1000000);
                }
                r.face = flags & ~(discretionary | math);
                if (r.face == 8) {
                    r.face = 4;
                }
                if (r.face == 32) {
                    r.face = 5;
                }
                require(!r.discretionary_hyphen || (r.scale == 0 && !r.gid && r.content == "-"));
                require(r.face >= 0 && r.face <= 5 && r.font >= -1 && r.font < 16 &&
                        r.gid <= 65535 && r.advance >= -1000000 && r.advance <= 1000000);
                // Vector runs are embedded as graphics operators by the PDF backend.
                if (r.scale != 0) {
                    require(r.font == -1 && r.content.find_first_not_of(
                                                "0123456789.- mlchfGreRGBgwS") == std::string::npos,
                            "invalid page outline");
                }
            });
            list(l.links, 65536, [&](LinkArea& a) {
                (*this)(a.left, a.right, a.target);
                require(a.right >= a.left);
            });
        });
    }
};

struct Index {
    Target target{};
    unsigned first = 0, count = 0;
    MediaSize media;
};

struct Manifest {
    unsigned nodes = 0, lines = 0, doc_start = 0, doc_count = 0, fonts = 0;
    std::vector<Profile> profiles;
    std::vector<Index> indexes;

    void transfer(Record& r) {
        r(nodes, lines, doc_start, doc_count, fonts);
        r.profiles(profiles);
        r.list(indexes, 256, [&](Index& i) {
            r.dimensions(i.target, i.media);
            r(i.first, i.count);
        });
        r.finish();
    }
};

inline unsigned groups(unsigned count) {
    return (count + kGroupSize - 1) / kGroupSize;
}
} // namespace typiset::book
