#include <typiset/typiset.hpp>
#include <zeroerr/assert.h>
#include <zeroerr/unittest.h>

TEST_CASE("layout: shared paragraph spacing collapses positive margins") {
    auto doc = typiset::compile("One\n\nTwo\n\nThree");
    doc.blocks.at(0).appearance.lineHeight = 23;
    doc.blocks.at(0).appearance.marginBottom = 11;
    doc.blocks.at(1).appearance.marginTop = 7;
    doc.blocks.at(1).appearance.lineHeight = 17;
    doc.blocks.at(2).appearance.marginTop = 0;
    const auto result = typiset::layout(doc, {300, 500});
    const auto& page = result.pages.at(0);
    CHECK(page.at(1).y - page.at(0).y == 34);
    CHECK(page.at(2).y - page.at(1).y == 17);
}

TEST_CASE("layout: no trailing or initial margin overflows a page") {
    auto doc = typiset::compile("One\n\nTwo");
    for (auto& block : doc.blocks) {
        block.appearance.marginTop = 200;
        block.appearance.marginBottom = 200;
    }
    const auto result = typiset::layout(doc, {240, 140});
    CHECK(result.pages.size() == 2);
    CHECK(result.pages.at(0).at(0).text == "One");
    CHECK(result.pages.at(1).at(0).text == "Two");
    CHECK(result.pages.at(0).at(0).y == result.pages.at(1).at(0).y);
}

TEST_CASE("pagination: target-specific widows and orphans move actual paragraph lines") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{120, 120}, 20, 1, 10});
    sheet.pages.push_back({{121, 120}, 20, 1, 10});
    sheet.css = R"(document {widows:3;orphans:3;}
                 p {font-size:10pt;line-height:16pt;margin-top:0;}
                 @media(max-width:120pt){p{widows:1;orphans:1;}})";
    // Each 12-digit word occupies 60pt of an 80pt column. Five lines fit.
    const std::string word = "123456789012";
    auto lines = [&](int count) {
        std::string text = word;
        for (int i = 1; i < count; ++i) {
            text += " " + word;
        }
        return text;
    };
    for (int first : {0, 3}) {
        auto source = (first ? lines(first) + "\n\n" : "") + lines(6);
        auto doc = decode(encode(compile(source, "", sheet)));
        auto narrow = layout(doc, {120, 120});
        auto wide = layout(doc, {121, 120});
        auto count = [&](const auto& page) {
            int n = 0;
            for (const auto& line : page) {
                if (line.text == word) {
                    ++n;
                }
            }
            return n;
        };
        CHECK(count(narrow.pages.front()) == 5);
        CHECK(count(wide.pages.front()) == 3);
        CHECK(count(wide.pages.back()) == 3);
        CHECK(wide.pages.size() == size_t(first ? 3 : 2));
    }
}

TEST_CASE("pagination: impossible keeps progress and invalid line counts fail") {
    using namespace typiset;
    Stylesheet sheet;
    for (auto value : {"0", "-1", "1.5", "256", "3pt"}) {
        sheet.css = std::string("p{orphans:") + value + ";}";
        bool rejected = false;
        try {
            compile_ir("One", "", sheet);
        } catch (const std::runtime_error&) {
            rejected = true;
        }
        CHECK(rejected);
    }
    sheet.pages.push_back({{120, 120}, 20, 1, 10});
    sheet.css = "p{widows:255;orphans:255;line-height:16pt;}";
    auto doc = compile(
        "123456789012 123456789012 123456789012 123456789012 123456789012 123456789012", "", sheet);
    auto result = layout(doc, {120, 120});
    CHECK(result.pages.size() == 2);
    CHECK(result.pages[0].size() == 6);
    CHECK(result.pages[1].size() == 2);
}
