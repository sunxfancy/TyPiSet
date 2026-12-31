#include <typiset/article_session.hpp>
#include <algorithm>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <vector>
#if defined(__linux__) || defined(__APPLE__)
#include <sys/resource.h>
#endif

namespace {
using namespace typiset;
using Clock = std::chrono::steady_clock;

template <class Operation> auto timed(std::vector<double>& samples, Operation operation) {
    const auto start = Clock::now();
    auto result = operation();
    samples.push_back(std::chrono::duration<double, std::milli>(Clock::now() - start).count());
    return result;
}

double median(std::vector<double> samples) {
    std::sort(samples.begin(), samples.end());
    return samples.at(samples.size() / 2);
}

std::string manuscript(int count) {
    std::string text = "@article\n# Flow benchmark\n\n";
    for (int i = 0; i < count; ++i) {
        if (i % 20 == 0) {
            text += "## Section " + std::to_string(i / 20 + 1) + "\n\n";
        }
        text += "Paragraph " + std::to_string(i + 1) +
                " compares the change in line length across narrow and wide columns. "
                "A second sentence provides enough words to cross several line boundaries.\n\n";
    }
    return text;
}
} // namespace

int main(int argc, char** argv) try {
    const int count = argc > 1 ? std::stoi(argv[1]) : 200;
    const int rounds = argc > 2 ? std::stoi(argv[2]) : 5;
    if (count < 1 || count > 10000 || rounds < 1 || rounds > 101 || rounds % 2 == 0 || argc > 3) {
        throw std::invalid_argument(
            "Expected 1..10000 paragraphs and an odd sample count in 1..101");
    }
    const auto source = manuscript(count);
    std::vector<double> compilation;
    std::vector<double> full;
    std::vector<double> incremental;
    std::vector<double> rendering;
    const Target target{360, 540};
    size_t pages = 0;
    size_t hits = 0;
    for (int i = 0; i < rounds; ++i) {
        auto doc = timed(compilation, [&] { return compile(source); });
        ArticleSession session(std::move(doc));
        session.reflow(target);
        const auto& blocks = session.document().blocks;
        size_t index = blocks.size() / 2;
        while (blocks.at(index).level) {
            ++index;
        }
        auto edited = blocks[index];
        edited.text += " This change moves the next line.";
        session.replace_paragraph(index, std::move(edited));
        auto preview = timed(incremental, [&] { return session.reflow(target); });
        auto fresh = timed(full, [&] { return layout(session.document(), target); });
        auto bytes = timed(rendering, [&] { return pdf(fresh); });
        if (bytes != pdf(preview)) {
            throw std::runtime_error("Incremental and fresh PDF bytes differ");
        }
        hits = session.reused_paragraphs();
        pages = fresh.pages.size();
    }
    std::cout << "paragraphs=" << count << " pages=" << pages << " samples=" << rounds
              << " reused=" << hits << " compile_ms=" << median(compilation)
              << " full_ms=" << median(full) << " edit_reflow_ms=" << median(incremental)
              << " pdf_ms=" << median(rendering);
#if defined(__linux__) || defined(__APPLE__)
    rusage usage{};
    if (getrusage(RUSAGE_SELF, &usage) == 0) {
#ifdef __APPLE__
        std::cout << " peak_rss_kib=" << usage.ru_maxrss / 1024;
#else
        std::cout << " peak_rss_kib=" << usage.ru_maxrss;
#endif
    }
#endif
    std::cout << '\n';
} catch (const std::exception& error) {

    std::cerr << error.what() << '\n';
    return 1;
}
