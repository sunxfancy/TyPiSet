#include "../src/line_break.hpp"
#include <typiset/typiset.hpp>
#include <zeroerr/assert.h>
#include <zeroerr/unittest.h>

TEST_CASE("balance: retain line count and redistribute a short tail") {
    auto doc = typiset::compile("aaaaa aaaaa aaaaa aaaaa aaaaa aaaaa");
    auto& css = doc.blocks.front().appearance;
    css.size = 12;
    const auto greedy = typiset::layout(doc, {144, 300});
    css.balance = true;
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
    auto doc =
        decode(encode(compile("@article\n# Paper\n## Heading\nA short paragraph.", "", sheet)));
    CHECK(doc.blocks.back().appearance.balance == 2);
    CHECK(layout(doc, {612, 792}).pages.size() == 1);
}
