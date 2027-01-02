#include <fstream>
#include <sstream>
#include <set>
#include <map>
#include "../src/hyphen.hpp"
#include "../src/line_break.hpp"
#include <typiset/typiset.hpp>
#include <zeroerr/assert.h>
#include <zeroerr/unittest.h>

TEST_CASE("balance: retain line count and redistribute a short tail") {
    auto doc = typiset::compile("aaaaa aaaaa aaaaa aaaaa aaaaa aaaaa");
    auto& css = doc.blocks.front().appearance;
    css.size = 12;
    const auto greedy = typiset::layout(doc, {144, 300});
    css.paragraph.balance = true;
    const auto balanced = typiset::layout(doc, {144, 300});
    CHECK(greedy.pages.front().front().text == "aaaaa aaaaa aaaaa aaaaa");
    CHECK(greedy.pages.front().size() == balanced.pages.front().size());
    CHECK(balanced.pages.front().at(0).text == "aaaaa aaaaa aaaaa");
    CHECK(balanced.pages.front().at(1).text == "aaaaa aaaaa aaaaa");
}

TEST_CASE("balance: first-line indentation, repeated spaces and bounded fallback") {
    const auto mono = [](size_t) {
        return 1;
    };
    auto ends = typiset::flow::balanced_breaks("ab  cd ef", 4, 6, 1, mono);
    CHECK(ends.size() == 2);
    CHECK(ends.at(0) == 2);
    CHECK(ends.at(1) == 9);
    CHECK(typiset::flow::balanced_breaks("longword", 4, 6, 1, mono).empty());
    CHECK(typiset::flow::balanced_breaks(std::string(65537, 'x'), 4, 6, 1, mono).empty());
}

TEST_CASE("pretty: prefer normal spacing and avoid a lone short final word") {
    const auto mono = [](size_t) {
        return 1;
    };
    auto body = typiset::flow::balanced_breaks("aaa aaa aaa aaa aa", 11, 11, 1, mono, true);
    CHECK(body.at(0) == 11);
    body = typiset::flow::balanced_breaks("aaa aaa aaa aa", 11, 11, 1, mono, true);
    CHECK(body.size() == 2);
    CHECK(body.at(0) == 7);
    CHECK(body.at(1) == 14);
}

TEST_CASE("pretty: conference paragraph wrapping survives archive roundtrip") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{612, 792}, 45, 2, 10});
    sheet.css = "p { text-wrap: pretty; }";
    auto doc = decode(
        encode(compile("@article\n# Paper\n## Heading\nA short paragraph.", {.styles = sheet})));
    CHECK(doc.blocks.back().appearance.paragraph.balance == 2);
    CHECK(layout(doc, {612, 792}).pages.size() == 1);
}

TEST_CASE("alignment: right edge, justified body and natural final line") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{200, 400}, 40, 1, 12});
    sheet.css = "p { text-align: justify; } h1 {text-align:right;}";
    auto doc =
        decode(encode(compile("@article\n# Test\n0000 0000 0000 0000 0000", {.styles = sheet})));
    CHECK(doc.blocks.front().appearance.paragraph.alignment == TextAlign::right);
    CHECK(doc.blocks.back().appearance.paragraph.alignment == TextAlign::justify);
    auto page = layout(doc, {200, 400}).pages.front();
    CHECK(page.front().x > 100);
    CHECK(page.at(1).spacing == 5);
    CHECK(page.at(2).spacing == 0);
    CHECK(page.at(2).text == "0000");
    doc.blocks.back().appearance.paragraph.alignment = TextAlign::right;
    auto right = layout(doc, {200, 400}).pages.front();
    CHECK(right.at(1).spacing == 0);
    CHECK(right.at(2).x == 136);
}

TEST_CASE("line breaks: keep compound and identifier separators in the source") {
    using namespace typiset;
    for (auto divider : {"-", "_", "/"}) {
        const auto left = std::string("1234567890") + divider;
        const auto word = left + "1234567890";
        auto doc = compile("@article\n@page 180 400 30 1 12\n# Paper\n" + word);
        auto page = layout(doc, {180, 400}).pages.front();
        CHECK(page.at(1).text == left);
        CHECK(page.at(1).text + page.at(2).text == word);
    }
    CHECK(!flow::separator_break('/', '/'));
}

TEST_CASE("line breaks: each fragment of a long DOI points to the full identifier") {
    using namespace typiset;
    std::string doi = "10.1093/abcdefghij/abcdefghij/abcdefghij/abcdefghij";
    auto doc = decode(encode(compile(
        "@article\n@page 180 400 30 1 12\n# Paper\nSee [@a].\n@ref a Research. DOI " + doi + ".")));
    auto result = layout(doc, {180, 400});
    std::string linked;
    int count = 0;
    for (const auto& page : result.pages) {
        for (const auto& line : page) {
            for (const auto& area : line.links) {
                if (area.target.starts_with("https://")) {
                    CHECK(area.target == "https://doi.org/" + doi);
                    CHECK(area.right > area.left);
                    auto start = count == 0 ? line.text.find("10.1093") : 0;
                    linked += line.text.substr(start);
                    ++count;
                }
            }
        }
    }
    CHECK(count >= 3);
    CHECK(linked == doi + ".");
}

TEST_CASE("DOI limits: only validated resolver links can exceed the anchor limit") {
    using namespace typiset;
    const std::string source = "@article\n# Paper\nSee [@a].\n@ref a Article. DOI 10.1093/";
    const auto suffix = std::string(512 - std::string_view("https://doi.org/10.1093/").size(), 'a');
    auto doc = decode(encode(compile(source + suffix)));
    CHECK(doc.blocks.back().links.at(0).target.size() == 512);
    CHECK(compile(source + suffix + "a").blocks.back().links.empty());
    CHECK(compile(source + suffix.substr(0, 120) + "?query").blocks.back().links.empty());
}

TEST_CASE("English automatic hyphenation: patterns, exceptions and protected terms") {
    using namespace typiset;
    Block b{};
    b.appearance.paragraph.hyphens = 1;
    b.text = "Associate projects CPU algorithm_identifier https://example.org computation";
    const auto cuts = english::opportunities(b);
    CHECK(cuts.at(2) == 1);
    CHECK(cuts.at(4) == 1);
    CHECK(std::count(cuts.begin(), cuts.begin() + b.text.find("computation"), 1) == 2);
    CHECK(std::count(cuts.begin(), cuts.end(), 1) > 2);
    b.links.push_back({0, int(b.text.size()), "link"});
    auto linked = english::opportunities(b);
    CHECK(std::count(linked.begin(), linked.end(), 1) == 0);
}

TEST_CASE("automatic hyphenation: fit visible dash and keep source intact") {
    using namespace typiset;
    Stylesheet style;
    style.css = "p { hyphens: auto; text-wrap: pretty; } @media (min-width: 300pt) { p { hyphens: "
                "manual; } }";
    style.pages.push_back({{160, 400}, 44, 1, 12});
    const std::string word = "characteristically";
    auto doc = decode(encode(compile("@article\n# Test\n" + word, {.styles = style})));
    CHECK(doc.blocks.back().appearance.resolved({320, 400}).paragraph.hyphens == 0);
    CHECK(doc.blocks.back().appearance.resolved({160, 400}).paragraph.hyphens == 1);
    auto lines = layout(doc, {160, 400}).pages.front();
    CHECK(lines.at(1).text.ends_with("-"));
    CHECK(lines.at(1).text.substr(0, lines.at(1).text.size() - 1) + lines.at(2).text == word);
    CHECK(doc.blocks.back().text == word);
}

TEST_CASE("American patterns overlay all matching substrings") {
    using namespace typiset;
    for (std::string expected :
         {"end-points", "there-fore", "char-ac-ter-ize", "syn-thetic", "char-ac-ter-is-ti-cally"}) {
        Block b{};
        b.appearance.paragraph.hyphens = 1;
        for (char c : expected) {
            if (c != '-') {
                b.text += c;
            }
        }
        auto cuts = english::opportunities(b);
        std::string got;
        for (size_t i = 0; i < b.text.size(); ++i) {
            if (cuts[i]) {
                got += '-';
            }
            got += b.text[i];
        }
        CHECK(got == expected);
    }
}

TEST_CASE("hyphenation: compare trie with exhaustive matches across both paper sources") {
    using namespace typiset;
    std::set<std::string> words;
    for (auto file : {"ieee.md", "acm.md"}) {
        std::ifstream input(std::string(TYPISET_EXAMPLES) + "/" + file);
        CHECK(input.good());
        std::string word;
        for (char c; input.get(c);) {
            if (english::letter(c)) {
                word += char(c < 'a' ? c + 'a' - 'A' : c);
            } else {
                if (word.size() >= 5 && word.size() <= 64) {
                    words.insert(word);
                }
                word.clear();
            }
        }
        if (word.size() >= 5 && word.size() <= 64) {
            words.insert(word);
        }
    }
    CHECK(words.size() > 100);
    std::map<std::string, std::vector<int>> patterns;
    std::istringstream rules(english::patterns);
    for (std::string rule; rules >> rule;) {
        std::string key;
        std::vector<int> scores{0};
        for (char c : rule) {
            if (c >= '0' && c <= '9') {
                scores.back() = c - '0';
            } else {
                key += c;
                scores.push_back(0);
            }
        }
        patterns.emplace(key, scores);
    }
    std::map<std::string, std::string> exceptions;
    std::istringstream special(english::exceptions);
    for (std::string rule; special >> rule;) {
        auto key = rule;
        std::erase(key, '-');
        exceptions[key] = rule;
        words.insert(key);
    }
    for (const auto& word : words) {
        std::string padded = "." + word + ".";
        std::vector<int> scores(padded.size() + 1);
        for (const auto& [key, weights] : patterns) {
            for (size_t pos = padded.find(key); pos != std::string::npos;
                 pos = padded.find(key, pos + 1)) {
                for (size_t k = 0; k < weights.size(); ++k) {
                    scores[pos + k] = std::max(scores[pos + k], weights[k]);
                }
            }
        }
        Block b{};
        b.text = word;
        b.appearance.paragraph.hyphens = 1;
        auto marks = english::opportunities(b);
        std::string actual;
        std::string expected;
        for (size_t i = 0; i < word.size(); ++i) {
            if (marks[i]) {
                actual += '-';
            }
            if (i >= 2 && i + 3 <= word.size() && scores[i + 1] % 2) {
                expected += '-';
            }
            actual += word[i];
            expected += word[i];
        }
        if (exceptions.contains(word)) {
            expected = exceptions.at(word);
        }
        CHECK(actual == expected);
    }
}

TEST_CASE("hanging text indent cascades together with the first line across targets") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = R"(section { text-indent: hanging 2pc; }
                    p {text-wrap:pretty;}
                    @media (max-width: 240pt) {p {text-indent: 7pt;}})";
    auto doc = decode(encode(
        compile("@article\n@page 320 420 24 1 10\n@page 220 420 24 1 10\n# Title\n## Section\n"
                "A long paragraph must wrap across several lines in a narrow column to demonstrate "
                "that each continuation starts at a consistent horizontal position regardless of "
                "the spacing selected by the line breaker.",
                {.styles = sheet})));
    for (int width : {320, 220}) {
        auto page = layout(doc, {width, 420}).pages.front();
        CHECK(page.size() >= 6);
        CHECK(page.at(2).x == (width == 320 ? 24 : 31));
        CHECK(page.at(3).x == (width == 320 ? 48 : 24));
        CHECK(page.at(4).x == page.at(3).x);
    }
}

TEST_CASE("hyphenation uses language independently of letter spacing") {
    using namespace typiset;
    Block block{};
    block.text = "Silbentrennung";
    block.appearance.paragraph.hyphens = 1;
    const auto english_marks = english::opportunities(block);
    block.appearance.rules.push_back({{}, {CssDeclaration::letter_spacing, 5}});
    CHECK(english::opportunities(block) == english_marks);
    block.appearance.rules.clear();
    engine::set_extra(block.appearance, engine::Extra::locale, 5);
    std::vector<unsigned char> expected(block.text.size() + 1);
    engine::german_mark(block.text, expected.data());
    CHECK(expected != english_marks);
    CHECK(english::opportunities(block) == expected);
}

TEST_CASE("display: a wide matrix uses labelled column panels at full scale") {
    using namespace typiset;
    const std::string matrix =
        R"(\begin{pmatrix}1234&2345&3456&4567&5678&6789&7890&8901\\1234&2345&3456&4567&5678&6789&7890&8901\end{pmatrix})";
    auto doc = decode(encode(compile("@page 180 400 20 1 12\n\n$$\n" + matrix + "\n$$")));
    auto result = layout(doc, {180, 400});
    int pieces = 0;
    int sources = 0;
    for (const auto& page : result.pages) {
        for (const auto& line : page) {
            for (const auto& run : line.runs) {
                if (run.scale <= 0) {
                    continue;
                }
                ++pieces;
                CHECK(run.scale * 1000 >= line.size - .01);
                if (!run.math_source.empty()) {
                    CHECK(run.math_source == matrix);
                    ++sources;
                }
            }
        }
    }
    CHECK(pieces > 1);
    CHECK(sources == 1);
}

#ifdef TYPISET_TEST_FONT
TEST_CASE("formula scale stays fixed under paragraph expansion") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = "p {text-align:justify; text-wrap:pretty; typiset-expansion:35;}";
    auto doc = compile("@page 240 400 20 1 12\n\nFor $x$ and $y$ take the following "
                       "values in the equation for the next iteration.",
                       {.styles = sheet, .fonts = {.regular = {TYPISET_TEST_FONT}}});
    int count = 0;
    for (const auto& page : layout(doc, {240, 400}).pages) {
        for (const auto& line : page) {
            for (const auto& run : line.runs) {
                if (!run.math_source.empty()) {
                    CHECK(std::abs(run.scale * 1000 - line.size) < .001);
                    ++count;
                }
            }
        }
    }
    CHECK(count == 2);
}
#endif

TEST_CASE("numeric display tags use the requested margin after archive roundtrip") {
    using namespace typiset;
    const auto doc = decode(encode(compile(R"(@page 240 400 20 1 12

$$x=y \tag{6'}$$

$$x=y \leqno \tag{42}$$

$$a+b+c+d+e+f+g+h+i+j+k+l+m+n+o+p+q+r+s+t=u \tag{35}$$
)")));
    const auto result = layout(doc, {240, 400});
    int found = 0;
    int last_formula = 0;
    for (const auto& line : result.pages.front()) {
        for (const auto& run : line.runs) {
            if (run.scale > 0) {
                last_formula = line.y;
            } else if (run.content == "(42)") {
                CHECK(line.x + run.offset == 20);
                ++found;
            } else if (run.content == "(6')" || run.content == "(35)") {
                CHECK(line.x + run.offset > 185);
                if (run.content == "(35)") {
                    CHECK(line.y > last_formula);
                }
                ++found;
            }
        }
    }
    CHECK(found == 3);
}
