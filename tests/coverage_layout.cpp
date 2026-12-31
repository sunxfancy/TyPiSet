#include <algorithm>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <typiset/typiset.hpp>

namespace {
int failures = 0;

void expect(bool ok, const std::string& message) {
    if (!ok) {
        std::cerr << "FAIL " << message << '\n';
        ++failures;
    }
}

bool rejects(auto&& fn) {
    try {
        fn();
    } catch (const std::exception&) {
        return true;
    }
    return false;
}
} // namespace

int main() {
    using namespace typiset;
    const std::filesystem::path root = TYPISET_EXAMPLES;

    auto listings = compile(R"(@import listings
@article
# Listings
:::code #sample [language=cpp style=ruled emph=add] Add
int add(int a, int b) { return a + b; }
:::
@inline add
@lstindex
)",
                            "",
                            {},
                            root);
    expect(listings.blocks.size() > 3, "listing features compile");
    expect(rejects([] { compile("@import listings\n:::code [language=nope] Bad\nx\n:::\n"); }),
           "unknown language rejected");
    expect(rejects([] { compile("@import listings\n@input ../secret.txt\n"); }),
           "listing path escape rejected");

    auto figures = compile(R"(@import figures
@article
# Figures
@figure #draft [draft] Draft
  profile.png | width=40%
@figure #turn [angle=20] Turned
  profile.png | width=40%
@figure #mark Vector
  mark.svg | width=30% | alt=Mark
@panels #pair [format=A] Pair
  profile.png | #left
  profile.png | #right Right
@listoffigures
)",
                           "",
                           {},
                           root);
    expect(figures.blocks.at(1).image.width > 0, "draft figure decoded");
    expect(figures.blocks.at(2).image.width != figures.blocks.at(1).image.height ||
               figures.blocks.at(2).image.height > 0,
           "rotated figure decoded");
    expect(rejects([&] {
               compile("@import figures\n@figure\n  profile.png | scale=2\n", "", {}, root);
           }),
           "invalid scale rejected");
    for (auto target : {Target{595, 842}, Target{280, 540}}) {
        auto pages = layout(figures, target);
        expect(!pages.pages.empty(), "figures layout");
    }

    auto tables = compile(R"(@import tables
@article
# Tables
@table #runs Runs
  width: 90%
  columns: lcr
  firsthead: Run | Base | New
  head: Run | Control | Candidate
  lastfoot: end | |
  note n1: Sample.
  Run | Base | New
  A[^n1] | 12 | 9
  --- 2-3
  \color{#1f4e79}Shared | 8 | 7
  ^b | 8 | 6
@listoftables
)");
    expect(std::ranges::any_of(tables.blocks,
                               [](const Block& b) { return b.role == Role::tableHead; }),
           "table head");
    expect(rejects([] { compile("@import tables\n@table\n  width: 0%\n  A|B\n  1|2\n"); }),
           "invalid table width rejected");
    auto pages = layout(tables, {280, 540});
    expect(!pages.pages.empty(), "table layout");
    bool note = false;
    bool span = false;
    for (const auto& page : pages.pages) {
        for (const auto& line : page) {
            note |= line.text.find("Sample") != std::string::npos;
            span |= line.text == "Shared";
        }
    }
    expect(note && span, "table note and coloured span survive layout");

    if (failures) {
        std::cerr << failures << " checks failed\n";
        return 1;
    }
    std::cout << "coverage_layout checks passed\n";
    return 0;
}
