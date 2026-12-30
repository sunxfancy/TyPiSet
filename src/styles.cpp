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
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <typiset/typiset.hpp>
#include <unordered_set>

namespace typiset {
namespace fs = std::filesystem;

namespace {
std::string path_utf8(const fs::path& path) {
    auto bytes = path.u8string();
    return {reinterpret_cast<const char*>(bytes.data()), bytes.size()};
}

std::string load(const fs::path& file) {
    std::ifstream in(file);
    if (!in || fs::file_size(file) > 1024 * 1024) {
        throw std::runtime_error("missing or oversized stylesheet: " + path_utf8(file));
    }
    std::string src(std::istreambuf_iterator<char>(in), {});
    if (file.extension() == ".scss") {
        return src;
    }
    if (file.extension() != ".sass") {
        throw std::runtime_error("expected .sass or .scss");
    }
    std::unique_ptr<char, decltype(&sass_free_memory)> converted(sass2scss(src.c_str(), 0),
                                                                 sass_free_memory);
    if (!converted) {
        throw std::runtime_error("Sass conversion failed");
    }
    return converted.get();
}

// LibSass predates modules. Lower a local parameterized partial into
// assignments, its !default variables, and unqualified mixin calls.
std::string expand(const fs::path& file, std::set<fs::path>& chain) {
    if (chain.size() >= 16) {
        throw std::runtime_error("stylesheet nesting limit exceeded");
    }
    if (!chain.insert(fs::weakly_canonical(file)).second) {
        throw std::runtime_error("cyclic @use: " + path_utf8(file));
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
        throw std::runtime_error("missing stylesheet module: " + name);
    }
    std::string settings;
    std::istringstream stream(args);
    for (std::string arg; std::getline(stream, arg, ',');) {
        if (!std::regex_match(
                arg,
                std::regex(R"(\s*\$[\w-]+\s*:\s*[-+]?\d+(?:\.\d+)?(?:pt|pc|px|in|mm|cm)?\s*)"))) {
            throw std::runtime_error("expected numeric @use parameter");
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
        throw std::runtime_error("invalid page length");
    }
    double value = 0;
    auto end = token.data() + token.size();
    const auto [ptr, error] = std::from_chars(token.data(), end, value, std::chars_format::fixed);
    if (error != std::errc{} || !std::isfinite(value) || value < 0) {
        throw std::runtime_error("invalid page length");
    }
    std::string unit(ptr, end);
    for (char& c : unit) {
        if (c >= 'A' && c <= 'Z') {
            c = char(c + 32);
        }
    }
    static const std::map<std::string, double> units{
        {"pt", 1}, {"pc", 12}, {"in", 72}, {"cm", 72 / 2.54}, {"mm", 72 / 25.4}, {"px", 0.75}};
    if (!units.contains(unit)) {
        throw std::runtime_error("expected absolute page length");
    }
    auto points = std::round(value * units.at(unit) * 1000);
    if (points > 20000000) {
        throw std::runtime_error("page length exceeds 20000pt");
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
        throw std::runtime_error("too many page size values");
    }
    if (first == "landscape" || first == "portrait") {
        std::swap(first, second);
    }
    static const std::map<std::string, MediaSize> papers{
        {"a3", {millipoints("297mm"), millipoints("420mm")}},
        {"a4", {millipoints("210mm"), millipoints("297mm")}},
        {"a5", {millipoints("148mm"), millipoints("210mm")}},
        {"letter", {612000, 792000}},
        {"legal", {612000, 1008000}},
        {"ledger", {792000, 1224000}}};
    MediaSize size{};
    if (papers.contains(first)) {
        size = papers.at(first);
        if (second == "landscape") {
            std::swap(size.width, size.height);
        } else if (!second.empty() && second != "portrait") {
            throw std::runtime_error("invalid paper orientation");
        }
    } else {
        size.width = millipoints(first);
        size.height = second.empty() ? size.width : millipoints(second);
    }
    if (size.width < 120000 || size.height < 120000) {
        throw std::runtime_error("page too small");
    }
    return size;
}

// Expand page margins as declarations arrive, so a later shorthand also
// resets earlier side overrides. Page profiles store integral points.
struct PageMargins {
    std::array<int, 4> edges{-1, -1, -1, -1};

    bool apply(const std::string& key, const std::string& value) {
        if (key == "margin") {
            std::istringstream input(value);
            std::string token;
            size_t count = 0;
            while (input >> token) {
                if (count == 4) {
                    throw std::runtime_error("too many page margins");
                }
                edges[count++] = page_length(token);
            }
            if (!count) {
                throw std::runtime_error("empty page margin");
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
                throw std::runtime_error("media nesting too deep");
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
            static const std::unordered_set<std::string_view> allowed{
                "font-size",           "font-style",           "font-weight",
                "margin",              "margin-left",          "margin-right",
                "margin-top",          "margin-bottom",        "padding",
                "padding-left",        "padding-right",        "padding-top",
                "padding-bottom",      "color",                "background",
                "background-color",    "text-indent",          "line-height",
                "letter-spacing",      "hyphens",              "text-wrap",
                "text-align",          "text-decoration",      "text-decoration-line",
                "column-span",         "typiset-running-head", "typiset-folio",
                "typiset-numbering",   "typiset-bib-names",    "typiset-bib-style",
                "typiset-bib-order",   "typiset-citation-ranges",
                "typiset-line-numbers","column-gap",           "break-before",
                "break-inside",        "break-after",          "page-break-before",
                "page-break-inside",   "page-break-after",     "widows",
                "orphans",             "float",                "table-row-padding",
                "table-rule-gap",      "panel-weight",         "panel-columns",
                "panel-align",         "caption-gap",          "typiset-js",
                "font-family",         "font",                 "white-space",
                "text-transform",      "border",               "border-width",
                "border-color",        "border-top",           "border-right",
                "border-bottom",       "border-left",          "word-spacing",
                "typiset-paper"};
            while (std::regex_search(fields, m, decl)) {
                std::string name = m[1];
                if (!allowed.contains(name)) {
                    throw std::runtime_error("unsupported property " + name);
                }
                fields = m.suffix();
            }
            if (!fields.empty()) {
                throw std::runtime_error("bad style declaration");
            }
            sheet.css += rule_text;
            continue;
        }
        if (depth || !std::regex_search(css, m, rule)) {
            break;
        }
        std::string fields = m[1];
        css = m.suffix();
        std::map<std::string, std::string> values;
        PageMargins margins;
        size_t margin_count = 0;
        while (std::regex_search(fields, m, decl)) {
            if (!values.emplace(m[1].str(), m[2].str()).second) {
                throw std::runtime_error("duplicate page declaration");
            }
            if (margins.apply(m[1].str(), m[2].str())) {
                ++margin_count;
            }
            fields = m.suffix();
        }
        if (!fields.empty() ||
            values.size() !=
                3 + margin_count + values.count("gutter") + values.count("column-gap") ||
            std::ranges::find(margins.edges, -1) != margins.edges.end()) {
            throw std::runtime_error("expected size, all page margins, column-count, font-size and "
                                     "optional gutter or column-gap");
        }
        if (!values.contains("size") || !values.contains("font-size") ||
            !values.contains("column-count") ||
            !std::regex_match(values.at("column-count"), std::regex("[1-4]"))) {
            throw std::runtime_error("invalid page declarations");
        }
        const auto media = page_size(values.at("size"));
        profiles.push_back({{page_units::points(media.width), page_units::points(media.height)},
                            margins.edges[0],
                            std::stoi(values.at("column-count")),
                            page_length(values.at("font-size"))});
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
        if (values.contains("column-gap")) {
            profile.columnGap = page_length(values.at("column-gap"));
            if (profile.columnGap > 72) {
                throw std::runtime_error("page column gap exceeds 72pt");
            }
        }
        if (values.contains("gutter")) {
            profiles.back().gutter = page_length(values.at("gutter"));
        }
    }
    if (depth || (profiles.empty() && sheet.css.empty()) || profiles.size() > 256 ||
        css.find_first_not_of(" \t\r\n") != std::string::npos) {
        throw std::runtime_error("expected @page profiles");
    }
    return sheet;
}
} // namespace

std::string compile_css(const fs::path& file) {
    std::set<fs::path> chain;
    auto src = expand(file, chain);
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
        throw std::runtime_error(sass_context_get_error_message(ctx));
    }
    auto css = sass_context_get_output_string(ctx);
    if (!css) {
        throw std::runtime_error("empty stylesheet");
    }
    return css;
}

Stylesheet compile_styles(const fs::path& file) {
    auto css = compile_css(file);
    if (css.empty()) {
        return {};
    }
    return parse(std::move(css));
}
} // namespace typiset
