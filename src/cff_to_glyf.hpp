// Included in font_subset.cpp's private namespace. Convert only the already
// subsetted CFF1 or pinned CFF2 outlines, preserving glyph IDs and OpenType
// layout tables.
namespace cff {
constexpr hb_tag_t kCff1 = HB_TAG('C', 'F', 'F', ' ');
constexpr hb_tag_t kCff2 = HB_TAG('C', 'F', 'F', '2');

bool has_outlines(hb_face_t* face) {
    for (auto tag : {kCff1, kCff2}) {
        Blob table(hb_face_reference_table(face, tag), hb_blob_destroy);
        if (hb_blob_get_length(table.get())) {
            return true;
        }
    }
    return false;
}

void word(std::string& out, int value) {
    if (value < -32768 || value > 65535) {
        throw typiset::Error(typiset::ErrorCode::font, "invalid glyph field");
    }
    out += char((unsigned(value) >> 8) & 255);
    out += char(value & 255);
}

void offset(std::string& out, size_t value) {
    word(out, int(value >> 16));
    word(out, int(value & 65535));
}

struct Point {
    double x, y;

    Point mid(Point b) const {
        return {(x + b.x) / 2, (y + b.y) / 2};
    }
};

struct Vertex {
    int x, y;
    bool on;
};

struct Bounds {
    int left = 32767, bottom = 32767, right = -32768, top = -32768;

    void add(int x, int y) {
        left = std::min(left, x);
        right = std::max(right, x);
        bottom = std::min(bottom, y);
        top = std::max(top, y);
    }

    void write(std::string& s) const {
        for (int v : {left, bottom, right, top}) {
            word(s, left <= right ? v : 0);
        }
    }
};

// No allocations or exceptions across the HarfBuzz C callback boundary.
struct Outline {
    std::vector<Vertex> vertices;
    std::vector<int> ends;
    bool invalid = false;

    Outline() {
        vertices.reserve(65535);
        ends.reserve(32767);
    }

    void add(Point p, bool on = true) {
        if (vertices.size() >= 65535 ||
            !(p.x >= -32768 && p.x <= 32767 && p.y >= -32768 && p.y <= 32767)) {
            invalid = true;
            return;
        }
        vertices.push_back({int(std::round(p.x)), int(std::round(p.y)), on});
    }

    void cubic(Point a, Point b, Point c, Point d, int depth = 0) {
        if (invalid) {
            return;
        }
        // The quadratic interpolates both ends and the midpoint. Its maximum
        // per-axis error is |d-3c+3b-a|/(12 sqrt(3)), so allow < 0.5 design
        // units before rounding the resulting controls to the integer grid.
        if (std::abs(d.x - a.x + 3 * (b.x - c.x)) <= 10 &&
            std::abs(d.y - a.y + 3 * (b.y - c.y)) <= 10) {
            add({(3 * (b.x + c.x) - a.x - d.x) / 4, (3 * (b.y + c.y) - a.y - d.y) / 4}, false);
            add(d);
            return;
        }
        if (depth >= 12) {
            invalid = true;
            return;
        }
        auto ab = a.mid(b);
        auto bc = b.mid(c);
        auto cd = c.mid(d);
        auto l = ab.mid(bc);
        auto r = bc.mid(cd);
        auto m = l.mid(r);
        cubic(a, ab, l, m, depth + 1);
        cubic(m, r, cd, d, depth + 1);
    }

    void close() {
        auto start = ends.empty() ? 0 : ends.back() + 1;
        if (invalid || start >= int(vertices.size()) || ends.size() >= 32767) {
            invalid = true;
            return;
        }
        const auto& a = vertices[start];
        const auto& z = vertices.back();
        if (int(vertices.size()) > start + 1 && z.on && a.x == z.x && a.y == z.y) {
            vertices.pop_back();
        }
        // TrueType contours wind in the opposite direction to PostScript.
        std::reverse(vertices.begin() + start + 1, vertices.end());
        ends.push_back(int(vertices.size()) - 1);
    }

    void write(std::string& out, Bounds& all) {
        if (invalid ||
            (!vertices.empty() && (ends.empty() || ends.back() + 1 != int(vertices.size())))) {
            throw typiset::Error(typiset::ErrorCode::font, "invalid or oversized CFF outline");
        }
        if (vertices.empty()) {
            return;
        }
        Bounds box;
        for (auto v : vertices) {
            box.add(v.x, v.y);
        }
        all.add(box.left, box.bottom);
        all.add(box.right, box.top);
        word(out, int(ends.size()));
        box.write(out);
        for (auto i : ends) {
            word(out, i);
        }
        word(out, 0); // no TrueType hinting instructions
        for (auto v : vertices) {
            out += char(v.on);
        }
        for (auto coord : {&Vertex::x, &Vertex::y}) {
            int previous = 0;
            for (auto v : vertices) {
                int delta = v.*coord - previous;
                if (delta > 32767) {
                    throw typiset::Error(typiset::ErrorCode::font,
                                         "CFF coordinate delta out of range");
                }
                word(out, delta);
                previous = v.*coord;
            }
        }
        while (out.size() % 4) {
            out += '\0';
        }
    }
};

using Draw = std::unique_ptr<hb_draw_funcs_t, decltype(&hb_draw_funcs_destroy)>;

Draw callbacks() {
    Draw draw(hb_draw_funcs_create(), hb_draw_funcs_destroy);
    auto line = [](hb_draw_funcs_t*, void* data, hb_draw_state_t*, float x, float y, void*) {
        static_cast<Outline*>(data)->add({x, y});
    };
    hb_draw_funcs_set_move_to_func(draw.get(), line, nullptr, nullptr);
    hb_draw_funcs_set_line_to_func(draw.get(), line, nullptr, nullptr);
    hb_draw_funcs_set_cubic_to_func(
        draw.get(),
        [](hb_draw_funcs_t*,
           void* data,
           hb_draw_state_t* s,
           float x1,
           float y1,
           float x2,
           float y2,
           float x,
           float y,
           void*) {
            static_cast<Outline*>(data)->cubic(
                {s->current_x, s->current_y}, {x1, y1}, {x2, y2}, {x, y});
        },
        nullptr,
        nullptr);
    hb_draw_funcs_set_close_path_func(
        draw.get(),
        [](hb_draw_funcs_t*, void* data, hb_draw_state_t*, void*) {
            static_cast<Outline*>(data)->close();
        },
        nullptr,
        nullptr);
    return draw;
}

hb_blob_t* convert(hb_face_t* source) {
    unsigned count = hb_face_get_glyph_count(source);
    if (!count || count > 65535 || hb_ot_var_get_axis_count(source) || !has_outlines(source)) {
        throw typiset::Error(typiset::ErrorCode::font, "invalid CFF subset");
    }
    Font font(hb_font_create(source), hb_font_destroy);
    hb_ot_font_set_funcs(font.get());
    auto draw = callbacks();
    Outline outline;
    Bounds bounds;
    int points = 0;
    int contours = 0;
    std::string glyf;
    std::string loca;
    for (unsigned gid = 0; gid < count; ++gid) {
        offset(loca, glyf.size());
        outline.vertices.clear();
        outline.ends.clear();
        hb_font_draw_glyph(font.get(), gid, draw.get(), &outline);
        outline.write(glyf, bounds);
        if (glyf.size() > 128 * 1024 * 1024) {
            throw typiset::Error(typiset::ErrorCode::font, "oversized CFF conversion");
        }
        points = std::max(points, int(outline.vertices.size()));
        contours = std::max(contours, int(outline.ends.size()));
    }
    offset(loca, glyf.size());
    if (glyf.empty()) {
        glyf.resize(4); // whitespace-only subset
    }

    FontFace builder(hb_face_builder_create(), hb_face_destroy);
    auto put = [&](hb_tag_t tag, const std::string& data) {
        Blob blob(
            hb_blob_create_or_fail(
                data.data(), unsigned(data.size()), HB_MEMORY_MODE_DUPLICATE, nullptr, nullptr),
            hb_blob_destroy);
        if (!blob || !hb_face_builder_add_table(builder.get(), tag, blob.get())) {
            throw typiset::Error(typiset::ErrorCode::font, "cannot write TrueType table");
        }
    };
    unsigned total = hb_face_get_table_tags(source, 0, nullptr, nullptr);
    if (!total || total > 4095) {
        throw typiset::Error(typiset::ErrorCode::font, "invalid CFF table count");
    }
    std::vector<hb_tag_t> tags(total);
    hb_face_get_table_tags(source, 0, &total, tags.data());
    for (auto tag : tags) {
        if (tag == kCff1 || tag == kCff2 || tag == HB_TAG('m', 'a', 'x', 'p') ||
            tag == HB_TAG('V', 'O', 'R', 'G')) {
            continue;
        }
        Blob table(hb_face_reference_table(source, tag), hb_blob_destroy);
        if (tag == HB_TAG('h', 'e', 'a', 'd')) {
            unsigned len = 0;
            auto data = hb_blob_get_data(table.get(), &len);
            if (len < 54) {
                throw typiset::Error(typiset::ErrorCode::font, "invalid CFF head");
            }
            std::string head(data, len);
            std::string box;
            bounds.write(box);
            head.replace(36, 8, box);
            // The new off-curve points can shift xMin relative to the original
            // side bearing. Retain hmtx and clear the xMin == lsb guarantee.
            head[17] = char(static_cast<unsigned char>(head[17]) & ~2u);
            head[50] = 0;
            head[51] = 1; // 32-bit loca entries
            put(tag, head);
        } else if (!hb_face_builder_add_table(builder.get(), tag, table.get())) {
            throw typiset::Error(typiset::ErrorCode::font, "cannot copy OpenType table");
        }
    }
    std::string maxp;
    offset(maxp, 65536); // maxp version 1.0, simple glyphs only
    for (int v : {int(count), points, contours, 0, 0, 1}) {
        word(maxp, v);
    }
    maxp.resize(32);
    put(HB_TAG('m', 'a', 'x', 'p'), maxp);
    put(HB_TAG('g', 'l', 'y', 'f'), glyf);
    put(HB_TAG('l', 'o', 'c', 'a'), loca);
    Blob result(hb_face_reference_blob(builder.get()), hb_blob_destroy);
    FontFace check(hb_face_create_or_fail(result.get(), 0), hb_face_destroy);
    if (!check || hb_face_get_glyph_count(check.get()) != count || has_outlines(check.get())) {
        throw typiset::Error(typiset::ErrorCode::font, "invalid converted CFF subset");
    }
    return result.release();
}
} // namespace cff
