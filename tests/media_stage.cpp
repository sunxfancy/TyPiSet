#include <typiset/typiset.hpp>
#include <zeroerr/assert.h>
#include <zeroerr/unittest.h>

TEST_CASE("media unions intersect nested ranges without losing later declarations") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = R"(p {font-size:12pt;}
    @media (width < 360pt), (min-width: 600pt) {
        @media (height >= 400pt) {p {font-size:10pt;}}
    }
    @media (width: 600pt) {p {font-size:14pt;}})";
    const auto d = decode(encode(compile("Body", {.styles = sheet})));
    auto size = [&](int w, int h) {
        return layout(d, {w, h}).pages.at(0).at(0).size;
    };
    CHECK(size(359, 400) == 10);
    CHECK(size(360, 400) == 12);
    CHECK(size(601, 399) == 12);
    CHECK(size(600, 400) == 14);
    CHECK(size(601, 400) == 10);
}
