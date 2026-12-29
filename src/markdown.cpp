#include "compiler_internal.hpp"
#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace typiset {
namespace {
Appearance take_appearance(std::string& line) {
    Appearance look;
    if (line.starts_with('\x1d')) {
        auto end = line.find('\t');
        std::istringstream fields(line.substr(1, end - 1));
        if (end == line.npos ||
            !(fields >> look.size >> look.face >> look.inset >> look.color >> look.firstIndent)) {
            throw std::runtime_error("invalid style");
        }
        line.erase(0, end + 1);
    }
    return look;
}

void read_separator(std::istream& lines, const std::string& line) {
    std::string sep;
    if (!std::getline(lines, sep)) {
        throw std::runtime_error("missing table separator");
    }
    if (sep.ends_with('\r')) {
        sep.pop_back();
    }
    if (!sep.starts_with('|') || !sep.ends_with('|') || sep.find_first_not_of("-| ") != sep.npos ||
        std::count(sep.begin(), sep.end(), '|') != std::count(line.begin(), line.end(), '|')) {
        throw std::runtime_error("expected |---|---| table separator");
    }
    for (size_t pos = 1; pos < sep.size();) {
        auto end = sep.find('|', pos);
        if (std::ranges::count(std::string_view(sep).substr(pos, end - pos), '-') < 3) {
            throw std::runtime_error("invalid table separator");
        }
        pos = end + 1;
    }
}

void parse_image(Block& b, const std::filesystem::path& root, size_t& remaining, int& figure) {
    auto& meta = b.component;
    std::istringstream fields(b.text);
    std::string path;
    std::string options;
    std::string caption;
    if (!std::getline(fields, path, '\t') || !std::getline(fields, options, '\t') ||
        !std::getline(fields, caption)) {
        throw std::runtime_error("missing image parameters");
    }
    int x;
    int y;
    int w;
    int h;
    std::istringstream settings(options);
    std::string extra;
    if (!(settings >> meta.widthPercent >> meta.captionTop >> meta.panelIndex >> meta.panelCount >>
          x >> y >> w >> h) ||
        settings >> extra) {
        throw std::runtime_error("invalid image parameters");
    }
    b.image = read_figure(root, path, remaining);
    if (x || y || w || h) {
        auto& src = b.image;
        if (x < 0 || y < 0 || w < 1 || h < 1 || x > src.width - w || y > src.height - h) {
            throw std::runtime_error("crop exceeds source dimensions: " + path);
        }
        Raster cropped{w, h, {}};
        cropped.rgb.reserve(3ULL * w * h);
        for (int row = 0; row < h; ++row) {
            cropped.rgb.append(src.rgb, 3ULL * ((y + row) * src.width + x), 3ULL * w);
        }
        remaining += src.rgb.size() - cropped.rgb.size();
        src = std::move(cropped);
    }
    b.text = std::move(caption);
    b.role = Role::figure;
    if (meta.panelIndex <= 1) {
        ++figure;
    }
}

Block parse_component(const std::string& line,
                      const Appearance& look,
                      const std::filesystem::path& root,
                      size_t& remaining,
                      int& figure) {
    std::istringstream record(line.substr(1));
    std::string type;
    std::string indent;
    Block b{};
    b.appearance = look;
    auto& meta = b.component;
    if (!std::getline(record, type, '\t') || !std::getline(record, meta.command, '\t') ||
        !std::getline(record, meta.anchor, '\t') || !std::getline(record, indent, '\t') ||
        !std::getline(record, b.text) || indent.size() != 1) {
        throw std::runtime_error("invalid component record");
    }
    meta.indent = indent.front() - '0';
    if (type == "heading") {
        meta.style = NodeStyle::heading;
    } else if (type == "emphasis") {
        meta.style = NodeStyle::emphasis;
    } else if (type == "step") {
        meta.style = NodeStyle::step;
    } else if (type == "equation") {
        meta.style = NodeStyle::equation;
    } else if (type == "aligned") {
        meta.style = NodeStyle::aligned;
    } else if (type == "code") {
        meta.style = NodeStyle::code;
    } else if (type == "drawing") {
        meta.style = NodeStyle::drawing;
    } else if (type == "thead" || type == "tr") {
        const auto sep = b.text.find('\t');
        if (sep == b.text.npos) {
            throw std::runtime_error("missing table metadata");
        }
        meta.grid = b.text.substr(0, sep);
        b.text.erase(0, sep + 1);
        b.role = type == "thead" ? Role::tableHead : Role::tableRow;
    } else if (type == "image") {
        parse_image(b, root, remaining, figure);
    } else if (type != "text") {
        throw std::runtime_error("unsupported component node");
    }
    return b;
}
} // namespace

Document parse_markdown(const std::string& markdown, const std::filesystem::path& root) {
    std::istringstream lines(markdown);
    std::string line;
    Document doc;
    bool paragraph = false;
    bool first = true;
    bool table = false;
    bool chinese = false;
    int figure = 0;
    size_t remaining = 8 * 1024 * 1024;
    while (std::getline(lines, line)) {
        if (line.ends_with('\r')) {
            line.pop_back();
        }
        auto look = take_appearance(line);
        if (line.size() < 2 || line.front() != '|' || line.back() != '|') {
            table = false;
        }
        if (line.find_first_not_of(" \t") == std::string::npos) {
            paragraph = false;
            continue;
        }
        if (first && (line == "@article" || line == "@article zh-CN")) {
            chinese = line == "@article zh-CN";
            doc.article = true;
            first = false;
            continue;
        }
        first = false;
        // Only the trusted QuickJS adapter can emit a component record.
        if (line.starts_with('\x1e')) {
            auto b = parse_component(line, look, root, remaining, figure);
            doc.blocks.push_back(std::move(b));
            paragraph = false;
            continue;
        }
        if (line.starts_with("![") && line.ends_with(')') && line.find("](") != line.npos) {
            auto at = line.find("](");
            Block b{0,
                    (chinese ? "图 " : "Figure ") + std::to_string(++figure) +
                        (chinese ? "  " : ". ") + line.substr(2, at - 2),
                    Role::figure};
            b.image = read_figure(root, line.substr(at + 2, line.size() - at - 3), remaining);
            doc.blocks.push_back(std::move(b));
            paragraph = false;
            continue;
        }
        if (line.starts_with('|') && line.ends_with('|') &&
            std::count(line.begin(), line.end(), '|') >= 3) {
            if (!table) {
                read_separator(lines, line);
            }
            doc.blocks.push_back({0, line, table ? Role::tableRow : Role::tableHead});
            table = true;
            paragraph = false;
            continue;
        }
        if (line.starts_with("$$") || line.starts_with("\\[")) {
            std::string end = line.starts_with("$$") ? "$$" : "\\]";
            std::string math = line.substr(0, line.find_last_not_of(" \t") + 1);
            while (math.size() <= 2 || !math.ends_with(end)) {
                if (!std::getline(lines, line)) {
                    throw std::runtime_error("unclosed display formula");
                }
                if (line.ends_with('\r')) {
                    line.pop_back();
                }
                math += " " + line.substr(0, line.find_last_not_of(" \t") + 1);
            }
            doc.blocks.push_back({0, math});
            doc.blocks.back().appearance = look;
            paragraph = false;
            continue;
        }
        if (doc.article && line.starts_with("@") && !line.starts_with("@page ")) {
            doc.blocks.push_back({0, line});
            doc.blocks.back().appearance = look;
            paragraph = false;
            continue;
        }
        if (line.starts_with("@page ")) {
            Profile p{};
            std::istringstream args(line.substr(6));
            std::string extra;
            if (!(args >> p.target.width >> p.target.height >> p.margin >> p.columns >> p.size) ||
                args >> extra) {
                throw std::runtime_error("expected @page width height margin columns size");
            }
            doc.profiles.push_back(p);
            paragraph = false;
            continue;
        }
        auto n = line.find_first_not_of('#');
        if (n >= 1 && n <= 6 && n < line.size() && line[n] == ' ') {
            doc.blocks.push_back({static_cast<int>(n), line.substr(n + 1)});
            doc.blocks.back().appearance = look;
            paragraph = false;
        } else {
            if (paragraph) {
                doc.blocks.back().text += " " + line;
            } else {
                doc.blocks.push_back({0, line});
                doc.blocks.back().appearance = look;
            }
            paragraph = true;
        }
    }
    if (doc.article) {
        prepare_article(doc, chinese);
    }
    return doc;
}
} // namespace typiset
