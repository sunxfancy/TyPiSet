#include "doi.hpp"
#include "utf8.hpp"
#include <charconv>
#include <cstdlib>
#include <memory>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <shellapi.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#endif
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <typiset/book.hpp>
#include <algorithm>
#include <set>
namespace fs = std::filesystem;
#ifndef TYPISET_READER_ONLY
namespace typiset {
void init_paper(std::string_view name, const std::filesystem::path& directory);
}
#endif

static std::string path_utf8(const fs::path& path) {
    auto bytes = path.u8string();
    return {reinterpret_cast<const char*>(bytes.data()), bytes.size()};
}

#ifndef TYPISET_READER_ONLY
static fs::path default_font(const fs::path& program) {
    std::error_code ec;
    fs::path executable;
#ifdef _WIN32
    std::wstring path(32768, L'\0');
    auto length =
        GetEnvironmentVariableW(L"TYPISET_FONT", path.data(), static_cast<DWORD>(path.size()));
    if (length && length < path.size()) {
        return path.substr(0, length);
    }
    length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (length && length < path.size()) {
        executable = path.substr(0, length);
    }
#else
    if (auto env = std::getenv("TYPISET_FONT"); env && *env) {
        return env;
    }
#ifdef __linux__
    executable = fs::read_symlink("/proc/self/exe", ec);
#elif defined(__APPLE__)
    uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    std::vector<char> path(size);
    if (size && _NSGetExecutablePath(path.data(), &size) == 0) {
        executable = fs::weakly_canonical(path.data(), ec);
    }
#endif
#endif
    if (executable.empty() && program.has_parent_path()) {
        executable = fs::absolute(program, ec);
    }
    if (executable.empty()) {
        return {};
    }
    auto bundled = executable.parent_path() / "fonts" / "NotoSerifSC.ttf";
    return fs::is_regular_file(bundled, ec) ? bundled : fs::path{};
}
#endif

std::string read(const fs::path& path) {
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    auto n = in.tellg();
    if (n < 0 || n > 16 * 1024 * 1024) {
        throw std::runtime_error(std::string("cannot read or oversized: ") + path_utf8(path));
    }
    std::string data(static_cast<size_t>(n), 0);
    if (!in.seekg(0).read(data.data(), n)) {
        throw std::runtime_error("read failed");
    }
    return data;
}

int number(std::string_view s) {
    int v = 0;
    auto end = s.data() + s.size();
    auto [ptr, ec] = std::from_chars(s.data(), end, v);
    if (ec != std::errc{} || ptr != end) {
        throw std::runtime_error("invalid dimension");
    }
    return v;
}

static typiset::Target dimensions(const fs::path& arg) {
    const auto dims = path_utf8(arg);
    auto x = dims.find('x');
    if (x == dims.npos) {
        throw std::runtime_error("expected WIDTHxHEIGHT");
    }
    return {number(dims.substr(0, x)), number(dims.substr(x + 1))};
}

static bool indexed(const fs::path& file) {
    std::ifstream in(file, std::ios::binary);
    char prefix[8];
    return in.read(prefix, 8) && typiset::is_book({prefix, 8});
}

// A standalone page PDF cannot link to destinations in omitted pages.
static std::string single_page(typiset::Layout page) {
    std::set<std::string> anchors;
    for (const auto& line : page.pages.at(0)) {
        if (!line.anchor.empty()) {
            anchors.insert(line.anchor);
        }
        for (const auto& link : line.links) {
            if (link.target.starts_with("fn:") || link.target.starts_with("bib:")) {
                anchors.insert("@" + link.target);
            }
        }
    }
    for (auto& line : page.pages.at(0)) {
        std::erase_if(line.links, [&](const auto& link) {
            return !anchors.contains(link.target) && !typiset::reference_url(link.target);
        });
    }
    return typiset::pdf(page);
}

int main(int argc, char** args) try {
    // The narrow Windows CRT argv has already lost filenames outside the active
    // ANSI code page. Keep native paths until a UTF-8 source name is needed.
#ifdef _WIN32
    std::unique_ptr<wchar_t*, decltype(&LocalFree)> wide(
        CommandLineToArgvW(GetCommandLineW(), &argc), LocalFree);
    if (!wide) {
        throw std::runtime_error("cannot parse Windows command line");
    }
    std::vector<fs::path> argv(wide.get(), wide.get() + argc);
#else
    std::vector<fs::path> argv(args, args + argc);
#endif
    using namespace typiset;
    std::string data;
    if (argc == 3 && argv[1] == "indexes") {
        BookReader book(argv[2]);
        for (auto index : book.indexes()) {
            std::cout << index.target.width << "x" << index.target.height << " " << index.pages
                      << "\n";
        }
        return 0;
    }
#ifndef TYPISET_READER_ONLY
    if (argc == 4 && argv[1] == "init") {
        init_paper(path_utf8(argv[2]), argv[3]);
        std::cout << "In the new project directory, run:\n"
                     "typiset build paper.md paper.typs --style paper.scss\n"
                     "typiset export paper.typs paper.pdf --target 612x792 --format pdf\n";
        return 0;
    }
    if (argc >= 4 && argv[1] == "build") {
        std::vector<Target> targets;
        std::vector<PackageSource> packages;
        std::vector<fs::path> fonts;
        std::vector<fs::path> bold_fonts;
        std::vector<fs::path> italic_fonts;
        std::vector<fs::path> bold_italic_fonts;
        const fs::path* script = nullptr;
        const fs::path* style = nullptr;
        std::string numbering;
        for (int i = 4; i < argc; i += 2) {
            const auto flag = path_utf8(argv[i]);
            if (i + 1 == argc) {
                throw std::runtime_error("missing option value");
            }
            if (flag == "--index") {
                targets.push_back(dimensions(argv[i + 1]));
                continue;
            }
            if (flag == "--font") {
                fonts.emplace_back(argv[i + 1]);
            } else if (flag == "--font-bold") {
                bold_fonts.emplace_back(argv[i + 1]);
            } else if (flag == "--font-bold-italic") {
                bold_italic_fonts.emplace_back(argv[i + 1]);
            } else if (flag == "--font-italic") {
                italic_fonts.emplace_back(argv[i + 1]);
            } else if (flag == "--package") {
                auto name = path_utf8(argv[i + 1]);
                if (!name.ends_with(".mjs")) {
                    throw std::runtime_error(name + ": expected a .mjs package");
                }
                packages.push_back({std::move(name), read(argv[i + 1])});
            } else if (flag == "--bib") {
                packages.push_back({path_utf8(argv[i + 1]), read(argv[i + 1]), true});
            } else if (flag == "--line-numbers" && numbering.empty()) {
                numbering = path_utf8(argv[i + 1]);
                if (numbering != "continuous" && numbering != "page" && numbering != "none") {
                    throw std::runtime_error("expected --line-numbers page, continuous or none");
                }
                continue;
            } else if (flag == "--style" && !style) {
                style = &argv[i + 1];
            } else if (flag == "--script" && !script) {
                script = &argv[i + 1];
            } else {
                throw std::runtime_error("unknown or repeated build flag: " + std::string(flag));
            }
            if (fs::exists(argv[3]) && fs::equivalent(argv[i + 1], argv[3])) {
                throw std::runtime_error("refusing to overwrite build input");
            }
        }
        auto markdown = read(argv[2]);
        std::string_view content(markdown);
        if (content.starts_with("\xef\xbb\xbf")) {
            content.remove_prefix(3);
        }
        if (fonts.empty() && (non_ascii(content) || !bold_fonts.empty() || !italic_fonts.empty() ||
                              !bold_italic_fonts.empty())) {
            auto face = default_font(argv[0]);
            if (!face.empty()) {
                fonts.push_back(std::move(face));
            }
        }
        auto sheet = style ? compile_styles(*style) : Stylesheet{};
        if (!numbering.empty()) {
            sheet.css += "\nh1 { typiset-line-numbers: " + numbering + "; }";
        }
        auto ir = compile_ir(std::move(markdown), script ? read(*script) : "", sheet, packages);
        auto doc = lower_ir(ir,
                            fs::absolute(argv[2]).parent_path(),
                            fonts,
                            bold_fonts,
                            italic_fonts,
                            bold_italic_fonts);
        data = encode_book(ir, doc, targets);
    } else
#endif
        if ((argc == 8 || (argc == 10 && argv[8] == "--page")) && argv[1] == "export" &&
            argv[4] == "--target" && argv[6] == "--format" && argv[7] == "pdf") {
        const auto target = dimensions(argv[5]);
        if (argc == 10) {
            int page = number(path_utf8(argv[9]));
            if (page < 1) {
                throw std::runtime_error("page numbers start at 1");
            }
            BookReader book(argv[2]);
            data = single_page(book.shared_page(target, static_cast<unsigned>(page)));
            auto io = book.stats();
            std::cerr << "chunks=" << io.chunks << " bytes_read=" << io.bytes_read
                      << " bytes_expanded=" << io.bytes_expanded << "\n";
        } else {
            auto doc = indexed(argv[2]) ? BookReader(argv[2]).document() : decode(read(argv[2]));
            data = pdf(layout(doc, target));
        }
    } else {
#ifndef TYPISET_READER_ONLY
        std::cerr << "typiset init ieee|acm NEW_DIRECTORY\n"
                  << "typiset build INPUT.md OUTPUT.typs [--font face.ttf] "
                     "[--font-bold bold.ttf] [--font-italic italic.ttf] [--font-bold-italic "
                     "bolditalic.ttf] "
                     "[--package parser.mjs] "
                     "[--bib references.bib] "
                     "[--script build.js] [--line-numbers page|continuous|none] "
                     "[--style FILE.scss|FILE.sass] [--index WIDTHxHEIGHT]...\n";
#endif
        std::cerr << "typiset export INPUT.typs OUTPUT.pdf --target WIDTHxHEIGHT "
                     "--format pdf [--page N]\ntypiset indexes INPUT.typs\n";
        return 2;
    }
    if (fs::exists(argv[3]) && fs::equivalent(argv[2], argv[3])) {
        throw std::runtime_error("refusing to overwrite input");
    }
    std::ofstream out(argv[3], std::ios::binary);
    out.exceptions(std::ios::failbit | std::ios::badbit);
    out.write(data.data(), static_cast<std::streamsize>(data.size()));
    out.close();
    return 0;
} catch (const std::exception& e) {

    std::cerr << "typiset: " << e.what() << '\n';
    return 1;
}
