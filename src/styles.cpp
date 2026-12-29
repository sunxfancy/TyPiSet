#include <array>
#include <algorithm>
#include <fstream>
#include <map>
#include <memory>
#include <regex>
#include <sass.h>
#include <sass2scss.h>
#include <sstream>
#include <stdexcept>
#include <typiset/typiset.hpp>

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
std::string expand(const fs::path& file) {
    auto src = load(file);
    const std::regex use(R"rx(^\s*@use\s+["']([\w-]+)["']\s*(?:with\s*\(([^)]*)\))?\s*;)rx");
    std::smatch m;
    if (!std::regex_search(src, m, use)) {
        return src;
    }
    std::string name = m[1];
    std::string args = m[2];
    std::string body = m.suffix();
    auto partial = file.parent_path() / ("_" + name + ".scss");
    if (!fs::exists(partial)) {
        partial.replace_extension(".sass");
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
    return settings + load(partial) + "\n" + body;
}

// Expand page margins as declarations arrive, so a later shorthand also
// resets earlier side overrides. Page profiles store integral points.
struct PageMargins {
    std::array<int, 4> edges{-1, -1, -1, -1};

    static int length(const std::string& token) {
        if (token == "0") {
            return 0;
        }
        static const std::regex points(R"((\d{1,5})pt)");
        std::smatch match;
        if (!std::regex_match(token, match, points)) {
            throw std::runtime_error("invalid page margin");
        }
        return std::stoi(match[1]);
    }

    bool apply(const std::string& key, const std::string& value) {
        if (key == "margin") {
            std::istringstream input(value);
            std::string token;
            size_t count = 0;
            while (input >> token) {
                if (count == 4) {
                    throw std::runtime_error("too many page margins");
                }
                edges[count++] = length(token);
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
        edges[side - names.begin()] = length(value);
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
            while (std::regex_search(fields, m, decl)) {
                std::string name = m[1];
                if (name != "font-size" && name != "font-style" && name != "font-weight" &&
                    name != "margin-left" && name != "color" && name != "text-indent" &&
                    name != "margin-top" && name != "margin-bottom" && name != "line-height" &&
                    name != "hyphens" && name != "text-wrap" && name != "text-align" &&
                    name != "column-span" && name != "typiset-running-head" &&
                    name != "typiset-folio" && name != "typiset-numbering" &&
                    name != "column-gap" && name != "break-before" && name != "break-inside" &&
                    name != "break-after" && name != "float" && name != "typiset-js") {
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
        size_t marginCount = 0;
        while (std::regex_search(fields, m, decl)) {
            if (!values.emplace(m[1].str(), m[2].str()).second) {
                throw std::runtime_error("duplicate page declaration");
            }
            if (margins.apply(m[1].str(), m[2].str())) {
                ++marginCount;
            }
            fields = m.suffix();
        }
        if (!fields.empty() || values.size() != 3 + marginCount + values.count("gutter") ||
            std::ranges::find(margins.edges, -1) != margins.edges.end()) {
            throw std::runtime_error(
                "expected size, all page margins, column-count, font-size and optional gutter");
        }
        auto read = [&](const std::string& name, const char* pattern) {
            if (!values.contains(name) ||
                !std::regex_match(values.at(name), m, std::regex(pattern))) {
                throw std::runtime_error("invalid " + name);
            }
            return std::stoi(m[1]);
        };
        auto w = read("size", R"((\d+)pt\s+(\d+)pt)");
        auto h = std::stoi(m[2]);
        profiles.push_back({{w, h},
                            margins.edges[0],
                            read("column-count", R"((\d+))"),
                            read("font-size", R"((\d+)pt)")});
        auto& profile = profiles.back();
        if (margins.edges[1] != profile.margin) {
            profile.right = margins.edges[1];
        }
        if (margins.edges[2] != profile.margin) {
            profile.bottom = margins.edges[2];
        }
        if (margins.edges[3] != profile.margin) {
            profile.left = margins.edges[3];
        }
        if (values.contains("gutter")) {
            profiles.back().gutter = read("gutter", R"((\d+)pt)");
        }
    }
    if (depth || (profiles.empty() && sheet.css.empty()) || profiles.size() > 256 ||
        css.find_first_not_of(" \t\r\n") != std::string::npos) {
        throw std::runtime_error("expected @page profiles");
    }
    return sheet;
}
} // namespace

Stylesheet compile_styles(const fs::path& file) {
    auto src = expand(file);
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
    return parse(css);
}
} // namespace typiset
