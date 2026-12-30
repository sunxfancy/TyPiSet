#include <typiset/book.hpp>
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#elif defined(__APPLE__)
#include <sys/resource.h>
#endif

namespace {
size_t peak_kib() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS counters{};
    if (GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof(counters))) {
        return counters.PeakWorkingSetSize / 1024;
    }
#elif defined(__APPLE__)
    rusage usage{};
    if (getrusage(RUSAGE_SELF, &usage) == 0) {
        return usage.ru_maxrss / 1024;
    }
#else
    std::ifstream status("/proc/self/status");
    for (std::string line; std::getline(status, line);) {
        if (line.starts_with("VmHWM:")) {
            return std::stoull(line.substr(6));
        }
    }
#endif
    throw std::runtime_error("process peak memory unavailable");
}

double p95(std::vector<double>& times) {
    std::sort(times.begin(), times.end());
    return times.at(times.size() - 1 - times.size() / 20);
}
} // namespace

int main(int argc, char** argv) try {
    if (argc != 3) {
        throw std::runtime_error("usage: typiset_navigation BOOK CACHE_BYTES");
    }
    typiset::BookReader book(argv[1]);
    const size_t budget = std::stoull(argv[2]);
    book.set_page_cache_bytes(budget);
    const auto indexes = book.indexes();
    if (indexes.empty()) {
        throw std::runtime_error("no indexed pages");
    }
    std::vector<double> forward, back;
    size_t peak_payload = 0;
    using Clock = std::chrono::steady_clock;
    auto visit = [&](typiset::Target target, unsigned page, std::vector<double>& times) {
        const auto start = Clock::now();
        const auto layout = book.shared_page(target, page);
        const auto stop = Clock::now();
        if (layout.target != target || layout.pages.size() != 1) {
            throw std::runtime_error("invalid indexed layout");
        }
        times.push_back(std::chrono::duration<double, std::micro>(stop - start).count());
        const auto stats = book.stats();
        if (stats.cached_pages > 32 || stats.cached_page_bytes > budget) {
            throw std::runtime_error("cache budget exceeded");
        }
        peak_payload = std::max(peak_payload, stats.cached_page_bytes);
    };
    // Interleave profiles in eight-page windows, then retrace the same steps.
    for (unsigned first = 1;; first += 8) {
        const auto before = forward.size();
        for (unsigned i = 0; i < 8; ++i) {
            for (const auto& index : indexes) {
                if (first + i <= index.pages) {
                    visit(index.target, first + i, forward);
                }
            }
        }
        if (before == forward.size()) {
            break;
        }
        for (unsigned i = 8; i-- > 0;) {
            for (auto it = indexes.rbegin(); it != indexes.rend(); ++it) {
                if (first + i <= it->pages) {
                    visit(it->target, first + i, back);
                }
            }
        }
    }
    const auto stats = book.stats();
    if (forward.empty() || forward.size() != back.size() || (!budget && stats.page_hits)) {
        throw std::runtime_error("invalid navigation counters");
    }
    std::cout << "budget=" << budget << " pages=" << forward.size() << " hits=" << stats.page_hits
              << " chunks=" << stats.chunks << " read=" << stats.bytes_read
              << " cache_peak=" << peak_payload << " forward_p95_us=" << p95(forward)
              << " back_p95_us=" << p95(back) << " peak_kib=" << peak_kib() << '\n';
} catch (const std::exception& error) {

    std::cerr << error.what() << '\n';
    return 1;
}
