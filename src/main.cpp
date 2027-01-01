#include "library_html.hpp"
#include <typiset/view_plan.hpp>
#include "doi.hpp"
#include "reading_html.hpp"
#include "incremental.hpp"
#include <chrono>
#include <thread>
#include <typiset/error.hpp>
#include "path_utf8.hpp"
#include "doi.hpp"
#include "utf8.hpp"
#include <charconv>
#include <cstdlib>
#include <memory>
#include <limits>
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
#include <typiset/view.hpp>
#include <typiset/reading.hpp>
#include <algorithm>
#include <set>
namespace fs = std::filesystem;
#ifndef TYPISET_READER_ONLY
#include "compiler_internal.hpp"
#include "live_preview.hpp"
#endif

using typiset::path_utf8;
#ifndef TYPISET_READER_ONLY
static fs::path executable_directory(const fs::path& program) {
    std::error_code ec;
    fs::path executable;
#ifdef _WIN32
    std::wstring path(32768, L'\0');
    auto length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (length && length < path.size()) {
        executable = path.substr(0, length);
    }
#else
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
    return executable.parent_path();
}

static fs::path default_font(const fs::path& program) {
#ifdef _WIN32
    std::wstring path(32768, L'\0');
    auto length =
        GetEnvironmentVariableW(L"TYPISET_FONT", path.data(), static_cast<DWORD>(path.size()));
    if (length && length < path.size()) {
        return path.substr(0, length);
    }
#else
    if (auto env = std::getenv("TYPISET_FONT"); env && *env) {
        return env;
    }
#endif
    std::error_code ec;
    const auto directory = executable_directory(program);
    if (directory.empty()) {
        return {};
    }
    auto bundled = directory / "fonts" / "NotoSerifSC.ttf";
    return fs::is_regular_file(bundled, ec) ? bundled : fs::path{};
}
#endif

void write_output(const fs::path& path, std::string_view bytes) {
    std::ofstream out(path, std::ios::binary);
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    out.close();
    if (!out) {
        throw typiset::Error(
            typiset::ErrorCode::io, "cannot write output", {.source = path_utf8(path)});
    }
}

std::string read(const fs::path& path) {
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    auto n = in.tellg();
    if (n < 0 || n > 16 * 1024 * 1024) {
        throw typiset::Error(
            typiset::ErrorCode::io, "cannot read or oversized", {.source = path_utf8(path)});
    }
    std::string data(static_cast<size_t>(n), 0);
    if (!in.seekg(0).read(data.data(), n)) {
        throw typiset::Error(typiset::ErrorCode::io, "read failed", {.source = path_utf8(path)});
    }
    return data;
}

int number(std::string_view s) {
    int v = 0;
    auto end = s.data() + s.size();
    auto [ptr, ec] = std::from_chars(s.data(), end, v);
    if (ec != std::errc{} || ptr != end) {
        throw typiset::Error(typiset::ErrorCode::argument, "invalid dimension");
    }
    return v;
}

static typiset::Target dimensions(const fs::path& arg) {
    const auto dims = path_utf8(arg);
    auto x = dims.find('x');
    if (x == dims.npos) {
        throw typiset::Error(typiset::ErrorCode::argument, "expected WIDTHxHEIGHT");
    }
    return {number(dims.substr(0, x)), number(dims.substr(x + 1))};
}

static bool indexed(const fs::path& file) {
    std::ifstream in(file, std::ios::binary);
    char prefix[12];
    return in.read(prefix, 12) && typiset::is_book({prefix, 12});
}

static typiset::LogicalView open_view(const fs::path& file) {
    return typiset::LogicalView(indexed(file) ? typiset::BookReader(file).document()
                                              : typiset::decode(read(file)));
}

// A standalone page PDF cannot link to destinations in omitted pages.
static std::string single_page(const typiset::Layout& page) {
    // Keep link rectangles so painted label colour matches the full export.
    // pdf() omits annotations whose destinations are not on this page.
    return typiset::pdf(page);
}

static std::string checked_pdf(const typiset::Layout& layout,
                               bool json,
                               std::vector<typiset::Diagnostic>& diagnostics) {
    // Inspect committed rows only. The fitter can retry several candidate breaks.
    for (size_t p = 0; p < layout.pages.size(); ++p) {
        const typiset::Line* previous = nullptr;
        auto warn = [&](const char* kind, const typiset::Line& line) {
            if (json) {
                diagnostics.push_back({typiset::ErrorCode::layout,
                                       std::string(kind) + " on page " + std::to_string(p + 1) +
                                           " (x=" + std::to_string(line.x) +
                                           ", y=" + std::to_string(line.y) + ")",
                                       {},
                                       typiset::Severity::warning,
                                       {}});
                return;
            }
            std::cerr << "typiset: warning: " << kind << " on page " << p + 1 << " (x=" << line.x
                      << ", y=" << line.y << ")\n";
        };
        for (const auto& line : layout.pages[p]) {
            if (!line.paragraph_row) {
                continue;
            }
            const bool new_column = !previous || previous->column_origin != line.column_origin;
            if (previous && new_column && previous->paragraph_start && !previous->paragraph_end) {
                warn("orphan", *previous);
            }
            if (line.paragraph_end && !line.paragraph_start) {
                if (new_column) {
                    warn("widow", line);
                }
                if (line.last_line_too_short) {
                    warn("runt", line);
                }
            }
            previous = &line;
        }
        if (previous && previous->paragraph_start && !previous->paragraph_end) {
            warn("orphan", *previous);
        }
    }
    return typiset::pdf(layout);
}

// A standalone page PDF cannot link to destinations in omitted pages.
static int preview_command(int argc, const std::vector<fs::path>& argv) {
    using namespace typiset;
    const auto [width, height] = dimensions(argv[4]);
    const int top = number(path_utf8(argv[6]));
    if (top < 0 || height < 1 || height > 20000 || top > std::numeric_limits<int>::max() - height) {
        throw typiset::Error(typiset::ErrorCode::argument, "invalid viewport");
    }
    auto view = open_view(argv[2]);
    if (argc > 7) {
        std::vector<LogicalView> sources;
        sources.push_back(std::move(view));
        int i = 7;
        while (i + 1 < argc && argv[i] == "--source") {
            sources.push_back(open_view(argv[i + 1]));
            i += 2;
        }
        if (i + 1 >= argc || argv[i] != "--blocks") {
            throw typiset::Error(typiset::ErrorCode::argument,
                                 "expected --blocks followed by [source:]block numbers");
        }
        std::vector<BlockRef> order;
        for (++i; i < argc; ++i) {
            const auto token = path_utf8(argv[i]);
            const auto split = token.find(':');
            const bool qualified = split != std::string::npos;
            const int source = qualified ? number(token.substr(0, split)) : 1;
            const int block = number(qualified ? token.substr(split + 1) : token);
            if (source < 1 || static_cast<size_t>(source) > sources.size()) {
                throw typiset::Error(typiset::ErrorCode::argument,
                                     "source number outside input list");
            }
            const auto index = static_cast<size_t>(source - 1);
            if (block < 1 || static_cast<size_t>(block) > sources[index].size()) {
                throw typiset::Error(typiset::ErrorCode::argument, "block number outside document");
            }
            order.push_back({index, static_cast<size_t>(block - 1)});
        }
        view = LogicalView::compose(sources, std::move(order));
    }
    for (const auto& fragment : viewport(view, {width}, top, top + height)) {
        std::cout << fragment.line.text << '\n';
    }
    return 0;
}
#ifndef TYPISET_READER_ONLY
static std::optional<std::string> build_command(int argc,
                                                const std::vector<fs::path>& argv,
                                                std::vector<typiset::Diagnostic>& diagnostics,
                                                typiset::CompileCache* cache = nullptr,
                                                typiset::Layout* preview = nullptr) {
    using namespace typiset;
    bool source_trace = false;
    CompileOptions options;
    BookOptions book;
    const fs::path* script = nullptr;
    const fs::path* style = nullptr;
    std::string numbering;
    for (int i = 4; i < argc; i += 2) {
        const auto flag = path_utf8(argv[i]);
        if (i + 1 == argc) {
            throw typiset::Error(typiset::ErrorCode::argument, "missing option value");
        }
        if (flag == "--trace" && argv[i + 1] == "source" && !source_trace) {
            source_trace = true;
            continue;
        }
        if (flag == "--document-id" || flag == "--revision") {
            auto& value = flag == "--document-id" ? book.document_id : book.revision;
            if (!value.empty() || argv[i + 1].empty()) {
                throw typiset::Error(typiset::ErrorCode::argument, "empty or repeated identifier");
            }
            value = path_utf8(argv[i + 1]);
            continue;
        }
        if (flag == "--index") {
            book.targets.push_back(dimensions(argv[i + 1]));
            continue;
        }
        if (flag == "--font") {
            options.fonts.regular.emplace_back(argv[i + 1]);
        } else if (flag == "--font-bold") {
            options.fonts.bold.emplace_back(argv[i + 1]);
        } else if (flag == "--font-bold-italic") {
            options.fonts.bold_italic.emplace_back(argv[i + 1]);
        } else if (flag == "--font-italic") {
            options.fonts.italic.emplace_back(argv[i + 1]);
        } else if (flag == "--package") {
            auto name = path_utf8(argv[i + 1]);
            if (!name.ends_with(".mjs")) {
                throw typiset::Error(typiset::ErrorCode::argument,
                                     name + ": expected a .mjs package");
            }
            options.packages.push_back({std::move(name), read(argv[i + 1])});
        } else if (flag == "--bib") {
            options.packages.push_back(
                {path_utf8(argv[i + 1]), read(argv[i + 1]), PackageKind::bibliography});
        } else if (flag == "--line-numbers" && numbering.empty()) {
            numbering = path_utf8(argv[i + 1]);
            if (numbering != "continuous" && numbering != "page" && numbering != "none") {
                throw typiset::Error(typiset::ErrorCode::argument,
                                     "expected --line-numbers page, continuous or none");
            }
            continue;
        } else if (flag == "--style" && !style) {
            style = &argv[i + 1];
        } else if (flag == "--script" && !script) {
            script = &argv[i + 1];
        } else {
            throw typiset::Error(typiset::ErrorCode::argument,
                                 "unknown or repeated build flag: " + std::string(flag));
        }
        if (fs::exists(argv[3]) && fs::equivalent(argv[i + 1], argv[3])) {
            throw typiset::Error(typiset::ErrorCode::io, "refusing to overwrite build input");
        }
    }
    auto markdown = read(argv[2]);
    std::string_view content(markdown);
    if (content.starts_with("\xef\xbb\xbf")) {
        content.remove_prefix(3);
    }
    if (options.fonts.regular.empty() &&
        (non_ascii(content) || !options.fonts.bold.empty() || !options.fonts.italic.empty() ||
         !options.fonts.bold_italic.empty())) {
        auto face = default_font(argv[0]);
        if (!face.empty()) {
            options.fonts.regular.push_back(std::move(face));
        }
    }
    options.styles = style ? compile_styles(*style) : Stylesheet{};
    if (!numbering.empty()) {
        options.styles.css += "\nh1 { typiset-line-numbers: " + numbering + "; }";
    }
    options.root = fs::absolute(argv[2]).parent_path();
    if (script) {
        options.script = read(*script);
    }
    const auto manuscript = source_trace ? markdown : std::string{};
    if (cache) {
        const bool plain = !script && options.packages.empty() &&
                           options.styles.css.find("typiset-js") == std::string::npos;
        if (!plain) {
            cache->source = {};
        }
        auto ir =
            plain ? incremental_ir(std::move(markdown), cache->source, options.root, options.styles)
                  : compile_ir(std::move(markdown), options);
        OutlineScope scope(&cache->outlines);
        const auto& fonts = options.fonts;
        auto doc = lower_incremental(
            ir, *cache, options.root, fonts.regular, fonts.bold, fonts.italic, fonts.bold_italic);
        if (source_trace) {
            attach_trace(ir, doc, manuscript, path_utf8(argv[2].filename()), script != nullptr);
        }
        if (preview) {
            *preview = paginate(LogicalView(std::move(doc)), preview->target);
            return std::string{};
        }
        return incremental_book(ir,
                                std::move(doc),
                                std::move(book.targets),
                                book.document_id,
                                book.revision,
                                cache->book);
    }
    auto compilation = compile_report(std::move(markdown), options);
    diagnostics = std::move(compilation.diagnostics);
    for (auto& diagnostic : diagnostics) {
        auto& source = diagnostic.location.source;
        if (script && diagnostic.code == ErrorCode::script && source == "build.js") {
            source = path_utf8(*script);
        } else if (source.empty()) {
            source = path_utf8(argv[2]);
        }
    }
    if (!compilation.result) {
        return std::nullopt;
    }
    if (source_trace) {
        attach_trace(compilation.result->ir,
                     compilation.result->document,
                     manuscript,
                     path_utf8(argv[2].filename()),
                     script != nullptr);
    }
    return encode_book(*compilation.result, std::move(book));
}
#endif
static void publish_build(const fs::path& output, const std::string& data) {
    auto staging = output;
    staging +=
        ".tmp-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    if (!fs::create_directory(staging)) {
        throw typiset::Error(typiset::ErrorCode::argument,
                             "cannot create temporary output directory");
    }
    const auto file = staging / "book";
    std::error_code ignored;
    try {
        std::ofstream out(file, std::ios::binary);
        out.exceptions(std::ios::failbit | std::ios::badbit);
        out.write(data.data(), static_cast<std::streamsize>(data.size()));
        out.close();
        fs::rename(file, output);
    } catch (...) {
        fs::remove(file, ignored);
        fs::remove(staging, ignored);
        throw;
    }
    fs::remove(staging, ignored);
}

#ifndef TYPISET_READER_ONLY
[[noreturn]] static void watch_build(const std::vector<fs::path>& argv,
                                     const std::vector<fs::path>& inputs) {
    using namespace std::chrono_literals;
    typiset::CompileCache cache;
    auto snapshot = [&] {
        std::vector<std::pair<fs::file_time_type, std::uintmax_t>> state;
        for (const auto& path : inputs) {
            std::error_code error;
            auto time = fs::last_write_time(path, error);
            state.emplace_back(time, fs::file_size(path, error));
        }
        return state;
    };
    auto state = snapshot();
    for (;;) {
        try {
            for (const auto& path : inputs) {
                if (fs::exists(argv[3]) && fs::equivalent(path, argv[3])) {
                    throw typiset::Error(typiset::ErrorCode::argument,
                                         "refusing to overwrite build input");
                }
            }
            const auto start = std::chrono::steady_clock::now();
            std::vector<typiset::Diagnostic> issues;
            auto data = *build_command(static_cast<int>(argv.size()), argv, issues, &cache);
            const auto elapsed = std::chrono::steady_clock::now() - start;
            publish_build(argv[3], data);
            std::cerr << "watch: built " << path_utf8(argv[3])
                      << " reused_paragraphs=" << cache.reused_paragraphs
                      << " reused_formulas=" << cache.reused_formulas
                      << " reused_tree=" << cache.source.reused
                      << " reused_frames=" << cache.book.frames.reused
                      << " reused_measurements=" << cache.book.reused_measurements
                      << " reused_plans=" << cache.book.reused_plans << " compile_ms="
                      << std::chrono::duration<double, std::milli>(elapsed).count() << '\n';
        } catch (const std::exception& error) {
            std::cerr << "watch: " << error.what() << '\n';
        }
        while (snapshot() == state) {
            std::this_thread::sleep_for(10ms);
        }
        do {
            state = snapshot();
            std::this_thread::sleep_for(15ms);
        } while (snapshot() != state);
    }
}
#endif

static typiset::PlannedView resolve_plan(typiset::PublicationReader& reader,
                                         const typiset::ViewPlan& plan,
                                         const typiset::RevisionBindings& bindings = {}) {
    using namespace typiset;
    DocumentCatalog catalog;
    std::set<std::pair<std::string, std::string>> needed;
    auto want = [&](const ContentRef& r) {
        needed.emplace(r.document,
                       r.revision.empty() && bindings.contains(r.document) ? bindings.at(r.document)
                                                                           : r.revision);
    };
    for (const auto& item : plan.items) {
        want(item.selection.ref);
        for (const auto& req : item.required) {
            want(req.ref);
        }
    }
    for (const auto& entry : reader.entries()) {
        if (needed.contains({entry.document, entry.revision})) {
            catalog.add(reader.load(entry));
        }
    }
    auto view = plan.execute(catalog, bindings);
    if (!view.gaps().empty() || view.occurrences().empty()) {
        throw typiset::Error(typiset::ErrorCode::argument,
                             view.gaps().empty()
                                 ? "empty view"
                                 : "missing selection or context for " + view.gaps().front().item);
    }
    return view;
}

namespace {
std::string json_string(std::string_view text) {
    constexpr std::string_view digits = "0123456789abcdef";
    std::string out = "\"";
    for (size_t i = 0; i < text.size();) {
        const auto start = i;
        const auto c = static_cast<unsigned char>(text[i]);
        if (c >= 128) {
            try {
                typiset::next_utf8(text, i);
                out.append(text.substr(start, i - start));
            } catch (const typiset::Error&) {
                out += "\\ufffd";
                i = start + 1;
            }
            continue;
        }
        ++i;
        if (c < 32) {
            out += "\\u00";
            out += digits[c >> 4];
            out += digits[c & 15];
        } else {
            if (c == '"' || c == '\\') {
                out += '\\';
            }
            out += static_cast<char>(c);
        }
    }
    out += '"';
    return out;
}

void report(const typiset::Diagnostic& diagnostic, bool json) {
    if (!json) {
        std::cerr << "typiset: " << typiset::format_diagnostic(diagnostic) << '\n';
        return;
    }
    const auto& loc = diagnostic.location;
    std::cerr << "{\"code\":" << json_string(typiset::error_name(diagnostic.code))
              << ",\"message\":" << json_string(diagnostic.message);
    std::cerr << ",\"severity\":"
              << (diagnostic.severity == typiset::Severity::warning ? "\"warning\"" : "\"error\"");
    if (!diagnostic.suggestion.empty()) {
        std::cerr << ",\"suggestion\":" << json_string(diagnostic.suggestion);
    }
    if (!loc.source.empty()) {
        std::cerr << ",\"source\":" << json_string(loc.source);
    }
    if (loc.line) {
        std::cerr << ",\"line\":" << *loc.line;
    }
    if (loc.column) {
        std::cerr << ",\"column\":" << *loc.column;
    }
    if (loc.byte_offset) {
        std::cerr << ",\"byte_offset\":" << *loc.byte_offset;
    }
    std::cerr << "}";
}

int run_command(int argc, char** args, bool& json, std::vector<typiset::Diagnostic>& diagnostics) {
    // The narrow Windows CRT argv has already lost filenames outside the active
    // ANSI code page. Keep native paths until a UTF-8 source name is needed.
#ifdef _WIN32
    std::unique_ptr<wchar_t*, decltype(&LocalFree)> wide(
        CommandLineToArgvW(GetCommandLineW(), &argc), LocalFree);
    if (!wide) {
        throw typiset::Error(typiset::ErrorCode::argument, "cannot parse Windows command line");
    }
    std::vector<fs::path> argv(wide.get(), wide.get() + argc);
#else
    std::vector<fs::path> argv(args, args + argc);
#endif
    using namespace typiset;
    if (argc > 1 && argv[1] == "--diagnostics=json") {
        json = true;
        argv.erase(argv.begin() + 1);
        --argc;
    }
    std::string data;
    if (argc == 4 && argv[1] == "extract-plan") {
        if (fs::exists(argv[3]) && fs::equivalent(argv[2], argv[3])) {
            throw typiset::Error(typiset::ErrorCode::argument, "refusing to overwrite book");
        }
        BookReader reader(argv[2]);
        const auto root = reader.node(0);
        for (const auto& [key, value] : root.attributes) {
            if (key == "typiset-plan-v1") {
                publish_build(argv[3], ViewPlan::decode(value).encode());
                return 0;
            }
        }
        throw typiset::Error(typiset::ErrorCode::argument, "book contains no saved plan");
    }
    if (argc == 4 && argv[1] == "library") {
        if (fs::exists(argv[3]) && fs::equivalent(argv[2], argv[3])) {
            throw typiset::Error(typiset::ErrorCode::argument, "refusing to overwrite library");
        }
        PublicationReader reader(argv[2]);
        publish_build(argv[3], library_html(reader));
        return 0;
    }
    if (argc >= 5 && (argv[1] == "pin" || argv[1] == "publish")) {
        const bool pin = argv[1] == "pin";
        const int start = pin ? 5 : 7;
        if (argc < start || (argc - start) % 2) {
            throw typiset::Error(typiset::ErrorCode::argument, "expected document/revision pairs");
        }
        if (fs::exists(argv[4]) &&
            (fs::equivalent(argv[4], argv[2]) || fs::equivalent(argv[4], argv[3]))) {
            throw typiset::Error(typiset::ErrorCode::argument, "refusing to overwrite source");
        }
        auto plan = ViewPlan::decode(read(argv[3]));
        RevisionBindings bindings;
        for (int i = start; i < argc; i += 2) {
            if (!bindings.emplace(path_utf8(argv[i]), path_utf8(argv[i + 1])).second) {
                throw typiset::Error(typiset::ErrorCode::argument, "duplicate revision binding");
            }
        }
        PublicationReader reader(argv[2]);
        auto view = resolve_plan(reader, plan, bindings);
        publish_build(argv[4],
                      pin ? ViewPlan{view.items()}.encode()
                          : view.publish(path_utf8(argv[5]), path_utf8(argv[6]), &reader));
        return 0;
    }
    if ((argc == 7 || argc == 9 || argc == 11) && (argv[1] == "read" || argv[1] == "read-plan") &&
        argv[5] == "--target") {
        ReadingMode mode;
        if (argv[3] == "topic") {
            mode = ReadingMode::topic;
        } else if (argv[3] == "compare") {
            mode = ReadingMode::compare;
        } else if (argv[3] == "evidence") {
            mode = ReadingMode::evidence;
        } else {
            throw typiset::Error(typiset::ErrorCode::argument,
                                 "expected topic, compare or evidence");
        }
        const auto target = dimensions(argv[6]);
        PublicationReader reader(argv[2]);
        const bool planned = argv[1] == "read-plan";
        const QueryView view =
            planned ? QueryView(resolve_plan(reader, ViewPlan::decode(read(argv[4]))))
                    : QueryView(reader, path_utf8(argv[4]));
        if (view.passages().empty()) {
            throw typiset::Error(typiset::ErrorCode::argument, "no matching passages");
        }
        if (argc == 11 && (argv[7] != "--html" || argv[9] != "--trace")) {
            throw typiset::Error(typiset::ErrorCode::argument,
                                 "expected --html OUTPUT --trace LEVEL");
        }
        if (argc >= 9 && (argv[7] == "--pdf" || argv[7] == "--html")) {
            if (fs::exists(argv[8]) && (fs::equivalent(argv[2], argv[8]) ||
                                        (planned && fs::equivalent(argv[4], argv[8])))) {
                throw typiset::Error(typiset::ErrorCode::argument, "refusing to overwrite input");
            }
            std::string bytes;
            if (argv[7] == "--html") {
                const auto limit = argc == 11 ? path_utf8(argv[10]) : "line";
                bytes = reading_html(view, mode, target.width, reader, argv[2], limit);
            } else {
                bytes = checked_pdf(paginate(view, mode, target).layout, json, diagnostics);
            }
            write_output(argv[8], bytes);
        } else {
            if (argc == 9 && argv[7] != "--top") {
                throw typiset::Error(typiset::ErrorCode::argument,
                                     "expected --pdf, --html or --top");
            }
            const int top = argc == 9 ? number(path_utf8(argv[8])) : 0;
            if (top < 0 || target.height < 1 || target.height > 20000 ||
                top > std::numeric_limits<int>::max() - target.height) {
                throw typiset::Error(typiset::ErrorCode::argument, "invalid viewport");
            }
            auto flow = continuous(view, mode, {target.width});
            for (size_t i = 0; i < flow.lines.size(); ++i) {
                const auto& origin = flow.origins[i];
                if (origin.top >= top + target.height) {
                    break;
                }
                if (origin.bottom <= top) {
                    continue;
                }
                const auto& line = flow.lines[i];
                if (i && origin.top == flow.origins[i - 1].top) {
                    std::cout << "    |    ";
                }
                std::cout << line.text;
                if (i + 1 == flow.lines.size() || flow.origins[i + 1].top != origin.top) {
                    std::cout << '\n';
                }
            }
        }
        return 0;
    }
    if (argc == 3 && argv[1] == "shelves") {
        PublicationReader reader(argv[2]);
        unsigned id = 0;
        for (const auto& shelf : reader.shelves()) {
            std::cout << id++;
            for (auto child : shelf.children) {
                std::cout << "\tshelf " << child;
            }
            for (auto entry : shelf.documents) {
                const auto& e = reader.entries()[entry];
                std::cout << "\tbook " << e.document << ' ' << e.revision;
            }
            std::cout << '\n';
        }
        return std::cout ? 0 : 1;
    }
    if (argc >= 4 && argv[1] == "search") {
        std::vector<unsigned> scope;
        for (int i = 4; i < argc; i += 2) {
            if (argv[i] != "--shelf" || i + 1 >= argc) {
                throw typiset::Error(typiset::ErrorCode::argument, "expected --shelf INDEX");
            }
            const auto value = path_utf8(argv[i + 1]);
            unsigned id;
            const auto end = value.data() + value.size();
            const auto [ptr, ec] = std::from_chars(value.data(), end, id);
            if (ec != std::errc{} || ptr != end) {
                throw typiset::Error(typiset::ErrorCode::argument, "invalid shelf index");
            }
            scope.push_back(id);
        }
        PublicationReader reader(argv[2]);
        reader.visit_hits(
            path_utf8(argv[3]),
            [](const SearchHit& hit) {
                std::cout << hit.ref.document << '\t' << hit.ref.revision << '\t' << hit.ref.node
                          << '\t' << hit.begin << '\t' << hit.end << '\n';
                return bool(std::cout);
            },
            scope);
        if (!std::cout) {
            throw typiset::Error(typiset::ErrorCode::argument, "search output failed");
        }
        return 0;
    }
    if (argc >= 4 && argv[1] == "merge") {
        const auto& output = argv[2];
        for (int i = 3; i < argc; ++i) {
            if (fs::exists(output) && fs::equivalent(output, argv[i])) {
                throw typiset::Error(typiset::ErrorCode::io, "refusing to overwrite input");
            }
        }
        auto bytes = merge_publications(std::span(argv).subspan(3)).bytes;
        write_output(output, bytes);
        return 0;
    }
    if (argc >= 7 && argv[1] == "preview" && argv[3] == "--viewport" && argv[5] == "--top") {
        return preview_command(argc, argv);
    }
    if (argc == 3 && argv[1] == "indexes") {
        BookReader book(argv[2]);
        for (auto index : book.indexes()) {
            std::cout << index.target.width << "x" << index.target.height << " " << index.pages
                      << "\n";
        }
        return 0;
    }
#ifndef TYPISET_READER_ONLY
    if (argc == 3 && argv[1] == "init" && argv[2] == "--help") {
        std::cout << "Usage: typiset init TEMPLATE NEW_DIRECTORY\n"
                     "       typiset init --list\n\n"
                  << list_paper_templates()
                  << "\nTry: typiset init article my-article\n"
                     "     typiset preview my-article\n";
        return 0;
    }
    if (argc == 3 && argv[1] == "init" && argv[2] == "--list") {
        std::cout << list_paper_templates();
        return 0;
    }
    if (argc == 4 && argv[1] == "init") {
        init_paper(path_utf8(argv[2]), argv[3]);
        std::cout << "In the new project directory, run:\n"
                     "typiset preview .\n"
                     "typiset build paper.md paper.typs --style paper.scss\n"
                     "typiset export paper.typs paper.pdf --target 595x842 --format pdf\n";
        return 0;
    }
    const bool live = argc >= 3 && argv[1] == "preview";
    Target target{595, 842};
    int port = 0;
    fs::path project_style;
    if (live) {
        if (fs::is_directory(argv[2])) {
            const auto project = argv[2];
            argv[2] = project / "paper.md";
            if (!fs::is_regular_file(argv[2])) {
                throw Error(ErrorCode::argument, "expected paper.md in preview directory");
            }
            project_style = project / "paper.scss";
        }
        // Share the build option parser. Live output stays in memory.
        argv.insert(argv.begin() + 3, fs::path{});
        ++argc;
    }
    if (live || (argc >= 4 && argv[1] == "build")) {
        std::vector<fs::path> inputs{argv[2]};
        bool watch = false;
        for (int i = 4; i < argc;) {
            const auto flag = path_utf8(argv[i]);
            if (!live && flag == "--watch") {
                if (watch) {
                    throw typiset::Error(typiset::ErrorCode::argument, "repeated --watch");
                }
                watch = true;
                argv.erase(argv.begin() + i);
                --argc;
                continue;
            }
            if (i + 1 == argc) {
                throw typiset::Error(typiset::ErrorCode::argument, "missing option value");
            }
            if (live && (flag == "--port" || flag == "--target")) {
                if (flag == "--port") {
                    port = number(path_utf8(argv[i + 1]));
                    if (port < 0 || port > 65535) {
                        throw Error(ErrorCode::argument, "invalid preview port");
                    }
                } else {
                    target = dimensions(argv[i + 1]);
                    if (target.width <= 0 || target.height <= 0) {
                        throw Error(ErrorCode::argument, "invalid preview dimensions");
                    }
                }
                argv.erase(argv.begin() + i, argv.begin() + i + 2);
                argc -= 2;
                continue;
            }
            if (flag == "--style" || flag == "--script" || flag == "--package" || flag == "--bib" ||
                flag == "--font" || flag == "--font-bold" || flag == "--font-italic" ||
                flag == "--font-bold-italic") {
                if (flag == "--style") {
                    project_style.clear();
                }
                inputs.push_back(argv[i + 1]);
            } else if (flag != "--trace" && flag != "--index" && flag != "--line-numbers" &&
                       flag != "--document-id" && flag != "--revision") {
                throw typiset::Error(typiset::ErrorCode::argument, "unknown build flag: " + flag);
            }
            i += 2;
        }
        if (live) {
            if (!project_style.empty()) {
                argv.emplace_back("--style");
                argv.push_back(project_style);
                inputs.push_back(project_style);
                argc += 2;
            }
            CompileCache cache;
            serve_preview(inputs, port, executable_directory(argv[0]), [&] {
                Layout layout;
                layout.target = target;
                build_command(argc, argv, diagnostics, &cache, &layout);
                return layout;
            });
            return 0;
        }
        if (watch) {
            watch_build(argv, inputs);
        }
        auto bytes = build_command(argc, argv, diagnostics);
        if (!bytes) {
            return 1;
        }
        data = std::move(*bytes);
    } else
#endif
        if (argc == 4 && argv[1] == "upgrade") {
        std::ifstream input(argv[2], std::ios::binary);
        char header[12];
        if (!input.read(header, 12) || !is_book({header, 12}) || header[4] != 15) {
            throw typiset::Error(typiset::ErrorCode::argument, "upgrade requires a v15 book");
        }
        BookReader reader(argv[2]);
        std::vector<Target> targets;
        for (const auto& index : reader.indexes()) {
            targets.push_back(index.target);
        }
        data = encode_book(reader.ir(), reader.document(), {.targets = std::move(targets)});
    } else if ((argc == 8 || (argc == 10 && argv[8] == "--page")) && argv[1] == "export" &&
               argv[4] == "--target" && argv[6] == "--format" && argv[7] == "pdf") {
        const auto target = dimensions(argv[5]);
        if (argc == 10) {
            int page = number(path_utf8(argv[9]));
            if (page < 1) {
                throw typiset::Error(typiset::ErrorCode::argument, "page numbers start at 1");
            }
            BookReader book(argv[2]);
            data = single_page(book.shared_page(target, static_cast<unsigned>(page)));
            if (!json) {
                auto io = book.stats();
                std::cerr << "chunks=" << io.chunks << " bytes_read=" << io.bytes_read
                          << " bytes_expanded=" << io.bytes_expanded << "\n";
            }
        } else {
            data = checked_pdf(paginate(open_view(argv[2]), target), json, diagnostics);
        }
    } else {
        if (json) {
            diagnostics.push_back({ErrorCode::argument, "invalid command or arguments", {}});
            return 2;
        }
        std::cerr << "Use --diagnostics=json before the command for structured errors.\n";
#ifndef TYPISET_READER_ONLY
        std::cerr
            << "typiset preview INPUT.md|PROJECT_DIR [--style FILE.scss] [--target WIDTHxHEIGHT] "
               "[--port PORT]\n"
            << "typiset init --list\n"
            << "typiset init TEMPLATE NEW_DIRECTORY\n"
            << "typiset build INPUT.md OUTPUT.typs [--watch] [--document-id ID] [--revision REV] "
               "[--font face.ttf] "
               "[--font-bold bold.ttf] [--font-italic italic.ttf] [--font-bold-italic "
               "bolditalic.ttf] "
               "[--package parser.mjs] "
               "[--bib references.bib] "
               "[--trace source] [--script build.js] [--line-numbers page|continuous|none] "
               "[--style FILE.scss|FILE.sass] [--index WIDTHxHEIGHT]...\n";
#endif
        std::cerr << "typiset extract-plan BOOK OUT\n"
                  << "typiset read-plan LIB topic|compare|evidence PLAN --target SIZE [--html FILE "
                     "| --pdf FILE]\n"
                  << "typiset library INPUT OUTPUT.html\ntypiset pin LIB PLAN OUT [DOC "
                     "REV]...\ntypiset publish LIB PLAN OUT ID REV [DOC REV]...\n"
                  << "typiset read INPUT.typs topic|compare|evidence TEXT --target WIDTHxHEIGHT "
                     "[--top Y | --pdf OUTPUT.pdf | --html OUTPUT.html [--trace "
                     "revision|section|block|line|source]]\n"
                     "typiset shelves INPUT.typs\ntypiset search INPUT.typs TEXT [--shelf "
                     "INDEX]...\ntypiset merge OUTPUT.typs INPUT.typs "
                     "...\ntypiset upgrade OLD.typs NEW.typs\n"
                     "typiset preview INPUT.typs --viewport WIDTHxHEIGHT --top Y "
                     "[[--source INPUT.typs ...] --blocks [S:]N ...]\n"
                     "typiset export INPUT.typs OUTPUT.pdf --target WIDTHxHEIGHT "
                     "--format pdf [--page N]\ntypiset indexes INPUT.typs\n";
        return 2;
    }
    if (fs::exists(argv[3]) && fs::equivalent(argv[2], argv[3])) {
        throw typiset::Error(typiset::ErrorCode::io, "refusing to overwrite input");
    }
    write_output(argv[3], data);
    return 0;
}
} // namespace

int main(int argc, char** args) {
    bool json = false;
    int status = 1;
    std::vector<typiset::Diagnostic> diagnostics;
    try {
        status = run_command(argc, args, json, diagnostics);
    } catch (const typiset::Error& error) {
        diagnostics.push_back(error.diagnostic());
    } catch (const fs::filesystem_error& error) {
        diagnostics.push_back({typiset::ErrorCode::io, error.what(), {}});
    } catch (const std::bad_alloc&) {
        std::cerr << (json ? R"({"code":"limit","severity":"error","message":"out of memory"})"
                           : "typiset: [limit] out of memory")
                  << '\n';
        return 1;
    } catch (const std::exception& error) {
        diagnostics.push_back({typiset::ErrorCode::internal, error.what(), {}});
    }
    const bool array = json && diagnostics.size() > 1;
    if (array) {
        std::cerr << '[';
    }
    for (size_t i = 0; i < diagnostics.size(); ++i) {
        if (array && i) {
            std::cerr << ',';
        }
        report(diagnostics[i], json);
    }
    if (array) {
        std::cerr << ']';
    }
    if (json && !diagnostics.empty()) {
        std::cerr << '\n';
    }
    return status;
}
