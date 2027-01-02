#include <typiset/error.hpp>
#include "document_limits.hpp"
#include "color_mix.hpp"
#include "path_utf8.hpp"
#include "page_units.hpp"
#include <array>
#include <algorithm>
#include <charconv>
#include <cmath>
#include <fstream>
#include <map>
#include <memory>
#include <regex>
#include <sass.h>
#include <sass2scss.h>
#include <set>
#include <cstdio>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <typiset/typiset.hpp>
#include <unordered_set>

namespace typiset {
namespace fs = std::filesystem;

namespace {
std::string load(const fs::path& file) {
    std::ifstream in(file);
    if (!in || fs::file_size(file) > 1024 * 1024) {
        throw Error(ErrorCode::io, "missing or oversized stylesheet", {.source = path_utf8(file)});
    }
    std::string src(std::istreambuf_iterator<char>(in), {});
    if (file.extension() == ".scss") {
        return src;
    }
    if (file.extension() != ".sass") {
        throw Error(ErrorCode::style, "expected .sass or .scss");
    }
    std::unique_ptr<char, decltype(&sass_free_memory)> converted(sass2scss(src.c_str(), 0),
                                                                 sass_free_memory);
    if (!converted) {
        throw Error(ErrorCode::style, "Sass conversion failed");
    }
    return converted.get();
}

// LibSass predates modules. Lower a local parameterized partial into
// assignments, its !default variables, and unqualified mixin calls.
std::string expand(const fs::path& file, std::set<fs::path>& chain) {
    if (chain.size() >= 16) {
        throw Error(ErrorCode::style, "stylesheet nesting limit exceeded");
    }
    if (!chain.insert(fs::weakly_canonical(file)).second) {
        throw Error(ErrorCode::style, "cyclic @use: " + path_utf8(file));
    }
    auto src = load(file);
    const std::regex use(R"rx(^\s*@use\s+["']([\w-]+)["']\s*(?:with\s*\(([^)]*)\))?\s*;)rx");
    std::smatch m;
    if (!std::regex_search(src, m, use)) {
        return src;
    }
    std::string name = m[1];
    std::string args = m[2];
    std::string body = m.suffix();
    // Prefer partials as before, then allow a sibling template as a base.
    fs::path partial;
    for (const auto& candidate :
         {"_" + name + ".scss", "_" + name + ".sass", name + ".scss", name + ".sass"}) {
        auto path = file.parent_path() / candidate;
        if (fs::is_regular_file(path)) {
            partial = path;
            break;
        }
    }
    if (partial.empty()) {
        throw Error(ErrorCode::style, "missing stylesheet module: " + name);
    }
    std::string settings;
    std::istringstream stream(args);
    for (std::string arg; std::getline(stream, arg, ',');) {
        if (!std::regex_match(
                arg,
                std::regex(R"(\s*\$[\w-]+\s*:\s*[-+]?\d+(?:\.\d+)?(?:pt|pc|px|in|mm|cm)?\s*)"))) {
            throw Error(ErrorCode::style, "expected numeric @use parameter");
        }
        settings += arg + ";\n";
    }
    body = std::regex_replace(body, std::regex("@include\\s+" + name + "\\."), "@include ");
    return settings + expand(partial, chain) + "\n" + body;
}

// Normalize absolute units once after Sass evaluation, independently of locale.
int millipoints(std::string_view token) {
    if (token == "0") {
        return 0;
    }
    if (token.empty() || token.size() > 48 || token.front() == '-') {
        throw Error(ErrorCode::style, "invalid page length");
    }
    double value = 0;
    auto end = token.data() + token.size();
    const auto [ptr, error] = std::from_chars(token.data(), end, value, std::chars_format::fixed);
    if (error != std::errc{} || !std::isfinite(value) || value < 0) {
        throw Error(ErrorCode::style, "invalid page length");
    }
    std::string unit(ptr, end);
    for (char& c : unit) {
        if (c >= 'A' && c <= 'Z') {
            c = char(c + 32);
        }
    }
    static const std::map<std::string, double> kUnits{
        {"pt", 1}, {"pc", 12}, {"in", 72}, {"cm", 72 / 2.54}, {"mm", 72 / 25.4}, {"px", 0.75}};
    if (!kUnits.contains(unit)) {
        throw Error(ErrorCode::style, "expected absolute page length");
    }
    auto points = std::round(value * kUnits.at(unit) * 1000);
    if (points > 20000000) {
        throw Error(ErrorCode::style, "page length exceeds 20000pt");
    }
    return static_cast<int>(points);
}

int page_length(std::string_view token) {
    return page_units::points(millipoints(token));
}

MediaSize page_size(std::string value) {
    for (char& c : value) {
        if (c >= 'A' && c <= 'Z') {
            c = char(c + 32);
        }
    }
    std::istringstream input(value);
    std::string first;
    std::string second;
    std::string extra;
    input >> first >> second;
    if (input >> extra) {
        throw Error(ErrorCode::style, "too many page size values");
    }
    if (first == "landscape" || first == "portrait") {
        std::swap(first, second);
    }
    static const std::map<std::string, MediaSize> kPapers{
        {"a0", {millipoints("841mm"), millipoints("1189mm")}},
        {"a1", {millipoints("594mm"), millipoints("841mm")}},
        {"a2", {millipoints("420mm"), millipoints("594mm")}},
        {"a3", {millipoints("297mm"), millipoints("420mm")}},
        {"a4", {millipoints("210mm"), millipoints("297mm")}},
        {"a5", {millipoints("148mm"), millipoints("210mm")}},
        {"a6", {millipoints("105mm"), millipoints("148mm")}},
        {"b0", {millipoints("1000mm"), millipoints("1414mm")}},
        {"b1", {millipoints("707mm"), millipoints("1000mm")}},
        {"b2", {millipoints("500mm"), millipoints("707mm")}},
        {"b3", {millipoints("353mm"), millipoints("500mm")}},
        {"b4", {millipoints("250mm"), millipoints("353mm")}},
        {"b5", {millipoints("176mm"), millipoints("250mm")}},
        {"b6", {millipoints("125mm"), millipoints("176mm")}},
        {"c0", {millipoints("917mm"), millipoints("1297mm")}},
        {"c1", {millipoints("648mm"), millipoints("917mm")}},
        {"c2", {millipoints("458mm"), millipoints("648mm")}},
        {"c3", {millipoints("324mm"), millipoints("458mm")}},
        {"c4", {millipoints("229mm"), millipoints("324mm")}},
        {"c5", {millipoints("162mm"), millipoints("229mm")}},
        {"c6", {millipoints("114mm"), millipoints("162mm")}},
        {"letter", {612000, 792000}},
        {"legal", {612000, 1008000}},
        {"ledger", {792000, 1224000}},
        {"tabloid", {792000, 1224000}},
        {"executive", {522000, 756000}},
        {"statement", {396000, 612000}},
        {"folio", {612000, 936000}},
        {"quarto", {576000, 720000}}};
    MediaSize size{};
    auto paper_key = first;
    if (paper_key.ends_with("paper")) {
        paper_key.resize(paper_key.size() - 5);
    }
    if (kPapers.contains(paper_key)) {
        first = paper_key;
    }
    if (kPapers.contains(first)) {
        size = kPapers.at(first);
        if (second == "landscape") {
            std::swap(size.width, size.height);
        } else if (!second.empty() && second != "portrait") {
            throw Error(ErrorCode::style, "invalid paper orientation");
        }
    } else {
        size.width = millipoints(first);
        size.height = second.empty() ? size.width : millipoints(second);
    }
    if (size.width < 120000 || size.height < 120000) {
        throw Error(ErrorCode::style, "page too small");
    }
    return size;
}

// Expand page margins as declarations arrive, so a later shorthand also
// resets earlier side overrides. Page profiles store integral points.
struct PageMargins {
    std::array<int, 4> edges{-1, -1, -1, -1};

    bool apply(const std::string& key, const std::string& value) {
        if (key == "hmargin" || key == "vmargin") {
            std::istringstream input(value);
            std::string first;
            std::string second;
            std::string extra;
            if (!(input >> first) || (input >> second && (input >> extra))) {
                throw Error(ErrorCode::style, "invalid page margin");
            }
            const int start = page_length(first);
            const int end = second.empty() ? start : page_length(second);
            if (key == "hmargin") {
                edges[3] = start;
                edges[1] = end;
            } else {
                edges[0] = start;
                edges[2] = end;
            }
            return true;
        }
        if (key == "lmargin" || key == "left" || key == "inner") {
            edges[3] = page_length(value);
            return true;
        }
        if (key == "rmargin" || key == "right" || key == "outer") {
            edges[1] = page_length(value);
            return true;
        }
        if (key == "tmargin" || key == "top") {
            edges[0] = page_length(value);
            return true;
        }
        if (key == "bmargin" || key == "bottom") {
            edges[2] = page_length(value);
            return true;
        }
        if (key == "margin") {
            std::istringstream input(value);
            std::string token;
            size_t count = 0;
            while (input >> token) {
                if (count == 4) {
                    throw Error(ErrorCode::style, "too many page margins");
                }
                edges[count++] = page_length(token);
            }
            if (!count) {
                throw Error(ErrorCode::style, "empty page margin");
            }
            if (count == 1) {
                edges[1] = edges[0];
            }
            if (count <= 2) {
                edges[2] = edges[0];
            }
            if (count <= 3) {
                edges[3] = edges[1];
            }
            return true;
        }
        constexpr std::array<std::string_view, 4> names = {
            "margin-top", "margin-right", "margin-bottom", "margin-left"};
        auto side = std::find(names.begin(), names.end(), key);
        if (side == names.end()) {
            return false;
        }
        edges[side - names.begin()] = page_length(value);
        return true;
    }
};

static void validate_element(std::string fields, const std::regex& decl) {
    std::smatch m;
    static const std::unordered_set<std::string_view> kAllowed{"font-size",
                                                               "font-style",
                                                               "font-weight",
                                                               "margin",
                                                               "margin-left",
                                                               "margin-right",
                                                               "margin-top",
                                                               "margin-bottom",
                                                               "padding",
                                                               "padding-left",
                                                               "padding-right",
                                                               "padding-top",
                                                               "padding-bottom",
                                                               "color",
                                                               "background",
                                                               "background-color",
                                                               "text-indent",
                                                               "line-height",
                                                               "letter-spacing",
                                                               "hyphens",
                                                               "text-wrap",
                                                               "text-align",
                                                               "text-decoration",
                                                               "text-decoration-line",
                                                               "column-span",
                                                               "typiset-running-head",
                                                               "typiset-folio",
                                                               "typiset-numbering",
                                                               "typiset-bib-names",
                                                               "typiset-bib-style",
                                                               "typiset-bib-order",
                                                               "typiset-citation-ranges",
                                                               "typiset-line-numbers",
                                                               "column-gap",
                                                               "break-before",
                                                               "break-inside",
                                                               "break-after",
                                                               "page-break-before",
                                                               "page-break-inside",
                                                               "page-break-after",
                                                               "widows",
                                                               "orphans",
                                                               "float",
                                                               "table-row-padding",
                                                               "table-rule-gap",
                                                               "panel-weight",
                                                               "panel-columns",
                                                               "panel-align",
                                                               "caption-gap",
                                                               "typiset-js",
                                                               "font-family",
                                                               "font",
                                                               "white-space",
                                                               "text-transform",
                                                               "border",
                                                               "border-width",
                                                               "border-color",
                                                               "border-top",
                                                               "border-right",
                                                               "border-bottom",
                                                               "border-left",
                                                               "word-spacing",
                                                               "column-fill",
                                                               "font-variant-caps",
                                                               "list-style-type",
                                                               "max-margin-bottom",
                                                               "max-margin-top",
                                                               "min-last-line",
                                                               "min-margin-bottom",
                                                               "min-margin-top",
                                                               "typiset-affiliations",
                                                               "typiset-appendix-position",
                                                               "typiset-author-columns",
                                                               "typiset-author-min-width",
                                                               "typiset-column-align",
                                                               "typiset-expansion",
                                                               "typiset-protrusion",
                                                               "typiset-label",
                                                               "typiset-label-display",
                                                               "typiset-math-leading",
                                                               "typiset-number-suffix",
                                                               "typiset-rule-above",
                                                               "typiset-rule-above-gap",
                                                               "typiset-rule-below",
                                                               "typiset-rule-below-gap",
                                                               "typiset-run-in",
                                                               "typiset-top-float-limit"};
    while (std::regex_search(fields, m, decl)) {
        std::string name = m[1];
        if (!kAllowed.contains(name)) {
            throw Error(ErrorCode::style, "unsupported property " + name);
        }
        fields = m.suffix();
    }
    if (!fields.empty()) {
        throw Error(ErrorCode::style, "bad style declaration");
    }
}

namespace {
struct PageRule {
    std::map<std::string, std::string> values;
    PageMargins margins;
    size_t margin_count = 0;

    int length_or(const char* key, int fallback) const {
        return values.contains(key) ? page_length(values.at(key)) : fallback;
    }

    bool flag(const char* key) const {
        if (!values.contains(key)) {
            return false;
        }
        const auto& v = values.at(key);
        return v == "true" || v == "1" || v == "yes";
    }

    void adjust_margins(int page_w, int page_h) {
        auto ratio_parts = [&](const char* key, int& first, int& second) {
            if (!values.contains(key) &&
                !(std::string(key) == "hmarginratio" && values.contains("marginratio")) &&
                !(std::string(key) == "vmarginratio" && values.contains("marginratio"))) {
                return false;
            }
            std::string spec = values.contains(key) ? values.at(key) : values.at("marginratio");
            if (!spec.empty() && (spec.front() == '"' || spec.front() == '\'')) {
                spec = spec.substr(1, spec.size() - 2);
            }
            const auto split = spec.find_first_of(":/");
            if (split == std::string::npos) {
                throw Error(ErrorCode::style, "invalid margin ratio");
            }
            first = std::stoi(spec.substr(0, split));
            second = std::stoi(spec.substr(split + 1));
            if (first <= 0 || second <= 0) {
                throw Error(ErrorCode::style, "invalid margin ratio");
            }
            return true;
        };
        int ratio_a = 0;
        int ratio_b = 0;
        if (ratio_parts("hmarginratio", ratio_a, ratio_b)) {
            const int body = page_w - margins.edges[3] - margins.edges[1];
            const int rest = std::max(0, page_w - body);
            margins.edges[3] = rest * ratio_a / (ratio_a + ratio_b);
            margins.edges[1] = rest - margins.edges[3];
        }
        if (ratio_parts("vmarginratio", ratio_a, ratio_b)) {
            const int body = page_h - margins.edges[0] - margins.edges[2];
            const int rest = std::max(0, page_h - body);
            margins.edges[0] = rest * ratio_a / (ratio_a + ratio_b);
            margins.edges[2] = rest - margins.edges[0];
        }
        auto divide = [&](const char* key, int paper, int& start, int& end) {
            if (!values.contains(key)) {
                return;
            }
            std::istringstream input(values.at(key));
            std::string first;
            std::string second;
            std::string third;
            std::string extra;
            if (!(input >> first >> second >> third) || (input >> extra)) {
                throw Error(ErrorCode::style, "invalid page divide");
            }
            start = page_length(first);
            const int body = page_length(second);
            end = page_length(third);
            if (start + body + end != paper) {
                end = std::max(0, paper - start - body);
            }
        };
        divide("hdivide", page_w, margins.edges[3], margins.edges[1]);
        divide("vdivide", page_h, margins.edges[0], margins.edges[2]);
        int hoffset = values.contains("hoffset") || values.contains("offset")
                          ? page_length(values.contains("hoffset") ? values.at("hoffset")
                                                                   : values.at("offset"))
                          : 0;
        int voffset = values.contains("voffset") || values.contains("offset")
                          ? page_length(values.contains("voffset") ? values.at("voffset")
                                                                   : values.at("offset"))
                          : 0;
        if (values.contains("layouthoffset") || values.contains("layoutoffset")) {
            hoffset += page_length(values.contains("layouthoffset") ? values.at("layouthoffset")
                                                                    : values.at("layoutoffset"));
        }
        if (values.contains("layoutvoffset") || values.contains("layoutoffset")) {
            voffset += page_length(values.contains("layoutvoffset") ? values.at("layoutvoffset")
                                                                    : values.at("layoutoffset"));
        }
        if (hoffset || voffset) {
            margins.edges[3] += hoffset;
            margins.edges[1] = std::max(0, margins.edges[1] - hoffset);
            margins.edges[0] += voffset;
            margins.edges[2] = std::max(0, margins.edges[2] - voffset);
        }
        if (margins.edges[1] + margins.edges[3] >= page_w ||
            margins.edges[0] + margins.edges[2] >= page_h) {
            throw Error(ErrorCode::style, "page margins leave no body");
        }
    }

    int resolve_margins(int page_w, int page_h, int font) {
        int textwidth = length_or("textwidth", length_or("width", -1));
        int textheight = length_or("textheight", length_or("height", -1));
        if (values.contains("lines")) {
            textheight = std::stoi(values.at("lines")) * (font + font / 3);
        }
        int scale = 1000;
        if (values.contains("scale") || values.contains("ratio")) {
            scale = static_cast<int>(std::lround(
                std::stod(values.contains("scale") ? values.at("scale") : values.at("ratio")) *
                1000));
        }
        if (values.contains("hscale") && !values.contains("textwidth") &&
            !values.contains("width")) {
            textwidth = static_cast<int>(std::lround(page_w * std::stod(values.at("hscale"))));
        }
        if (values.contains("vscale") && textheight < 0) {
            textheight = static_cast<int>(std::lround(page_h * std::stod(values.at("vscale"))));
        }
        const bool explicit_width = values.contains("textwidth") || values.contains("width");
        const bool explicit_sides = margins.edges[1] >= 0 && margins.edges[3] >= 0;
        const bool explicit_vertical = margins.edges[0] >= 0 && margins.edges[2] >= 0;
        bool scaled_width = false;
        bool scaled_height = false;
        if (textwidth > 0 && scale != 1000) {
            textwidth = textwidth * scale / 1000;
            scaled_width = true;
        }
        if (textheight > 0 && scale != 1000) {
            textheight = textheight * scale / 1000;
            scaled_height = true;
        }
        if (textwidth < 0 && margins.edges[1] >= 0 && margins.edges[3] >= 0) {
            textwidth = page_w - margins.edges[1] - margins.edges[3];
        }
        if (textheight < 0 && margins.edges[0] >= 0 && margins.edges[2] >= 0) {
            textheight = page_h - margins.edges[0] - margins.edges[2];
        }
        if (!scaled_width && textwidth > 0 && scale != 1000) {
            textwidth = textwidth * scale / 1000;
            scaled_width = true;
        }
        if (!scaled_height && textheight > 0 && scale != 1000) {
            textheight = textheight * scale / 1000;
            scaled_height = true;
        }
        const bool centering =
            flag("centering") || flag("hcentering") || !values.contains("asymmetric");
        const bool geometry_keys =
            values.contains("textwidth") || values.contains("textheight") ||
            values.contains("width") || values.contains("height") || values.contains("scale") ||
            values.contains("ratio") || values.contains("hscale") || values.contains("vscale") ||
            values.contains("lines") || values.contains("includemp") ||
            values.contains("includeall") || values.contains("includehead") ||
            values.contains("includefoot") || values.contains("includeheadfoot") ||
            values.contains("centering") || values.contains("hcentering") ||
            values.contains("vcentering") || values.contains("asymmetric");
        if (scale != 1000 && textwidth < 0) {
            textwidth = page_w * scale / 1000;
        }
        if (scale != 1000 && textheight < 0) {
            textheight = page_h * scale / 1000;
        }
        if (textwidth < 0) {
            const int remain_l = margins.edges[3] >= 0 ? margins.edges[3] : -1;
            const int remain_r = margins.edges[1] >= 0 ? margins.edges[1] : -1;
            if (remain_l >= 0 && remain_r >= 0) {
                textwidth = page_w - remain_l - remain_r;
            } else if (geometry_keys && remain_l >= 0) {
                textwidth = page_w - remain_l - std::max(36, page_w / 12);
            } else if (geometry_keys && remain_r >= 0) {
                textwidth = page_w - remain_r - std::max(36, page_w / 12);
            } else if (geometry_keys) {
                textwidth = page_w - 2 * std::max(36, std::min(72, page_w / 10));
            }
        }
        if (textheight < 0) {
            const int remain_t = margins.edges[0] >= 0 ? margins.edges[0] : -1;
            const int remain_b = margins.edges[2] >= 0 ? margins.edges[2] : -1;
            if (remain_t >= 0 && remain_b >= 0) {
                textheight = page_h - remain_t - remain_b;
            } else if (geometry_keys) {
                textheight = page_h - 2 * std::max(36, std::min(72, page_h / 12));
            }
        }
        if (flag("heightrounded") && textheight > 0) {
            const int line = std::max(1, font + font / 3);
            textheight = std::max(line, ((textheight + line / 2) / line) * line);
        }
        auto complete_pair = [&](int& a, int& b, int paper, int body, bool center) {
            if (a < 0 && b < 0) {
                const int rest = std::max(0, paper - body);
                a = center ? rest / 2 : rest * 2 / 5;
                b = rest - a;
            } else if (a < 0) {
                a = std::max(0, paper - body - b);
            } else if (b < 0) {
                b = std::max(0, paper - body - a);
            }
        };
        const bool center_h = values.contains("centering") || values.contains("hcentering")
                                  ? flag("centering") || flag("hcentering")
                                  : !(values.contains("asymmetric") && flag("asymmetric"));
        const bool center_v = values.contains("centering") || values.contains("vcentering")
                                  ? flag("centering") || flag("vcentering")
                                  : !(values.contains("asymmetric") && flag("asymmetric"));
        int marginpar = length_or("marginparwidth", 0);
        const int marginsep = length_or("marginparsep", 8);
        const bool include_notes = (flag("includemp") || flag("includeall") || flag("reversemp")) &&
                                   !flag("ignoremp") && !flag("ignoreall");
        if (include_notes && marginpar <= 0) {
            marginpar = std::max(36, page_w / 12);
        }
        const int note_span = include_notes && marginpar > 0 ? marginpar + marginsep : 0;
        const int pair_gutter =
            flag("twoside") && !flag("oneside") &&
                    (values.contains("gutter") || values.contains("bindingoffset"))
                ? page_length(values.contains("gutter") ? values.at("gutter")
                                                        : values.at("bindingoffset"))
                : 0;
        if (geometry_keys && textwidth > 0) {
            complete_pair(margins.edges[3],
                          margins.edges[1],
                          page_w,
                          textwidth + note_span + pair_gutter,
                          center_h);
        }
        if (geometry_keys && textheight > 0) {
            complete_pair(margins.edges[0], margins.edges[2], page_h, textheight, center_v);
        }
        // Explicit margins otherwise hide a ratio or an explicit centering key.
        // A named left margin still wins when the recount only sets width and scale.
        auto fit_explicit = [&](int& start, int& end, int paper, int body, bool center) {
            if (body <= 0 || start < 0 || end < 0 || paper - start - end == body) {
                return;
            }
            if (center) {
                const int rest = std::max(0, paper - body);
                start = rest / 2;
                end = rest - start;
            } else {
                end = std::max(0, paper - start - body);
            }
        };
        const bool ratio_key = values.contains("scale") || values.contains("ratio") ||
                               values.contains("hscale") || values.contains("vscale");
        if (explicit_sides && textwidth > 0 &&
            (ratio_key || values.contains("centering") || values.contains("hcentering") ||
             values.contains("asymmetric"))) {
            const bool center = (values.contains("centering") || values.contains("hcentering")) &&
                                (flag("centering") || flag("hcentering"));
            fit_explicit(margins.edges[3], margins.edges[1], page_w, textwidth, center);
        }
        if (explicit_vertical && textheight > 0 &&
            (ratio_key || values.contains("textheight") || values.contains("height") ||
             values.contains("lines") || values.contains("centering") ||
             values.contains("vcentering") || values.contains("asymmetric"))) {
            const bool center = (values.contains("centering") || values.contains("vcentering")) &&
                                (flag("centering") || flag("vcentering"));
            fit_explicit(margins.edges[0], margins.edges[2], page_h, textheight, center);
        }
        (void)centering;
        const int head = length_or("headheight", 12) + length_or("headsep", 8);
        const int foot = length_or("footskip", std::max(12, font * 2));
        if (!flag("nohead") && !flag("noheadfoot") && !flag("ignorehead") &&
            !flag("ignoreheadfoot") && !flag("ignoreall") &&
            (flag("includehead") || flag("includeheadfoot") || flag("includeall"))) {
            if (margins.edges[0] < 0) {
                throw Error(ErrorCode::style, "unable to complete omitted page dimensions");
            }
            margins.edges[0] += head;
        }
        if (!flag("nofoot") && !flag("noheadfoot") && !flag("ignorefoot") &&
            !flag("ignoreheadfoot") && !flag("ignoreall") &&
            (flag("includefoot") || flag("includeheadfoot") || flag("includeall"))) {
            if (margins.edges[2] < 0) {
                throw Error(ErrorCode::style, "unable to complete omitted page dimensions");
            }
            margins.edges[2] += foot;
        }
        if (include_notes && marginpar > 0) {
            const int side = flag("reversemp") ? 3 : 1;
            if (margins.edges[side] < 0) {
                throw Error(ErrorCode::style, "unable to complete omitted page dimensions");
            }
            margins.edges[side] += marginpar + marginsep;
        }
        // A named margin and an explicit text width can disagree. The scaled
        // text width sets the measure; the left margin stays where it was set.
        if (explicit_width && explicit_sides && textwidth > 0 &&
            page_w - margins.edges[3] - margins.edges[1] != textwidth) {
            margins.edges[1] = page_w - margins.edges[3] - textwidth;
        }
        if (margin_count == 0 && std::ranges::find(margins.edges, -1) != margins.edges.end()) {
            const int side = std::max(36, std::min(72, page_w / 10));
            const int vert = std::max(36, std::min(72, page_h / 12));
            if (margins.edges[0] < 0) {
                margins.edges[0] = vert;
            }
            if (margins.edges[2] < 0) {
                margins.edges[2] = vert;
            }
            if (margins.edges[1] < 0) {
                margins.edges[1] = side;
            }
            if (margins.edges[3] < 0) {
                margins.edges[3] = side;
            }
        }
        if (std::ranges::find(margins.edges, -1) != margins.edges.end()) {
            throw Error(ErrorCode::style, "unable to complete omitted page dimensions");
        }
        adjust_margins(page_w, page_h);
        return marginpar;
    }

    void append_document_style(Stylesheet& sheet, int marginpar) const {
        std::string inject = "document { ";
        bool any = false;
        auto add = [&](const std::string& css) {
            inject += css;
            inject += "; ";
            any = true;
        };
        if (flag("showframe") || flag("showcrop")) {
            add("typiset-showframe: true");
        }
        if (flag("showcrop")) {
            add("typiset-showcrop: true");
        }
        if (flag("twoside") && !flag("oneside")) {
            add("typiset-twoside: true");
        }
        if (values.contains("pagecolor") || values.contains("background")) {
            add("typiset-page-color: " +
                (values.contains("pagecolor") ? values.at("pagecolor") : values.at("background")));
        }
        if (marginpar > 0) {
            add("typiset-marginpar: " + std::to_string(marginpar) + "pt");
        }
        if (flag("reversemp")) {
            add("typiset-reversemp: true");
        }
        if (flag("nomarginpar")) {
            add("typiset-nomarginpar: true");
        }
        if (values.contains("lang") || values.contains("locale")) {
            add("typiset-locale: " +
                (values.contains("lang") ? values.at("lang") : values.at("locale")));
        }
        if (any) {
            inject += "}\n";
            sheet.css += inject;
        }
    }

    void append(Stylesheet& sheet, std::string fields, const std::regex& decl) {
        std::smatch m;
        auto& profiles = sheet.pages;
        while (std::regex_search(fields, m, decl)) {
            if (!values.emplace(m[1].str(), m[2].str()).second) {
                throw Error(ErrorCode::style, "duplicate page declaration");
            }
            if (margins.apply(m[1].str(), m[2].str())) {
                ++margin_count;
            }
            fields = m.suffix();
        }
        if (!fields.empty()) {
            throw Error(ErrorCode::style, "expected @page profiles");
        }
        if (!values.contains("size") && values.contains("paperwidth") &&
            values.contains("paperheight")) {
            values["size"] = values.at("paperwidth") + " " + values.at("paperheight");
        }
        if (!values.contains("size") && values.contains("paper")) {
            values["size"] = values.at("paper");
        }
        if (!values.contains("size") && values.contains("papersize")) {
            values["size"] = values.at("papersize");
        }
        if (!values.contains("size") && values.contains("layoutwidth") &&
            values.contains("layoutheight")) {
            values["size"] = values.at("layoutwidth") + " " + values.at("layoutheight");
        }
        if (!values.contains("size") && values.contains("screensize")) {
            values["size"] = values.at("screensize");
        }
        if (!values.contains("size")) {
            values["size"] = "letter";
        }
        if (values.contains("landscape") && flag("landscape")) {
            values["size"] += " landscape";
        }
        auto media = page_size(values.at("size"));
        if (flag("portrait") && media.width > media.height) {
            std::swap(media.width, media.height);
        }
        int page_w = page_units::points(media.width);
        int page_h = page_units::points(media.height);
        const int font = values.contains("font-size") ? page_length(values.at("font-size")) : 11;
        const int columns =
            values.contains("column-count") ? std::stoi(values.at("column-count")) : 1;
        if (columns < 1 || columns > 4 || font < 6 || font > 48) {
            throw Error(ErrorCode::style, "invalid page declarations");
        }
        const int marginpar = resolve_margins(page_w, page_h, font);
        profiles.push_back({{page_w, page_h}, margins.edges[0], columns, font});
        auto& profile = profiles.back();
        if (media.width % 1000) {
            profile.media.width = media.width;
        }
        if (media.height % 1000) {
            profile.media.height = media.height;
        }
        if (margins.edges[1] != profile.margin) {
            profile.right = margins.edges[1];
        }
        if (margins.edges[2] != profile.margin) {
            profile.bottom = margins.edges[2];
        }
        if (margins.edges[3] != profile.margin) {
            profile.left = margins.edges[3];
        }
        if (values.contains("column-gap") || values.contains("columnsep")) {
            profile.column_gap = page_length(
                values.contains("column-gap") ? values.at("column-gap") : values.at("columnsep"));
            if (profile.column_gap > 72) {
                throw Error(ErrorCode::style, "page column gap exceeds 72pt");
            }
        }
        if (values.contains("gutter") || values.contains("bindingoffset")) {
            profiles.back().gutter = page_length(
                values.contains("gutter") ? values.at("gutter") : values.at("bindingoffset"));
        }
        if (flag("oneside") && profiles.back().gutter > 0) {
            auto& sheet = profiles.back();
            const int left = sheet.left < 0 ? sheet.margin : sheet.left;
            sheet.left = left + sheet.gutter;
            sheet.gutter = 0;
        }
        if (values.contains("mag") && !flag("truedimen")) {
            const int mag = std::stoi(values.at("mag"));
            if (mag < 100 || mag > 10000) {
                throw Error(ErrorCode::style, "invalid page magnification");
            }
            if (mag != 1000) {
                auto scaled = [&](int value) {
                    return static_cast<int>(std::lround(value * (mag / 1000.0)));
                };
                auto& profile = profiles.back();
                page_w = scaled(page_w);
                page_h = scaled(page_h);
                profile.target = {page_w, page_h};
                profile.margin = scaled(profile.margin);
                if (profile.left >= 0) {
                    profile.left = scaled(profile.left);
                }
                if (profile.right >= 0) {
                    profile.right = scaled(profile.right);
                }
                if (profile.bottom >= 0) {
                    profile.bottom = scaled(profile.bottom);
                }
                profile.gutter = scaled(profile.gutter);
                if (profile.media.width) {
                    profile.media.width = scaled(page_units::points(media.width)) * 1000;
                    profile.media.height = scaled(page_units::points(media.height)) * 1000;
                }
            }
        }
        append_document_style(sheet, marginpar);
    }
};
} // namespace

Stylesheet parse(std::string css) {
    Stylesheet sheet;
    auto& profiles = sheet.pages;
    const std::regex element(R"(^\s*([^@{}]+)\{([^{}]*)\})");
    const std::regex rule(R"(^\s*@page(?:\s+[\w-]+)?\s*\{([^{}]*)\})");
    const std::regex decl(R"(^\s*([\w-]+)\s*:\s*([^;]+?)\s*;\s*)");
    std::smatch m;
    const std::regex media(R"(^\s*(@media(?=\s|\()[^{}]+)\{)");
    const std::regex close(R"(^\s*\})");
    int depth = 0;
    while (!css.empty()) {
        if (std::regex_search(css, m, media)) {
            if (++depth > 8) {
                throw Error(ErrorCode::style, "media nesting too deep");
            }
            sheet.css += m[0].str();
            css = m.suffix();
            continue;
        }
        if (depth && std::regex_search(css, m, close)) {
            --depth;
            sheet.css += '}';
            css = m.suffix();
            continue;
        }
        if (std::regex_search(css, m, element)) {
            std::string fields = m[2];
            std::string rule_text = m[0];
            css = m.suffix();
            validate_element(std::move(fields), decl);
            sheet.css += rule_text;
            continue;
        }
        if (depth || !std::regex_search(css, m, rule)) {
            break;
        }
        std::string fields = m[1];
        css = m.suffix();
        PageRule{}.append(sheet, std::move(fields), decl);
    }
    if (depth || (profiles.empty() && sheet.css.empty()) || profiles.size() > limits::kProfiles ||
        css.find_first_not_of(" \t\r\n") != std::string::npos) {
        throw Error(ErrorCode::style, "expected @page profiles");
    }
    return sheet;
}
} // namespace

int named_rgb(std::string_view name) {
    static const std::map<std::string, int, std::less<>> kColors{
        {"black", 0},           {"white", 0xffffff},       {"red", 0xff0000},
        {"green", 0x008000},    {"blue", 0x0000ff},        {"yellow", 0xffff00},
        {"cyan", 0x00ffff},     {"magenta", 0xff00ff},     {"gray", 0x808080},
        {"grey", 0x808080},     {"orange", 0xffa500},      {"navy", 0x000080},
        {"navyblue", 0x006eb8}, {"forestgreen", 0x009b55}, {"purple", 0x800080},
        {"brown", 0x792500},    {"pink", 0xffc0cb},        {"olive", 0x808000},
        {"teal", 0x008080},     {"maroon", 0x800000},      {"lime", 0x00ff00}};
    std::string key(name);
    for (char& c : key) {
        if (c >= 'A' && c <= 'Z') {
            c = char(c + 32);
        }
    }
    auto found = kColors.find(key);
    return found == kColors.end() ? -1 : found->second;
}

int parse_rgb_atom(std::string spec) {
    while (!spec.empty() && spec.front() == ' ') {
        spec.erase(spec.begin());
    }
    while (!spec.empty() && spec.back() == ' ') {
        spec.pop_back();
    }
    if (spec.starts_with("#") && (spec.size() == 4 || spec.size() == 7)) {
        if (spec.size() == 4) {
            spec = std::string("#") + spec[1] + spec[1] + spec[2] + spec[2] + spec[3] + spec[3];
        }
        return std::stoi(spec.substr(1), nullptr, 16);
    }
    return named_rgb(spec);
}

std::string hex_rgb(int rgb) {
    char buf[8];
    std::snprintf(buf, sizeof(buf), "#%06x", rgb & 0xffffff);
    return buf;
}

std::string resolve_color_expr(std::string spec, const std::map<std::string, std::string>& named) {
    while (!spec.empty() && (spec.front() == ' ' || spec.front() == '\t')) {
        spec.erase(spec.begin());
    }
    while (!spec.empty() && (spec.back() == ' ' || spec.back() == '\t' || spec.back() == ';')) {
        spec.pop_back();
    }
    if (named.contains(spec)) {
        spec = named.at(spec);
    }
    bool complement = false;
    if (!spec.empty() && spec.front() == '-') {
        complement = true;
        spec.erase(spec.begin());
    }
    int current = parse_rgb_atom(spec.substr(0, spec.find('!')));
    if (current < 0 && spec.find('!') == std::string::npos) {
        return spec;
    }
    if (current < 0) {
        current = parse_rgb_atom(named.contains(spec.substr(0, spec.find('!')))
                                     ? named.at(spec.substr(0, spec.find('!')))
                                     : spec.substr(0, spec.find('!')));
    }
    if (current < 0) {
        return spec;
    }
    if (complement) {
        current = 0xffffff - current;
    }
    size_t bang = spec.find('!');
    while (bang != std::string::npos) {
        const auto next = spec.find('!', bang + 1);
        const auto pct =
            spec.substr(bang + 1, next == std::string::npos ? std::string::npos : next - bang - 1);
        double percent = 100;
        std::string other = "white";
        const auto split = pct.find_first_not_of("0123456789.");
        if (split == std::string::npos) {
            percent = std::stod(pct);
        } else {
            percent = std::stod(pct.substr(0, split));
        }
        if (next != std::string::npos) {
            other = spec.substr(next + 1,
                                spec.find('!', next + 1) == std::string::npos
                                    ? std::string::npos
                                    : spec.find('!', next + 1) - next - 1);
        }
        int rhs = parse_rgb_atom(named.contains(other) ? named.at(other) : other);
        if (rhs < 0) {
            rhs = 0xffffff;
        }
        current = mix_rgb(current, rhs, percent);
        bang = next;
        if (next != std::string::npos && spec.find('!', next + 1) == std::string::npos) {
            break;
        }
    }
    return hex_rgb(current);
}

std::string absorb_colors(std::string src) {
    const std::regex define(R"(@color\s+([\w-]+)\s+([^;]+);)");
    const std::regex series(R"(@colorseries\s+([\w-]+)\s+([^;]+);)");
    std::map<std::string, std::string> colors;
    std::smatch m;
    std::string::const_iterator search = src.cbegin();
    std::string rebuilt;
    while (std::regex_search(search, src.cend(), m, define)) {
        rebuilt.append(search, m[0].first);
        colors[m[1].str()] = m[2].str();
        search = m[0].second;
    }
    rebuilt.append(search, src.cend());
    src.swap(rebuilt);
    rebuilt.clear();
    search = src.cbegin();
    while (std::regex_search(search, src.cend(), m, series)) {
        rebuilt.append(search, m[0].first);
        const std::string name = m[1];
        std::string spec = m[2];
        auto space = spec.find_last_of(" \t");
        if (space != std::string::npos) {
            spec = spec.substr(space + 1);
        }
        for (int step = 1; step <= 9; ++step) {
            colors[name + "-" + std::to_string(step)] =
                spec + "!" + std::to_string(step * 10) + "!white";
        }
        search = m[0].second;
    }
    rebuilt.append(search, src.cend());
    src.swap(rebuilt);
    for (auto& [name, spec] : colors) {
        spec = resolve_color_expr(spec, colors);
    }
    for (const auto& [name, spec] : colors) {
        src = std::regex_replace(
            src, std::regex("([:\\s])" + name + "([;\\s!}])"), "$1" + spec + "$2");
    }
    const std::regex mixexpr(R"((?:^|[:\s])(-?[\w#]+(?:![\w.#]+)+))");
    rebuilt.clear();
    search = src.cbegin();
    while (std::regex_search(search, src.cend(), m, mixexpr)) {
        rebuilt.append(search, m[1].first);
        rebuilt += resolve_color_expr(m[1].str(), colors);
        search = m[1].second;
    }
    rebuilt.append(search, src.cend());
    return rebuilt;
}

std::string compile_css(const fs::path& file) {
    std::set<fs::path> chain;
    auto src = absorb_colors(expand(file, chain));
    if (src.find_first_not_of(" \t\r\n") == std::string::npos) {
        return {};
    }
    std::unique_ptr<Sass_Data_Context, decltype(&sass_delete_data_context)> data(
        sass_make_data_context(sass_copy_c_string(src.c_str())), sass_delete_data_context);
    if (!data) {
        throw std::bad_alloc();
    }
    auto* ctx = sass_data_context_get_context(data.get());
    auto* opts = sass_context_get_options(ctx);
    sass_option_set_output_style(opts, SASS_STYLE_EXPANDED);
    sass_option_set_input_path(opts, path_utf8(file).c_str());
    if (sass_compile_data_context(data.get())) {
        throw Error(ErrorCode::style,
                    sass_context_get_error_message(ctx),
                    {.source = path_utf8(file),
                     .line = sass_context_get_error_line(ctx),
                     .column = sass_context_get_error_column(ctx)});
    }
    auto css = sass_context_get_output_string(ctx);
    if (!css) {
        throw Error(ErrorCode::style, "empty stylesheet");
    }
    return css;
}

Stylesheet compile_styles(const fs::path& file) {
    auto css = compile_css(file);
    if (css.empty()) {
        return {};
    }
    // LibSass emits a charset declaration for non-ASCII string literals.
    constexpr std::string_view charset = "@charset \"UTF-8\";";
    if (css.starts_with(charset)) {
        css.erase(0, charset.size());
    }
    try {
        return parse(std::move(css));
    } catch (const Error& error) {
        auto diagnostic = error.diagnostic();
        if (!diagnostic.location.source.empty()) {
            throw;
        }
        diagnostic.location.source = path_utf8(file);
        throw Error(std::move(diagnostic));
    }
}
} // namespace typiset
