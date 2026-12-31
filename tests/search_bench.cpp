// Run from the source root. Query times exclude opening the file and printing hits.
#include <typiset/publication.hpp>
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>

namespace fs = std::filesystem;
using namespace typiset;
using Timer = std::chrono::steady_clock;

double elapsed(Timer::time_point start) {
    return std::chrono::duration<double, std::milli>(Timer::now() - start).count();
}

struct Scratch {
    fs::path path = fs::temp_directory_path() /
                    ("typiset-search-" + std::to_string(Timer::now().time_since_epoch().count()));

    Scratch() {
        if (!fs::create_directory(path)) {
            throw std::runtime_error("cannot create temporary directory");
        }
    }

    ~Scratch() {
        std::error_code ec;
        fs::remove_all(path, ec);
    }
};

void save(const fs::path& path, const std::string& bytes) {
    std::ofstream out(path, std::ios::binary);
    out.exceptions(std::ios::badbit | std::ios::failbit);
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    out.close();
}

void measure(PublicationReader& reader,
             std::string_view term,
             size_t limit,
             std::span<const unsigned> scope = {}) {
    std::vector<double> times;
    size_t count = 0;
    double first = 0;
    uint64_t first_bytes = 0;
    uint64_t first_expanded = 0;
    BookIO before;
    BookIO after;
    for (int trial = 0; trial < 12; ++trial) {
        before = reader.stats();
        auto start = Timer::now();
        size_t hits = 0;
        reader.visit_hits(term, [&](const SearchHit&) { return ++hits != limit; }, scope);
        const double ms = elapsed(start);
        after = reader.stats();
        if (!trial) {
            first = ms;
            first_bytes = after.bytes_read - before.bytes_read;
            first_expanded = after.bytes_expanded - before.bytes_expanded;
        } else {
            if (hits != count) {
                throw std::runtime_error("unstable hit count");
            }
            times.push_back(ms);
        }
        count = hits;
    }
    std::sort(times.begin(), times.end());
    std::cout << term << " scope=" << (scope.empty() ? "all" : "first16") << " limit=" << limit
              << " hits=" << count << " first_ms=" << first << " first_bytes=" << first_bytes
              << " first_expanded=" << first_expanded << " median_ms=" << times[5]
              << " chunks=" << after.chunks - before.chunks
              << " bytes=" << after.bytes_read - before.bytes_read << std::endl;
}

int main(int argc, char** argv) {
    const bool large = argc == 2 && std::string_view(argv[1]) == "--large";
    if (argc > 1 && !large) {
        if (argc < 3) {
            throw std::runtime_error("usage: typiset_search_bench FILE TERM [TERM ...]");
        }
        const auto start = Timer::now();
        PublicationReader reader(argv[1]);
        const auto open = elapsed(start);
        std::cout << "books=" << reader.entries().size() << " open_ms=" << open << '\n';
        for (int i = 2; i < argc; ++i) {
            measure(reader, argv[i], 20);
            measure(reader, argv[i], 0);
        }
        return 0;
    }
    Scratch scratch;
    std::ifstream input("docs/ARCHITECTURE.md");
    std::vector<std::string> lines;
    for (std::string line; std::getline(input, line);) {
        for (char& c : line) {
            if (static_cast<unsigned char>(c) >= 128 || c < ' ') {
                c = ' ';
            }
        }
        if (line.size() >= 64) {
            lines.push_back(line);
        }
    }
    if (lines.empty()) {
        throw std::runtime_error("run from the TyPiSet source root");
    }
    std::mt19937 rng(42);
    std::vector<fs::path> parts;
    for (unsigned n = 16; n <= (large ? 10000u : 1024u); n += 16) {
        std::vector<DocumentSnapshot> books;
        for (unsigned i = n - 16; i < n; ++i) {
            Document doc;
            std::vector<std::string> keys;
            for (unsigned j = 0; j < (large ? 4u : 16u); ++j) {
                std::string text = "catalog" + std::to_string(10000 + i) + " ";
                while (text.size() < 4096) {
                    text += lines[rng() % lines.size()] + " ";
                }
                text.resize(4096);
                doc.blocks.push_back({0, std::move(text)});
                keys.push_back(std::to_string(j));
            }
            books.emplace_back(std::move(doc), std::to_string(i), "1", std::move(keys));
        }
        parts.push_back(scratch.path / std::to_string(n));
        save(parts.back(), encode_publication(books));
        if (large ? n != 10000 : (n != 16 && n != 128 && n != 1024)) {
            continue;
        }
        auto file = scratch.path / "library";

        const auto merge_start = Timer::now();
        auto [library, io] = merge_publications(parts);
        const auto merge_ms = elapsed(merge_start);
        save(file, library);
        auto start = Timer::now();
        PublicationReader reader(file);
        auto open = elapsed(start);
        std::cout << "books=" << n << " file_bytes=" << fs::file_size(file)
                  << " merge_ms=" << merge_ms << " merge_chunks=" << io.chunks
                  << " open_ms=" << open << std::endl;
        std::mt19937 picks(42);
        std::vector<double> access;
        auto before_random = reader.stats();
        for (int trial = 0; trial < 512; ++trial) {
            auto i = picks() % n;
            ContentRef key{std::to_string(i), "1", std::to_string(picks() % (large ? 4 : 16))};
            auto t = Timer::now();
            auto block = reader.block(key);
            access.push_back(elapsed(t));
            if (!block.text.starts_with("catalog" + std::to_string(10000 + i) + " ")) {
                throw std::runtime_error("random read returned wrong revision");
            }
        }
        std::sort(access.begin(), access.end());
        std::cout << "random_blocks=512 p50_ms=" << access[255] << " p95_ms=" << access[486]
                  << " logical_bytes=" << reader.stats().bytes_read - before_random.bytes_read
                  << std::endl;
        const unsigned first[] = {0};
        if (large) {
            PublicationReader scoped(file);
            auto before = scoped.stats();
            measure(scoped, "catalog10015", 0, first);
            std::cout << "scoped_expanded=" << scoped.stats().bytes_expanded - before.bytes_expanded
                      << std::endl;
            measure(reader, "catalog19999", 0);
            if (reader.entries().size() != n || reader.search("catalog19999").size() != 4) {
                throw std::runtime_error("missing last revision");
            }
        }
        measure(reader, "zzqxjk", 0);
        measure(reader, "catalog10015", 0);
        measure(reader, "catalog11023", 0);
        measure(reader, "the the the", 0);
        measure(reader, "the the the", 0, first);
        measure(reader, "the", 20);
        if (!large) {
            measure(reader, "the", 0);
        }
    }
}
