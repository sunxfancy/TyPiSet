#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <typiset/typiset.hpp>
#include <vector>
#include <zeroerr/assert.h>
#include <zeroerr/unittest.h>

namespace fs = std::filesystem;
using namespace typiset;

namespace {
struct ConvertCase {
    std::string preamble;
    std::string input;
    std::string expected;
    size_t line = 0;
};

struct ConvertFile {
    fs::path path;
    std::string kind;
    std::string preamble;
    std::map<std::string, std::string> options;
    std::vector<ConvertCase> cases;
};

std::string read_file(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw std::runtime_error("cannot read " + path.string());
    }
    return {std::istreambuf_iterator<char>(in), {}};
}

void write_file(const fs::path& path, const std::string& text) {
    fs::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary);
    out.exceptions(std::ios::failbit | std::ios::badbit);
    out << text;
}

std::string normalize(std::string text) {
    std::string out;
    out.reserve(text.size());
    for (size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\r') {
            if (i + 1 < text.size() && text[i + 1] == '\n') {
                ++i;
            }
            out += '\n';
        } else {
            out += text[i];
        }
    }
    if (!out.empty() && out.back() != '\n') {
        out += '\n';
    }
    return out;
}

std::string rtrim(std::string_view line) {
    while (!line.empty() && (line.back() == ' ' || line.back() == '\t')) {
        line.remove_suffix(1);
    }
    return std::string(line);
}

bool delimiter(std::string_view line, std::string_view mark) {
    return rtrim(line) == mark;
}

std::string trim(std::string_view text) {
    const auto first = text.find_first_not_of(" \t");
    if (first == text.npos) {
        return {};
    }
    const auto last = text.find_last_not_of(" \t");
    return std::string(text.substr(first, last - first + 1));
}

bool option_key(std::string_view key) {
    if (key.empty() || key.front() < 'a' || key.front() > 'z') {
        return false;
    }
    for (char c : key) {
        const bool ok = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
        if (!ok) {
            return false;
        }
    }
    return true;
}

std::string kind_of(const fs::path& path) {
    auto stem = path.stem().string();
    auto dash = stem.find('-');
    if (dash != std::string::npos) {
        stem.resize(dash);
    }
    if (stem == "scss") {
        return "sass";
    }
    return stem;
}

ConvertFile parse_convert_file(const fs::path& path) {
    ConvertFile file;
    file.path = path;
    file.kind = kind_of(path);
    const auto text = normalize(read_file(path));
    std::istringstream in(text);
    std::string line;
    size_t number = 0;
    enum class Mode { header, input, output } mode = Mode::header;
    ConvertCase current;
    std::string block_key;
    std::string pending;
    auto finish_case = [&] {
        if (mode == Mode::header) {
            return;
        }
        if (mode != Mode::output) {
            throw std::runtime_error(path.string() + ": unclosed input starting at line " +
                                     std::to_string(current.line));
        }
        current.input = normalize(current.input);
        current.expected = normalize(current.expected);
        file.cases.push_back(std::move(current));
        current = {};
        current.preamble = pending;
        pending.clear();
        mode = Mode::header;
    };
    auto read_option = [&](const std::string& raw) {
        if (raw.empty() || raw.starts_with('#')) {
            if (block_key.empty()) {
                return true;
            }
        }
        const auto colon = raw.find(':');
        const auto key = colon == raw.npos ? std::string{} : trim(raw.substr(0, colon));
        const bool option_line =
            colon != raw.npos && option_key(key) && !raw.starts_with(' ') && !raw.starts_with('\t');
        if (!block_key.empty() && !option_line) {
            file.options[block_key] += raw;
            file.options[block_key] += '\n';
            return true;
        }
        if (!option_line) {
            return false;
        }
        auto value = trim(raw.substr(colon + 1));
        file.options[key] = value;
        if (!value.empty()) {
            file.options[key] += '\n';
            block_key.clear();
        } else {
            block_key = key;
        }
        return true;
    };
    while (std::getline(in, line)) {
        ++number;
        if (delimiter(line, "<<<")) {
            finish_case();
            mode = Mode::input;
            current.line = number;
            block_key.clear();
            continue;
        }
        if (delimiter(line, ">>>")) {
            if (mode != Mode::input) {
                throw std::runtime_error(path.string() + ": >>> without <<< at line " +
                                         std::to_string(number));
            }
            mode = Mode::output;
            continue;
        }
        if (mode == Mode::input) {
            current.input += line;
            current.input += '\n';
            continue;
        }
        if (mode == Mode::output) {
            if (line.empty() || line.starts_with('#')) {
                pending += line;
                pending += '\n';
                continue;
            }
            current.expected += pending;
            pending.clear();
            current.expected += line;
            current.expected += '\n';
            continue;
        }
        file.preamble += line;
        file.preamble += '\n';
        if (!read_option(line) && !line.empty() && !line.starts_with('#')) {
            throw std::runtime_error(path.string() + ": expected option at line " +
                                     std::to_string(number));
        }
    }
    if (mode == Mode::output) {
        current.expected += pending;
        pending.clear();
    }
    finish_case();
    if (file.cases.empty()) {
        throw std::runtime_error(path.string() + ": no <<< / >>> cases");
    }
    return file;
}

std::string option(const ConvertFile& file, std::string_view key, std::string fallback = {}) {
    auto it = file.options.find(std::string(key));
    if (it == file.options.end()) {
        return fallback;
    }
    auto value = it->second;
    if (!value.empty() && value.back() == '\n') {
        value.pop_back();
    }
    return value;
}

fs::path repo_root() {
    return fs::path(TYPISET_CONVERT).parent_path().parent_path();
}

fs::path resolve_path(const std::string& value) {
    fs::path path = value;
    if (path.is_relative()) {
        path = repo_root() / path;
    }
    return path;
}

void copy_modules(const ConvertFile& file, const fs::path& scratch) {
    std::istringstream in(option(file, "module"));
    for (std::string item; in >> item;) {
        auto source = resolve_path(item);
        fs::copy_file(source, scratch / source.filename(), fs::copy_options::overwrite_existing);
    }
}

Stylesheet load_sheet(const ConvertFile& file, const fs::path& scratch) {
    Stylesheet sheet;
    auto style = option(file, "style");
    auto css = option(file, "css");
    if (!style.empty()) {
        sheet = compile_styles(resolve_path(style));
    }
    if (!css.empty()) {
        auto path = scratch / "inline.scss";
        write_file(path, css.back() == '\n' ? css : css + '\n');
        auto extra = compile_styles(path);
        sheet.pages.insert(sheet.pages.end(), extra.pages.begin(), extra.pages.end());
        sheet.css += extra.css;
    }
    return sheet;
}

std::string visible(std::string_view text) {
    std::string out;
    for (unsigned char c : text) {
        if (c < 32 && c != '\t') {
            const char* hex = "0123456789abcdef";
            out += "\\x";
            out += hex[c >> 4];
            out += hex[c & 15];
        } else {
            out += static_cast<char>(c);
        }
    }
    return out;
}

std::string face_name(Face face) {
    switch (face) {
    case Face::mono:
        return "mono";
    case Face::roman:
        return "roman";
    case Face::bold:
        return "bold";
    case Face::italic:
        return "italic";
    case Face::boldItalic:
        return "boldItalic";
    }
    return "face";
}

std::string dump_layout(const Layout& layout) {
    std::ostringstream out;
    unsigned page_no = 0;
    for (const auto& page : layout.pages) {
        ++page_no;
        out << "page " << page_no << " " << layout.target.width << "x" << layout.target.height
            << "\n";
        for (const auto& line : page) {
            out << line.x << " " << line.y << " " << line.size << " " << face_name(line.face);
            if (line.color >= 0) {
                out << " #" << std::hex << std::setw(6) << std::setfill('0') << line.color
                    << std::dec << std::setfill(' ');
            }
            std::string text = line.text;
            bool drawing = false;
            if (text.empty()) {
                for (const auto& run : line.runs) {
                    if (!run.mathSource.empty()) {
                        text += "$" + run.mathSource + "$";
                    } else if (run.content.find(" m ") != std::string::npos &&
                               run.content.find(" l ") != std::string::npos) {
                        drawing = true;
                    } else {
                        text += run.content;
                    }
                }
            }
            if (!text.empty()) {
                out << " " << visible(text);
            } else if (!line.image.rgb.empty()) {
                out << " image " << line.drawWidth << "x" << line.drawHeight;
            } else if (drawing || line.drawWidth || line.drawHeight) {
                out << " drawing " << line.drawWidth << "x" << line.drawHeight;
            }
            out << "\n";
        }
    }
    return out.str();
}

std::string dump_stylesheet(const Stylesheet& sheet) {
    std::ostringstream out;
    for (const auto& page : sheet.pages) {
        out << "page " << page.target.width << "x" << page.target.height
            << " margin=" << page.margin << " columns=" << page.columns << " size=" << page.size;
        if (page.gutter) {
            out << " gutter=" << page.gutter;
        }
        if (page.columnGap != 16) {
            out << " gap=" << page.columnGap;
        }
        if (page.separate_edges()) {
            out << " edges=" << page.left_margin() << "," << page.right_margin() << ","
                << page.bottom_margin();
        }
        out << "\n";
    }
    auto css = sheet.css;
    const auto first = css.find_first_not_of(" \t\r\n");
    if (first != std::string::npos) {
        css.erase(0, first);
        if (!sheet.pages.empty()) {
            out << "---\n";
        }
        out << css;
        if (css.back() != '\n') {
            out << "\n";
        }
    }
    return out.str();
}

Target parse_target(const std::string& value) {
    auto x = value.find('x');
    if (x == std::string::npos) {
        throw std::runtime_error("expected WIDTHxHEIGHT target");
    }
    return {std::stoi(value.substr(0, x)), std::stoi(value.substr(x + 1))};
}

std::string convert_case(const ConvertFile& file,
                         const ConvertCase& item,
                         const fs::path& scratch) {
    try {
        if (file.kind == "xml") {
            auto ir = compile_ir(item.input, option(file, "script"), load_sheet(file, scratch));
            auto out = dump_xml(ir);
            out += "---\n";
            for (const auto& line : ir.flow) {
                const auto& node = ir.nodes.at(line.node);
                out += node.tag.empty() ? "-" : node.tag;
                if (!line.prefix.empty()) {
                    out += " [";
                    out += visible(line.prefix);
                    out += "]";
                }
                const auto& content = line.content(ir.nodes);
                if (!content.empty()) {
                    out += " ";
                    out += visible(content);
                }
                out += "\n";
            }
            return out;
        }
        if (file.kind == "sass" || file.kind == "style") {
            auto stem = file.path.stem().string();
            auto fallback = (stem == "sass" || stem.starts_with("sass-")) ? "sass" : "scss";
            auto syntax = option(file, "syntax", fallback);
            if (syntax != "sass" && syntax != "scss") {
                throw std::runtime_error("expected syntax sass or scss");
            }
            copy_modules(file, scratch);
            auto path = scratch / ("sheet." + syntax);
            write_file(path, item.input);
            if (file.kind == "sass") {
                auto css = compile_css(path);
                if (!css.empty() && css.back() != '\n') {
                    css += '\n';
                }
                return css;
            }
            return dump_stylesheet(compile_styles(path));
        }
        if (file.kind == "pdf") {
            auto root = option(file, "root");
            auto doc = compile(item.input,
                               option(file, "script"),
                               load_sheet(file, scratch),
                               root.empty() ? fs::path{} : resolve_path(root));
            Target target{595, 842};
            auto specified = option(file, "target");
            if (!specified.empty()) {
                target = parse_target(specified);
            } else if (!doc.profiles.empty()) {
                target = doc.profiles.front().target;
            }
            auto laid = layout(doc, target);
            auto bytes = pdf(laid);
            if (!bytes.starts_with("%PDF")) {
                throw std::runtime_error("pdf output missing header");
            }
            if (pdf(layout(doc, target)) != bytes) {
                throw std::runtime_error("pdf output is not deterministic");
            }
            return dump_layout(laid);
        }
        throw std::runtime_error("unknown conversion " + file.kind);
    } catch (const std::exception& e) {
        std::string message = e.what();
        const auto root = scratch.string();
        for (size_t pos = 0; (pos = message.find(root, pos)) != std::string::npos;) {
            message.replace(pos, root.size(), ".");
        }
        for (const char* name : {"sheet.scss", "sheet.sass", "inline.scss"}) {
            auto pos = message.find(name);
            if (pos == std::string::npos) {
                continue;
            }
            auto begin = pos;
            while (begin > 0 && message[begin - 1] != ' ' && message[begin - 1] != '\n') {
                --begin;
            }
            message.replace(begin, pos + std::char_traits<char>::length(name) - begin, name);
        }
        return std::string("! ") + message + "\n";
    }
}

std::string render_file(const ConvertFile& file, const std::vector<std::string>& outputs) {
    if (outputs.size() != file.cases.size()) {
        throw std::runtime_error("missing updated output");
    }
    std::ostringstream out;
    out << file.preamble;
    for (size_t i = 0; i < file.cases.size(); ++i) {
        const auto& item = file.cases[i];
        out << item.preamble;
        out << "<<<\n";
        out << item.input;
        out << ">>>\n";
        out << outputs[i];
    }
    return out.str();
}

std::string diff_text(std::string_view expected, std::string_view actual) {
    std::istringstream left{std::string(expected)};
    std::istringstream right{std::string(actual)};
    std::string a;
    std::string b;
    size_t line = 0;
    std::ostringstream out;
    while (true) {
        const bool ha = static_cast<bool>(std::getline(left, a));
        const bool hb = static_cast<bool>(std::getline(right, b));
        if (!ha && !hb) {
            break;
        }
        ++line;
        if (!ha || !hb || a != b) {
            out << "line " << line << "\n- " << (ha ? a : "<eof>") << "\n+ " << (hb ? b : "<eof>")
                << "\n";
            if (out.tellp() > 1200) {
                out << "...\n";
                break;
            }
        }
    }
    return out.str();
}

bool updating() {
    const char* flag = std::getenv("TYPISET_UPDATE_CONVERT");
    return flag && flag[0] && std::string_view(flag) != "0";
}

std::vector<fs::path> convert_files() {
    std::vector<fs::path> files;
    const fs::path root = TYPISET_CONVERT;
    if (!fs::is_directory(root)) {
        throw std::runtime_error("missing conversion fixtures: " + root.string());
    }
    for (const auto& entry : fs::directory_iterator(root)) {
        if (entry.path().extension() == ".txt") {
            files.push_back(entry.path());
        }
    }
    std::sort(files.begin(), files.end());
    return files;
}
} // namespace

TEST_CASE("convert: golden <<< / >>> fixtures cover xml, sass, style and pdf") {
    const auto files = convert_files();
    REQUIRE(!files.empty());
    const auto scratch = fs::temp_directory_path() / "typiset-convert";
    fs::create_directories(scratch);
    int failures = 0;
    for (const auto& path : files) {
        auto file = parse_convert_file(path);
        std::vector<std::string> outputs;
        size_t index = 0;
        for (const auto& item : file.cases) {
            ++index;
            auto actual = normalize(convert_case(file, item, scratch));
            outputs.push_back(actual);
            if (updating()) {
                continue;
            }
            if (actual != item.expected) {
                ++failures;
                CHECK(actual == item.expected);
                std::cerr << path.filename().string() << " case " << index << " line " << item.line
                          << "\n"
                          << diff_text(item.expected, actual);
            }
        }
        if (updating()) {
            write_file(path, render_file(file, outputs));
        }
    }
    CHECK(failures == 0);
}
