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
