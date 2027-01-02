#include <typiset/error.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#ifdef _WIN32
#include <process.h>
#endif
#include <cstdlib>
#include <fstream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include "compiler_internal.hpp"
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#define STBI_MAX_DIMENSIONS 8192
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

namespace typiset {
namespace {

struct FigureOpts {
    bool draft = false;
    int page = 1;
    int angle = 0; // applied here only when not a right angle
    std::string origin = "c";
    int crop_x = 0, crop_y = 0, crop_w = 0, crop_h = 0;
    bool has_crop = false, auto_crop = false;
    bool clip = true;
    double trim_l = 0, trim_b = 0, trim_r = 0, trim_t = 0;
    bool has_trim = false;
    double vp_x0 = 0, vp_y0 = 0, vp_x1 = 0, vp_y1 = 0;
    bool has_viewport = false;
};

std::string slurp(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), {});
}

void budget_check(int w, int h, size_t remaining) {
    if (w < 1 || h < 1 || w > 8192 || h > 8192 || 3ULL * w * h > 8388608 ||
        3ULL * w * h > remaining) {
        throw Error(ErrorCode::source, "invalid figure or RGB budget exceeded");
    }
}

Raster from_rgba(const unsigned char* rgba, int w, int h, size_t& remaining) {
    budget_check(w, h, remaining);
    Raster out{w, h, {}};
    remaining -= 3ULL * w * h;
    out.rgb.reserve(3ULL * w * h);
    for (int i = 0; i < w * h; i++) {
        auto pixel = rgba + 4 * i;
        for (int k = 0; k < 3; k++) {
            out.rgb.push_back(char(255 - ((255 - pixel[k]) * pixel[3] + 127) / 255));
        }
    }
    return out;
}

Raster solid(int w, int h, unsigned char r, unsigned char g, unsigned char b, size_t& remaining) {
    budget_check(w, h, remaining);
    Raster out{w, h, std::string(3ULL * w * h, '\0')};
    remaining -= 3ULL * w * h;
    for (int i = 0; i < w * h; i++) {
        out.rgb[3 * i] = char(r);
        out.rgb[3 * i + 1] = char(g);
        out.rgb[3 * i + 2] = char(b);
    }
    return out;
}

void put(Raster& img, int x, int y, unsigned char r, unsigned char g, unsigned char b) {
    if (x < 0 || y < 0 || x >= img.width || y >= img.height) {
        return;
    }
    auto i = 3ULL * (y * img.width + x);
    img.rgb[i] = char(r);
    img.rgb[i + 1] = char(g);
    img.rgb[i + 2] = char(b);
}

Raster draft_box(int w, int h, size_t& remaining) {
    auto img = solid(std::max(8, w), std::max(8, h), 245, 245, 245, remaining);
    for (int x = 0; x < img.width; x++) {
        put(img, x, 0, 40, 40, 40);
        put(img, x, img.height - 1, 40, 40, 40);
    }
    for (int y = 0; y < img.height; y++) {
        put(img, 0, y, 40, 40, 40);
        put(img, img.width - 1, y, 40, 40, 40);
    }
    for (int i = 0; i < std::min(img.width, img.height); i++) {
        put(img,
            i * (img.width - 1) / std::max(1, std::min(img.width, img.height) - 1),
            i * (img.height - 1) / std::max(1, std::min(img.width, img.height) - 1),
            120,
            120,
            120);
    }
    return img;
}

Raster decode_raster(const std::string& data, size_t& remaining) {
    int w = 0;
    int h = 0;
    int c = 0;
    if (data.empty() ||
        !stbi_info_from_memory(
            reinterpret_cast<const unsigned char*>(data.data()), int(data.size()), &w, &h, &c)) {
        throw Error(ErrorCode::source, "invalid figure or RGB budget exceeded");
    }
    budget_check(w, h, remaining);
    std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> rgba(
        stbi_load_from_memory(
            reinterpret_cast<const unsigned char*>(data.data()), int(data.size()), &w, &h, &c, 4),
        stbi_image_free);
    if (!rgba) {
        throw Error(ErrorCode::source, "cannot decode figure");
    }
    return from_rgba(rgba.get(), w, h, remaining);
}

std::string lower_ext(const std::string& name) {
    auto dot = name.find_last_of('.');
    if (dot == std::string::npos) {
        return {};
    }
    std::string ext = name.substr(dot);
    for (char& c : ext) {
        if (c >= 'A' && c <= 'Z') {
            c = char(c - 'A' + 'a');
        }
    }
    return ext;
}

int parse_int(std::string_view text, int lo, int hi, const char* what) {
    if (text.empty() || text.size() > 8) {
        throw Error(ErrorCode::source, what);
    }
    int sign = 1;
    size_t i = 0;
    if (text[0] == '-') {
        sign = -1;
        i = 1;
    }
    if (i == text.size()) {
        throw Error(ErrorCode::source, what);
    }
    long v = 0;
    for (; i < text.size(); i++) {
        if (text[i] < '0' || text[i] > '9') {
            throw Error(ErrorCode::source, what);
        }
        v = v * 10 + (text[i] - '0');
        if (v > 100000) {
            throw Error(ErrorCode::source, what);
        }
    }
    v *= sign;
    if (v < lo || v > hi) {
        throw Error(ErrorCode::source, what);
    }
    return int(v);
}

FigureOpts parse_fragment(std::string_view fragment) {
    FigureOpts opt;
    while (!fragment.empty()) {
        auto sep = fragment.find(';');
        auto item = fragment.substr(0, sep);
        fragment = sep == fragment.npos ? std::string_view{} : fragment.substr(sep + 1);
        if (item.empty()) {
            throw Error(ErrorCode::source, "invalid figure option");
        }
        auto eq = item.find('=');
        if (eq == item.npos) {
            throw Error(ErrorCode::source, "invalid figure option");
        }
        auto key = item.substr(0, eq);
        auto value = item.substr(eq + 1);
        if (key == "draft") {
            if (value != "0" && value != "1") {
                throw Error(ErrorCode::source, "expected draft=0 or draft=1");
            }
            opt.draft = value == "1";
        } else if (key == "page") {
            opt.page = parse_int(value, 1, 999, "expected PDF page from 1 to 999");
        } else if (key == "angle") {
            opt.angle = parse_int(value, -360, 360, "expected angle from -360 to 360");
        } else if (key == "origin") {
            if (value != "c" && value != "l" && value != "r" && value != "t" && value != "b" &&
                value != "lt" && value != "lb" && value != "rt" && value != "rb" && value != "tl" &&
                value != "bl" && value != "tr" && value != "br") {
                throw Error(ErrorCode::source, "invalid rotation origin");
            }
            opt.origin = std::string(value);
        } else if (key == "height" || key == "totalheight" || key == "scale" || key == "widthpt" ||
                   key == "keepaspectratio" || key == "capalign" || key == "capstyle" ||
                   key == "capmargin" || key == "capfont" || key == "caplabelfont") {
            // Layout keys travel with the figure path and are applied after decode.
        } else if (key == "clip") {
            if (value != "0" && value != "1") {
                throw Error(ErrorCode::source, "expected clip=0 or clip=1");
            }
            opt.clip = value == "1";
        } else if (key == "trim" || key == "viewport") {
            double parts[4] = {};
            std::string storage(value);
            size_t start = 0;
            for (int n = 0; n < 4; n++) {
                auto comma = storage.find(',', start);
                if ((n < 3) != (comma != std::string::npos)) {
                    throw Error(ErrorCode::source, "expected four trim or viewport values");
                }
                auto token = storage.substr(
                    start, comma == std::string::npos ? std::string::npos : comma - start);
                char* end = nullptr;
                parts[n] = std::strtod(token.c_str(), &end);
                if (!end || end == token.c_str() || !std::isfinite(parts[n])) {
                    throw Error(ErrorCode::source, "expected four trim or viewport values");
                }
                start = comma == std::string::npos ? storage.size() : comma + 1;
            }
            if (key == "trim") {
                opt.has_trim = true;
                opt.trim_l = parts[0];
                opt.trim_b = parts[1];
                opt.trim_r = parts[2];
                opt.trim_t = parts[3];
            } else {
                opt.has_viewport = true;
                opt.vp_x0 = parts[0];
                opt.vp_y0 = parts[1];
                opt.vp_x1 = parts[2];
                opt.vp_y1 = parts[3];
            }
        } else if (key == "crop" && value == "auto") {
            opt.auto_crop = true;
        } else if (key == "crop") {
            int parts[4] = {};
            std::string storage(value);
            size_t start = 0;
            for (int n = 0; n < 4; n++) {
                auto comma = storage.find(',', start);
                if ((n < 3) != (comma != std::string::npos)) {
                    throw Error(ErrorCode::source,
                                "expected crop=x,y,width,height in source pixels");
                }
                auto token = storage.substr(
                    start, comma == std::string::npos ? std::string::npos : comma - start);
                parts[n] =
                    parse_int(token, 0, 8192, "expected crop=x,y,width,height in source pixels");
                start = comma == std::string::npos ? storage.size() : comma + 1;
            }
            if (!parts[2] || !parts[3]) {
                throw Error(ErrorCode::source, "Crop dimensions must be positive");
            }
            opt.has_crop = true;
            opt.crop_x = parts[0];
            opt.crop_y = parts[1];
            opt.crop_w = parts[2];
            opt.crop_h = parts[3];
        } else {
            throw Error(ErrorCode::source, "invalid figure option");
        }
    }
    return opt;
}

Raster crop_raster(const Raster& src, int x, int y, int w, int h, size_t& remaining) {
    if (x < 0 || y < 0 || w < 1 || h < 1 || x > src.width - w || y > src.height - h) {
        throw Error(ErrorCode::source, "crop exceeds source dimensions");
    }
    budget_check(w, h, remaining + src.rgb.size());
    Raster out{w, h, std::string(3ULL * w * h, '\0')};
    for (int row = 0; row < h; row++) {
        std::copy_n(src.rgb.data() + 3ULL * ((y + row) * src.width + x),
                    3ULL * w,
                    out.rgb.data() + 3ULL * row * w);
    }
    remaining += src.rgb.size();
    remaining -= out.rgb.size();
    return out;
}

void origin_point(const std::string& origin, int w, int h, double& ox, double& oy) {
    ox = w / 2.0;
    oy = h / 2.0;
    if (origin.find('l') != std::string::npos) {
        ox = 0;
    }
    if (origin.find('r') != std::string::npos) {
        ox = w;
    }
    if (origin.find('t') != std::string::npos) {
        oy = 0;
    }
    if (origin.find('b') != std::string::npos) {
        oy = h;
    }
}

Raster rotate_raster(const Raster& src, int angle, const std::string& origin, size_t& remaining) {
    if (angle % 360 == 0) {
        return src;
    }
    const double rad = angle * 3.14159265358979323846 / 180.0;
    const double c = std::cos(rad);
    const double s = std::sin(rad);
    double ox;
    double oy;
    origin_point(origin, src.width, src.height, ox, oy);
    auto map = [&](double x, double y, double& xr, double& yr) {
        const double dx = x - ox;
        const double dy = y - oy;
        xr = ox + c * dx + s * dy;
        yr = oy - s * dx + c * dy;
    };
    double xs[4];
    double ys[4];
    map(0, 0, xs[0], ys[0]);
    map(src.width, 0, xs[1], ys[1]);
    map(0, src.height, xs[2], ys[2]);
    map(src.width, src.height, xs[3], ys[3]);
    double minx = xs[0];
    double maxx = xs[0];
    double miny = ys[0];
    double maxy = ys[0];
    for (int i = 1; i < 4; i++) {
        minx = std::min(minx, xs[i]);
        maxx = std::max(maxx, xs[i]);
        miny = std::min(miny, ys[i]);
        maxy = std::max(maxy, ys[i]);
    }
    // Keep the unrotated frame in the canvas so a non-centre origin changes
    // the exported figure size instead of collapsing to the same tight box.
    const double left = std::min(0.0, minx);
    const double top = std::min(0.0, miny);
    const double right = std::max(double(src.width), maxx);
    const double bottom = std::max(double(src.height), maxy);
    const int w = std::max(1, int(std::ceil(right - left)));
    const int h = std::max(1, int(std::ceil(bottom - top)));
    const double oxc = src.width / 2.0;
    const double oyc = src.height / 2.0;
    auto map_center = [&](double x, double y, double& xr, double& yr) {
        const double dx = x - oxc;
        const double dy = y - oyc;
        xr = oxc + c * dx + s * dy;
        yr = oyc - s * dx + c * dy;
    };
    double xs_c[4];
    double ys_c[4];
    map_center(0, 0, xs_c[0], ys_c[0]);
    map_center(src.width, 0, xs_c[1], ys_c[1]);
    map_center(0, src.height, xs_c[2], ys_c[2]);
    map_center(src.width, src.height, xs_c[3], ys_c[3]);
    double minx_c = xs_c[0];
    double miny_c = ys_c[0];
    for (int i = 1; i < 4; i++) {
        minx_c = std::min(minx_c, xs_c[i]);
        miny_c = std::min(miny_c, ys_c[i]);
    }
    const double left_c = std::min(0.0, minx_c);
    const double top_c = std::min(0.0, miny_c);
    double maxx_c = xs_c[0];
    double maxy_c = ys_c[0];
    for (int i = 1; i < 4; i++) {
        maxx_c = std::max(maxx_c, xs_c[i]);
        maxy_c = std::max(maxy_c, ys_c[i]);
    }
    const double right_c = std::max(double(src.width), maxx_c);
    const double bottom_c = std::max(double(src.height), maxy_c);
    budget_check(w, h, remaining + src.rgb.size());
    Raster out{w, h, std::string(3ULL * w * h, char(255))};
    out.pivot_x = int(std::lround(left - left_c));
    out.pivot_y = int(std::lround(top - top_c));
    out.ref_width = std::max(1, int(std::ceil(right_c - left_c)));
    out.ref_height = std::max(1, int(std::ceil(bottom_c - top_c)));
    remaining += src.rgb.size();
    remaining -= out.rgb.size();
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            const double xr = x + left;
            const double yr = y + top;
            const double dx = xr - ox;
            const double dy = yr - oy;
            const double sx = ox + c * dx - s * dy;
            const double sy = oy + s * dx + c * dy;
            const int x0 = int(std::floor(sx));
            const int y0 = int(std::floor(sy));
            if (x0 < 0 || y0 < 0 || x0 + 1 >= src.width || y0 + 1 >= src.height) {
                if (sx >= 0 && sy >= 0 && sx < src.width && sy < src.height) {
                    const int xi = std::min(src.width - 1, std::max(0, int(sx)));
                    const int yi = std::min(src.height - 1, std::max(0, int(sy)));
                    auto i = 3ULL * (yi * src.width + xi);
                    put(out,
                        x,
                        y,
                        (unsigned char)src.rgb[i],
                        (unsigned char)src.rgb[i + 1],
                        (unsigned char)src.rgb[i + 2]);
                }
                continue;
            }
            const double fx = sx - x0;
            const double fy = sy - y0;
            unsigned char rgb[3];
            for (int k = 0; k < 3; k++) {
                auto at = [&](int xx, int yy) {
                    return (unsigned char)src.rgb[3ULL * (yy * src.width + xx) + k];
                };
                const double v = (1 - fx) * (1 - fy) * at(x0, y0) + fx * (1 - fy) * at(x0 + 1, y0) +
                                 (1 - fx) * fy * at(x0, y0 + 1) + fx * fy * at(x0 + 1, y0 + 1);
                rgb[k] = (unsigned char)std::lround(v);
            }
            put(out, x, y, rgb[0], rgb[1], rgb[2]);
        }
    }
    return out;
}

// Minimal SVG rasterizer for a bounded authoring subset.
struct SvgPaint {
    int r = 0, g = 0, b = 0;
    bool none = false;
};

SvgPaint parse_color(std::string_view text) {
    SvgPaint p;
    if (text == "none") {
        p.none = true;
        return p;
    }
    if (text == "black") {
        return p;
    }
    if (text == "white") {
        p.r = p.g = p.b = 255;
        return p;
    }
    if (text == "red") {
        p.r = 200;
        return p;
    }
    if (text.size() == 7 && text[0] == '#') {
        auto hex = [&](char c) {
            if (c >= '0' && c <= '9') {
                return c - '0';
            }
            if (c >= 'a' && c <= 'f') {
                return c - 'a' + 10;
            }
            if (c >= 'A' && c <= 'F') {
                return c - 'A' + 10;
            }
            throw Error(ErrorCode::source, "invalid SVG colour");
        };
        p.r = hex(text[1]) * 16 + hex(text[2]);
        p.g = hex(text[3]) * 16 + hex(text[4]);
        p.b = hex(text[5]) * 16 + hex(text[6]);
        return p;
    }
    throw Error(ErrorCode::source, "unsupported SVG colour");
}

std::string attr(std::string_view tag, std::string_view key) {
    auto pat = std::string(key) + "=";
    auto pos = tag.find(pat);
    if (pos == tag.npos) {
        return {};
    }
    pos += pat.size();
    if (pos >= tag.size() || (tag[pos] != '"' && tag[pos] != '\'')) {
        throw Error(ErrorCode::source, "invalid SVG attribute");
    }
    char q = tag[pos++];
    auto end = tag.find(q, pos);
    if (end == tag.npos) {
        throw Error(ErrorCode::source, "unclosed SVG attribute");
    }
    return std::string(tag.substr(pos, end - pos));
}

double num_attr(std::string_view tag, std::string_view key, double fallback) {
    auto v = attr(tag, key);
    if (v.empty()) {
        return fallback;
    }
    char* end = nullptr;
    double n = std::strtod(v.c_str(), &end);
    if (!end || end == v.c_str() || !std::isfinite(n) || n < -8192 || n > 8192) {
        throw Error(ErrorCode::source, "invalid SVG number");
    }
    return n;
}

void fill_rect(Raster& img, int x, int y, int w, int h, SvgPaint p) {
    if (p.none) {
        return;
    }
    for (int yy = y; yy < y + h; yy++) {
        for (int xx = x; xx < x + w; xx++) {
            put(img, xx, yy, (unsigned char)p.r, (unsigned char)p.g, (unsigned char)p.b);
        }
    }
}

void fill_circle(Raster& img, double cx, double cy, double r, SvgPaint p) {
    if (p.none || r <= 0) {
        return;
    }
    int x0 = int(std::floor(cx - r));
    int x1 = int(std::ceil(cx + r));
    int y0 = int(std::floor(cy - r));
    int y1 = int(std::ceil(cy + r));
    for (int y = y0; y <= y1; y++) {
        for (int x = x0; x <= x1; x++) {
            double dx = x + 0.5 - cx;
            double dy = y + 0.5 - cy;
            if (dx * dx + dy * dy <= r * r) {
                put(img, x, y, (unsigned char)p.r, (unsigned char)p.g, (unsigned char)p.b);
            }
        }
    }
}

Raster decode_svg(const std::string& data, size_t& remaining) {
    if (data.size() > 1024 * 1024 || data.find("<svg") == std::string::npos) {
        throw Error(ErrorCode::source, "invalid SVG figure");
    }
    auto open = data.find("<svg");
    auto close = data.find('>', open);
    if (close == std::string::npos) {
        throw Error(ErrorCode::source, "invalid SVG figure");
    }
    auto tag = std::string_view(data).substr(open, close - open);
    int w = int(num_attr(tag, "width", 0));
    int h = int(num_attr(tag, "height", 0));
    auto vb = attr(tag, "viewBox");
    if ((!w || !h) && !vb.empty()) {
        std::istringstream in(vb);
        double a;
        double b;
        double vw;
        double vh;
        if (!(in >> a >> b >> vw >> vh) || vw < 1 || vh < 1) {
            throw Error(ErrorCode::source, "invalid SVG viewBox");
        }
        w = int(vw);
        h = int(vh);
    }
    if (w < 1) {
        w = 200;
    }
    if (h < 1) {
        h = 200;
    }
    auto img = solid(w, h, 255, 255, 255, remaining);
    size_t pos = close + 1;
    int shapes = 0;
    while (pos < data.size()) {
        auto lt = data.find('<', pos);
        if (lt == std::string::npos) {
            break;
        }
        auto gt = data.find('>', lt);
        if (gt == std::string::npos) {
            throw Error(ErrorCode::source, "unclosed SVG tag");
        }
        auto el = std::string_view(data).substr(lt + 1, gt - lt - 1);
        pos = gt + 1;
        if (el.starts_with("/") || el.starts_with("!") || el.starts_with("svg")) {
            continue;
        }
        if (++shapes > 256) {
            throw Error(ErrorCode::source, "SVG figure has too many shapes");
        }
        auto fill = attr(el, "fill");
        SvgPaint paint = fill.empty() ? SvgPaint{0, 0, 0, false} : parse_color(fill);
        if (el.starts_with("rect")) {
            fill_rect(img,
                      int(num_attr(el, "x", 0)),
                      int(num_attr(el, "y", 0)),
                      int(num_attr(el, "width", 0)),
                      int(num_attr(el, "height", 0)),
                      paint);
        } else if (el.starts_with("circle")) {
            fill_circle(
                img, num_attr(el, "cx", 0), num_attr(el, "cy", 0), num_attr(el, "r", 0), paint);
        } else if (el.starts_with("line")) {
            int x1 = int(num_attr(el, "x1", 0));
            int y1 = int(num_attr(el, "y1", 0));
            int x2 = int(num_attr(el, "x2", 0));
            int y2 = int(num_attr(el, "y2", 0));
            int steps = std::max(std::abs(x2 - x1), std::abs(y2 - y1));
            auto stroke = attr(el, "stroke");
            SvgPaint ink = stroke.empty() ? paint : parse_color(stroke);
            for (int i = 0; i <= steps; i++) {
                int x = steps ? x1 + (x2 - x1) * i / steps : x1;
                int y = steps ? y1 + (y2 - y1) * i / steps : y1;
                put(img, x, y, (unsigned char)ink.r, (unsigned char)ink.g, (unsigned char)ink.b);
            }
        } else {
            throw Error(ErrorCode::source, "unsupported SVG element");
        }
    }
    return img;
}

Raster decode_pdf(const std::filesystem::path& path, int page, size_t& remaining) {
    auto tmp = std::filesystem::temp_directory_path() /
               ("typiset-pdf-" + std::to_string(std::rand()) + ".png");
    constexpr std::string_view script =
        "import fitz,sys; d=fitz.open(sys.argv[1]); p=int(sys.argv[2]); "
        "assert 1<=p<=d.page_count; "
        "pix=d[p-1].get_pixmap(matrix=fitz.Matrix(2,2), alpha=False); "
        "assert pix.width<=8192 and pix.height<=8192; pix.save(sys.argv[3])";
#ifdef _WIN32
    // The Windows CRT joins spawn arguments into a command line. Quote each
    // path and the script, bypassing cmd.exe and its metacharacter expansion.
    const auto code = L"\"" + std::wstring(script.begin(), script.end()) + L"\"";
    const auto input = L"\"" + path.wstring() + L"\"";
    const auto output = L"\"" + tmp.wstring() + L"\"";
    const auto rc = _wspawnlp(_P_WAIT,
                              L"python",
                              L"python",
                              L"-c",
                              code.c_str(),
                              input.c_str(),
                              std::to_wstring(page).c_str(),
                              output.c_str(),
                              static_cast<const wchar_t*>(nullptr));
#else
    if (path.string().find('\'') != std::string::npos ||
        tmp.string().find('\'') != std::string::npos) {
        throw Error(ErrorCode::source, "invalid figure path or size");
    }
    std::ostringstream cmd;
    cmd << "python3 -c \"" << script << "\" '" << path.string() << "' " << page << " '"
        << tmp.string() << "'";
    const int rc = std::system(cmd.str().c_str());
#endif
    std::string data;
    try {
        data = slurp(tmp);
        std::filesystem::remove(tmp);
    } catch (...) {
        std::filesystem::remove(tmp);
        throw;
    }
    if (rc != 0 || data.empty()) {
        throw Error(ErrorCode::source, "cannot decode PDF figure");
    }
    return decode_raster(data, remaining);
}

} // namespace

std::string read_manuscript_file(const std::filesystem::path& root, const std::string& name) {
    namespace fs = std::filesystem;
    if (root.empty() || name.empty() || fs::path(name).has_root_path() ||
        name.find(':') != std::string::npos || name.find("..") != std::string::npos) {
        throw Error(ErrorCode::source,
                    "manuscript file requires a relative path and document root");
    }
    auto base = fs::canonical(root);
    auto path = fs::canonical(base / name);
    auto relative = path.lexically_relative(base);
    if (relative.empty() || *relative.begin() == ".." || !fs::is_regular_file(path)) {
        throw Error(ErrorCode::source, "invalid manuscript file path");
    }
    const auto size = fs::file_size(path);
    if (size > 1024 * 1024) {
        throw Error(ErrorCode::source, "manuscript file exceeds 1 MiB");
    }
    return slurp(path);
}

Raster read_figure(const std::filesystem::path& root, const std::string& name, size_t& remaining) {
    namespace fs = std::filesystem;
    if (root.empty() || name.empty() || fs::path(name).has_root_path() ||
        name.find(':') != name.npos) {
        throw Error(ErrorCode::source, "figure requires a relative path and document root");
    }
    std::string file = name;
    FigureOpts opt;
    auto hash = name.find('#');
    if (hash != std::string::npos) {
        file = name.substr(0, hash);
        opt = parse_fragment(name.substr(hash + 1));
        if (file.empty()) {
            throw Error(ErrorCode::source, "figure requires a relative path and document root");
        }
    }
    auto base = fs::canonical(root);
    auto path = fs::canonical(base / file);
    auto relative = path.lexically_relative(base);
    if (relative.empty() || *relative.begin() == ".." || !fs::is_regular_file(path) ||
        fs::file_size(path) > 16 * 1024 * 1024) {
        throw Error(ErrorCode::source, "invalid figure path or size");
    }
    auto ext = lower_ext(file);
    Raster out;
    if (opt.draft && ext != ".pdf" && ext != ".svg") {
        auto data = slurp(path);
        out = decode_raster(data, remaining);
        remaining += out.rgb.size();
        out = draft_box(out.width, out.height, remaining);
    } else if (ext == ".svg") {
        out = decode_svg(slurp(path), remaining);
        if (opt.draft) {
            remaining += out.rgb.size();
            out = draft_box(out.width, out.height, remaining);
        }
    } else if (ext == ".pdf") {
        out = decode_pdf(path, opt.page, remaining);
        if (opt.draft) {
            remaining += out.rgb.size();
            out = draft_box(out.width, out.height, remaining);
        }
    } else {
        if (opt.page != 1) {
            throw Error(ErrorCode::source, "page= applies only to PDF figures");
        }
        out = decode_raster(slurp(path), remaining);
    }
    if (opt.auto_crop) {
        // Only discard pure white. Keep a pixel of breathing room around ink.
        int left = out.width;
        int right = 0;
        int top = out.height;
        int bottom = 0;
        for (int y = 0; y < out.height; ++y) {
            for (int x = 0; x < out.width; ++x) {
                const auto pixel = out.rgb.data() + 3ULL * (y * out.width + x);
                if (pixel[0] == char(255) && pixel[1] == char(255) && pixel[2] == char(255)) {
                    continue;
                }
                left = std::min(left, std::max(0, x - 1));
                right = std::max(right, std::min(out.width, x + 2));
                top = std::min(top, std::max(0, y - 1));
                bottom = std::max(bottom, std::min(out.height, y + 2));
            }
        }
        if (right > left && (right - left < out.width || bottom - top < out.height)) {
            out = crop_raster(out, left, top, right - left, bottom - top, remaining);
        }
    }
    if (opt.has_crop) {
        out = crop_raster(out, opt.crop_x, opt.crop_y, opt.crop_w, opt.crop_h, remaining);
    }
    if (opt.has_viewport && opt.clip) {
        const int x = std::max(0, int(std::lround(opt.vp_x0)));
        const int y = std::max(0, out.height - int(std::lround(opt.vp_y1)));
        const int w = std::max(1, int(std::lround(opt.vp_x1 - opt.vp_x0)));
        const int h = std::max(1, int(std::lround(opt.vp_y1 - opt.vp_y0)));
        out = crop_raster(
            out, x, y, std::min(w, out.width - x), std::min(h, out.height - y), remaining);
    } else if (opt.has_trim && opt.clip) {
        const int x = std::max(0, int(std::lround(opt.trim_l)));
        const int y = std::max(0, int(std::lround(opt.trim_t)));
        const int w = out.width - x - std::max(0, int(std::lround(opt.trim_r)));
        const int h = out.height - y - std::max(0, int(std::lround(opt.trim_b)));
        out = crop_raster(out, x, y, w, h, remaining);
    }
    if (opt.angle % 360 != 0) {
        out = rotate_raster(out, opt.angle, opt.origin, remaining);
    }
    return out;
}
} // namespace typiset
