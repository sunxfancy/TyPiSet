#include <typiset/typiset.hpp>
#include <zeroerr/assert.h>
#include <zeroerr/unittest.h>

TEST_CASE("conference: title policy, column abstract and centered Roman section") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{612, 792}, 45, 2, 10});
    sheet.css = R"(h1{column-gap:18pt;typiset-folio:none;text-wrap:balance;}
    abstract, keywords {column-span:none;}
    h2{text-align:center;typiset-numbering:upper-roman;}
    @media (max-width:360pt){ h1{typiset-folio:auto;} })";
    auto doc = decode(encode(
        compile("@article\n# Paper\n@abstract A longer abstract for a narrow column with enough "
                "words to require a line break in this paper.\n@keywords test\n## Heading\nBody",
                "",
                sheet)));
    CHECK(doc.blocks.front().appearance.balance == 1);
    CHECK(doc.blocks.front().appearance.columnGap == 18);
    auto page = layout(doc, {612, 792}).pages.front();
    CHECK(page.back().text != "1");
    CHECK(page.at(1).text.size() < doc.blocks.at(1).text.size());
    bool centered = false;
    for (const auto& line : page) {
        if (line.text.starts_with("I.")) {
            centered = line.x > 45 && line.x != 315;
        }
    }
    CHECK(centered);
    CHECK(layout(doc, {320, 600}).pages.front().back().text == "1");
}
