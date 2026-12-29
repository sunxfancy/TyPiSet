#include <typiset/typiset.hpp>
#include <zeroerr/assert.h>
#include <zeroerr/unittest.h>

TEST_CASE("weighted tracks freeze at their minimum and yield space to fixed columns") {
    using namespace typiset;
    const auto doc =
        decode(encode(compile("@import tables\n@table\n  widths: 40,*,100*\n  A|B|C\n  1|2|3")));
    // Compare with a hand-sized 2em middle track. Numeric cells align at the right edge.
    const auto manual = compile("@import tables\n@table\n  widths: 40,22,*\n  A|B|C\n  1|2|3");
    for (Target t : {Target{280, 540}, Target{612, 792}}) {
        CHECK(pdf(layout(doc, t)) == pdf(layout(manual, t)));
    }
}

TEST_CASE("automatic column minima survive archives and yield to fixed tracks") {
    using namespace typiset;
    auto doc = compile("@import tables\n@table\n  widths: 40,auto,6*\n  A|Measurement|C\n  "
                       "X|123456.7|1\n  Y|1.234567|2");
    const auto bytes = encode(doc);
    auto restored = decode(bytes);
    CHECK(encode(restored) == bytes);
    for (Target t : {Target{180, 540}, Target{280, 540}, Target{612, 792}}) {
        auto rendered = layout(restored, t);
        CHECK(pdf(rendered) == pdf(layout(doc, t)));
        for (auto& page : rendered.pages) {
            for (auto& line : page) {
                if (line.text == "1.234567" || line.text == "123456.7") {
                    CHECK(line.x >= 40);
                }
            }
        }
    }
}
