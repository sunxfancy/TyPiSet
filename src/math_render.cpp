#include <typiset/error.hpp>
#include "core/formula.h"
#include "core/parser.h"
#include "latex.h"
#include <cmath>
#include <memory>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <typiset/typiset.hpp>
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

#include "math-fonts.hpp"

namespace tex {
namespace {
struct OutlineFont final : Font {

    stbtt_fontinfo info{};
    float size, unit;
    std::string path;

    OutlineFont(const std::string& p, float s) : size(s), path(p) {
        if (!stbtt_InitFont(&info, font_data(std::filesystem::path(p).filename().string()), 0)) {
            throw typiset::Error(typiset::ErrorCode::math, "cannot load math font " + p);
        }
        unit = stbtt_ScaleForMappingEmToPixels(&info, s);
    }

    float getSize() const override {
        return size;
    }

    sptr<Font> deriveFont(int) const override {
        return std::make_shared<OutlineFont>(path, size);
    }

    bool operator==(const Font& other) const override {
        return this == &other;
    }

    bool operator!=(const Font& other) const override {
        return this != &other;
    }

    float advance(wchar_t c) const {
        int w;
        stbtt_GetCodepointHMetrics(&info, c, &w, nullptr);
        return unit * static_cast<float>(w);
    }
};

struct Text final : TextLayout {
    std::wstring value;
    sptr<Font> font;

    Text(std::wstring s, sptr<Font> f) : value(std::move(s)), font(std::move(f)) {}

    void getBounds(Rect& r) override {
        auto& f = static_cast<const OutlineFont&>(*font);
        r = Rect(0, -0.75f * f.size, 0, f.size);
        for (auto c : value) {
            r.w += f.advance(c);
        }
    }

    void draw(Graphics2D& g, float x, float y) override {
        auto prev = g.getFont();
        g.setFont(font.get());
        g.drawText(value, x, y);
        g.setFont(prev);
    }
};

struct Canvas final : Graphics2D {
    const Font* font = nullptr;
    color ink = 0;
    Stroke pen;
    // Affine transform: x' = m00*x + m01*y + tx, y' = m10*x + m11*y + ty.
    double m00 = 1, m01 = 0, m10 = 0, m11 = 1, tx = 0, ty = 0;
    std::string path, svg;
    int ink_up = 0, ink_down = 0;
    const Box* root = nullptr;
    std::vector<typiset::MathBreak> breaks;

    void flowBreak(const Box* box, float x, bool relation) override {
        if (box != root || path.empty()) {
            return;
        }
        int pos = static_cast<int>(std::lround(m00 * x + tx));
        int offset = static_cast<int>(path.size());
        if (pos > 0 &&
            (breaks.empty() || (breaks.back().x < pos && breaks.back().offset < offset))) {
            breaks.push_back({pos, offset, relation ? 0 : 20});
        }
    }

    void setColor(color c) override {
        ink = c;
    }

    color getColor() const override {
        return ink;
    }

    void setStroke(const Stroke& s) override {
        pen = s;
    }

    const Stroke& getStroke() const override {
        return pen;
    }

    void setStrokeWidth(float w) override {
        pen.lineWidth = w;
    }

    const Font* getFont() const override {
        return font;
    }

    void setFont(const Font* f) override {
        font = f;
    }

    void translate(float x, float y) override {
        tx += m00 * x + m01 * y;
        ty += m10 * x + m11 * y;
    }

    void scale(float x, float y) override {
        m00 *= x;
        m10 *= x;
        m01 *= y;
        m11 *= y;
    }

    void rotate(float angle) override {
        const double c = std::cos(angle);
        const double s = std::sin(angle);
        const double n00 = m00 * c + m01 * s;
        const double n01 = -m00 * s + m01 * c;
        const double n10 = m10 * c + m11 * s;
        const double n11 = -m10 * s + m11 * c;
        m00 = n00;
        m01 = n01;
        m10 = n10;
        m11 = n11;
    }

    void rotate(float angle, float px, float py) override {
        translate(px, py);
        rotate(angle);
        translate(-px, -py);
    }

    void reset() override {
        m00 = m11 = 1;
        m01 = m10 = 0;
        tx = ty = 0;
    }

    float sx() const override {
        return static_cast<float>(std::hypot(m00, m10));
    }

    float sy() const override {
        return static_cast<float>(std::hypot(m01, m11));
    }

    void point(double x, double y, char op) {
        auto px = m00 * x + m01 * y + tx;
        auto py = m10 * x + m11 * y + ty;
        if (!(std::abs(px) < 2000000 && std::abs(py) < 2000000) || path.size() > 8388500) {
            throw typiset::Error(typiset::ErrorCode::math, "math geometry too large");
        }
        // Include transformed outline bounds, even for italic and fallback
        // glyphs whose ink exceeds the nominal TeX box.
        const int y_pt = static_cast<int>(std::lround(py));
        ink_up = std::max(ink_up, -y_pt);
        ink_down = std::max(ink_down, y_pt);
        auto pair = std::to_string(std::lround(px)) + " " + std::to_string(-std::lround(py)) + " ";
        path += pair;
        svg += pair;
        if (op) {
            path += op;
            path += ' ';
        }
    }

    void move(double x, double y) {
        svg += 'M';
        point(x, y, 'm');
    }

    void line(double x, double y) {
        svg += 'L';
        point(x, y, 'l');
    }

    void close() {
        path += "h ";
        svg += 'Z';
    }

    void fill() {
        const int rgb = int(ink & 0xffffff);
        // Default TeX black is 0xff000000. Leave the current fill so a
        // paragraph colour or a leading \color prefix stays visible.
        if (rgb != 0) {
            std::ostringstream tint;
            tint.setf(std::ios::fixed);
            tint.precision(6);
            tint << ((rgb >> 16) & 255) / 255.0 << ' ' << ((rgb >> 8) & 255) / 255.0 << ' '
                 << (rgb & 255) / 255.0 << " rg ";
            path += tint.str();
        }
        path += "f ";
    }

    void drawChar(wchar_t code, float x, float y) override {
        auto& f = static_cast<const OutlineFont&>(*font);
        stbtt_vertex* data = nullptr;
        int n = stbtt_GetCodepointShape(&f.info, code, &data);
        auto free_shape = [&](stbtt_vertex* v) {
            stbtt_FreeShape(&f.info, v);
        };
        std::unique_ptr<stbtt_vertex, decltype(free_shape)> guard(data, free_shape);
        if (!n) {
            if (code == ' ') {
                return;
            }
            throw typiset::Error(typiset::ErrorCode::math,
                                 "missing math glyph " + std::to_string(code));
        }
        double last_x = 0;
        double last_y = 0;
        for (int i = 0; i < n; i++) {
            const auto& v = data[i];
            double u = x + f.unit * static_cast<float>(v.x);
            double w = y - f.unit * static_cast<float>(v.y);
            if (v.type == STBTT_vmove) {
                if (i) {
                    close();
                }
                move(u, w);
            } else if (v.type == STBTT_vline) {
                line(u, w);
            } else {
                double a = x + f.unit * static_cast<float>(v.cx);
                double b = y - f.unit * static_cast<float>(v.cy);
                svg += 'C';
                if (v.type == STBTT_vcurve) {
                    point((last_x + 2 * a) / 3, (last_y + 2 * b) / 3, 0);
                    point((u + 2 * a) / 3, (w + 2 * b) / 3, 0);
                } else {
                    point(a, b, 0);
                    point(x + f.unit * static_cast<float>(v.cx1),
                          y - f.unit * static_cast<float>(v.cy1),
                          0);
                }
                point(u, w, 'c');
            }
            last_x = u;
            last_y = w;
        }
        close();
        fill();
    }

    void drawText(const std::wstring& text, float x, float y) override {
        for (auto c : text) {
            drawChar(c, x, y);
            x += static_cast<const OutlineFont&>(*font).advance(c);
        }
    }

    void drawLine(float x, float y, float u, float v) override {
        double len = std::hypot(u - x, v - y);
        if (len == 0.0) {
            return;
        }
        double a = (v - y) * pen.lineWidth / (2 * len);
        double b = (x - u) * pen.lineWidth / (2 * len);
        move(x + a, y + b);
        line(u + a, v + b);
        line(u - a, v - b);
        line(x - a, y - b);
        close();
        fill();
    }

    void fillRect(float x, float y, float w, float h) override {
        move(x, y);
        line(x + w, y);
        line(x + w, y + h);
        line(x, y + h);
        close();
        fill();
    }

    void drawRect(float x, float y, float w, float h) override {
        drawLine(x, y, x + w, y);
        drawLine(x + w, y, x + w, y + h);
        drawLine(x + w, y + h, x, y + h);
        drawLine(x, y + h, x, y);
    }

    void drawRoundRect(float x, float y, float w, float h, float, float) override {
        drawRect(x, y, w, h);
    }

    void fillRoundRect(float x, float y, float w, float h, float, float) override {
        fillRect(x, y, w, h);
    }
};
} // namespace

Font* Font::create(const std::string& file, float size) {
    return new OutlineFont(file, size);
}

sptr<Font> Font::_create(const std::string&, int, float size) {
    return std::make_shared<OutlineFont>(LaTeX::getResRootPath() + "/fonts/latin/cmr10.ttf", size);
}

sptr<TextLayout> TextLayout::create(const std::wstring& text, const sptr<Font>& font) {
    return std::make_shared<Text>(text, font);
}
} // namespace tex

namespace typiset {
MathResult render_math(const std::string& source, MathOptions options) {
    const auto [display, column_width, font_size] = options;
    if (source.size() > 8192 || source.find_first_not_of(" \t\r\n") == std::string::npos) {
        throw typiset::Error(typiset::ErrorCode::math, "expected 1..8192 characters of TeX");
    }
    // Bound literal groups before entering the recursive TeX parser.
    int depth = 0;
    for (size_t pos = 0; pos < source.size(); ++pos) {
        if (source[pos] == '\\') {
            ++pos;
        } else if (source[pos] == '{') {
            if (++depth > 64) {
                throw typiset::Error(typiset::ErrorCode::math, "TeX groups nested too deeply");
            }
        } else if (source[pos] == '}' && --depth < 0) {
            throw typiset::Error(typiset::ErrorCode::math, "unexpected closing TeX brace");
        }
    }
    if (depth != 0) {
        throw typiset::Error(typiset::ErrorCode::math, "unclosed TeX group");
    }
    static std::mutex mutex;
    std::lock_guard lock(mutex);
    static const bool kInitialized = []() {
        tex::LaTeX::init();
        return true;
    }();
    (void)kInitialized;
    std::string tex = source;
    auto rewrite = [&](std::string_view name, std::string_view replacement) {
        std::string token = "\\" + std::string(name);
        for (size_t at = 0; (at = tex.find(token, at)) != std::string::npos;) {
            const size_t end = at + token.size();
            if (end < tex.size() &&
                ((tex[end] >= 'A' && tex[end] <= 'Z') || (tex[end] >= 'a' && tex[end] <= 'z'))) {
                at = end;
                continue;
            }
            tex.replace(at, token.size(), replacement);
            at += replacement.size();
        }
    };
    rewrite("argmin", "\\operatorname*{arg\\,min}");
    rewrite("argmax", "\\operatorname*{arg\\,max}");
    rewrite("coloneqq", ":=");
    rewrite("eqqcolon", "=:");
    rewrite("mathbbm", "\\mathbb");
    for (size_t at = 0; (at = tex.find("\\ensuremath", at)) != std::string::npos;) {
        const size_t open = tex.find('{', at + 11);
        if (open == std::string::npos) {
            break;
        }
        int depth = 0;
        size_t close = std::string::npos;
        for (size_t i = open; i < tex.size(); ++i) {
            if (tex[i] == '{') {
                ++depth;
            } else if (tex[i] == '}' && --depth == 0) {
                close = i;
                break;
            }
        }
        if (close == std::string::npos) {
            break;
        }
        tex.replace(at, close - at + 1, tex.substr(open + 1, close - open - 1));
    }
    for (size_t at = 0; (at = tex.find("\\backslashbox", at)) != std::string::npos;) {
        const size_t open = tex.find('{', at + 13);
        if (open == std::string::npos) {
            break;
        }
        auto group = [&](size_t start) {
            int depth = 0;
            for (size_t i = start; i < tex.size(); ++i) {
                if (tex[i] == '{') {
                    ++depth;
                } else if (tex[i] == '}' && --depth == 0) {
                    return i;
                }
            }
            return std::string::npos;
        };
        const size_t mid = group(open);
        if (mid == std::string::npos || mid + 1 >= tex.size() || tex[mid + 1] != '{') {
            break;
        }
        const size_t close = group(mid + 1);
        if (close == std::string::npos) {
            break;
        }
        const std::string left = tex.substr(open + 1, mid - open - 1);
        const std::string right = tex.substr(mid + 2, close - mid - 2);
        const std::string replacement =
            "\\rotatebox{45}{" + right + "}/\\rotatebox{-45}{" + left + "}";
        tex.replace(at, close - at + 1, replacement);
        at += replacement.size();
    }
    tex::Formula formula;
    try {
        tex::TeXParser parser(false, std::wstring(tex.begin(), tex.end()), &formula);
        parser.parse();
    } catch (const tex::ex_tex& e) {
        throw typiset::Error(typiset::ErrorCode::math, e.what());
    }
    const bool multline = display && source.find("\\begin{multline}") != std::string::npos;
    tex::TeXRenderBuilder builder;
    builder.setTextSize(1000).setTrueValues(true).setStyle(display ? tex::TexStyle::display
                                                                   : tex::TexStyle::text);
    if (multline && column_width > 0 && font_size > 0) {
        const float tex_width = float(column_width) * 1000.f / float(font_size);
        builder.setWidth(tex::UnitType::pixel, tex_width, tex::Alignment::center);
    } else if (multline) {
        builder.setWidth(tex::UnitType::em, 10.f, tex::Alignment::center);
    }
    std::unique_ptr<tex::TeXRender> render(builder.build(formula));
    int height = render->getHeight();
    int up = height - render->getDepth();
    int width = render->getWidth();
    tex::Canvas canvas;
    if (display) {
        canvas.root = render->rootBox();
    }
    render->draw(canvas, 0, -up);
    if (canvas.path.empty() || width <= 0) {
        throw typiset::Error(typiset::ErrorCode::math, "empty equation");
    }
    const int down = std::max(height - up, canvas.ink_down);
    up = std::max(up, canvas.ink_up);
    height = up + down;
    canvas.path.pop_back();
    while (!canvas.breaks.empty() &&
           (canvas.breaks.back().x >= width || canvas.breaks.back().offset >= canvas.path.size())) {
        canvas.breaks.pop_back();
    }
    std::string svg =
        "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 " + std::to_string(-up) + " " +
        std::to_string(width) + " " + std::to_string(height) +
        "\"><path transform=\"scale(1,-1)\" fill=\"currentColor\" d=\"" + canvas.svg + "\"/></svg>";
    return {{int(display),
             0,
             width,
             std::max(0, up),
             std::max(0, height - up),
             source,
             std::move(canvas.path),
             std::move(canvas.breaks)},
            std::move(svg)};
}
} // namespace typiset
