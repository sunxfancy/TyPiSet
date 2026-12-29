#include "boxes.hpp"
#include <algorithm>
#include <stdexcept>
#include <typiset/typiset.hpp>

namespace typiset {
Profile resolve(const Document& d, Target t) {
    if (t.width < 120 || t.height < 120 || t.width > 20000 || t.height > 20000) {
        throw std::runtime_error("target outside 120..20000 pt");
    }
    for (auto p : d.profiles) {
        if (p.target == t) {
            return p;
        }
    }
    return {t, std::min({36, t.width / 12, t.height / 12}), 1, 12};
}

bool extended(const Document&);
bool has_math(const Document&);
Layout typeset(const Document&, Profile);

Layout layout(const Document& d, Target t) {
    validate(d);
    auto p = resolve(d, t);
    if (d.article || has_math(d) || extended(d)) {
        return typeset(d, p);
    }
    Layout out{t, {{}}};
    out.media = p.media;
    const int width = (t.width - 2 * p.margin - 16 * (p.columns - 1)) / p.columns;
    int col = 0;
    int y = p.margin;
    for (auto& b : d.blocks) {
        int size = b.level ? p.size + (7 - b.level) * p.size / 8 : p.size;
        // Courier advances by 600 thousandths of an em.
        size_t cap = static_cast<size_t>(width * 5 / (size * 3));
        size_t start = 0;
        if (!cap) {
            throw std::runtime_error("column too narrow for text");
        }
        while (start < b.text.size()) {
            size_t end = std::min(start + cap, b.text.size());
            if (end < b.text.size()) {
                auto space = b.text.rfind(' ', end);
                if (space != std::string::npos && space > start) {
                    end = space;
                }
            }
            int step = size + size / 3;
            flow::Box box{{0, 0, size, b.text.substr(start, end - start)},
                          step,
                          start ? 0 : p.size / 2,
                          false};
            if (y + box.extent(y == p.margin) > t.height - p.margin) {
                y = p.margin;
                if (++col == p.columns) {
                    col = 0;
                    out.pages.emplace_back();
                }
            }
            y += box.extent(y == p.margin);
            box.place(out.pages.back(), p.margin + col * (width + 16), y - box.height);
            start = end;
            while (start < b.text.size() && b.text[start] == ' ') {
                ++start;
            }
        }
    }
    return out;
}
} // namespace typiset
