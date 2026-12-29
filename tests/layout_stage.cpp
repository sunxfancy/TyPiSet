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
