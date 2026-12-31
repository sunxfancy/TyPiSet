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

TEST_CASE("auto tracks reserve natural inline math widths after preceding formulas") {
    using namespace typiset;
    const auto doc = decode(encode(compile(R"(@import tables
@page 280 540 18 1 11
@table
  widths: 6*,auto,auto
  Term | A | B
  $x$ | $\frac{1}{n}\sum_{i=1}^{n}x_i$ | $a^2+b^2=c^2$
  $y$ | $\sqrt{x^2+y^2}$ | $1+2+3+4$
)")));
    auto pages = layout(doc, {280, 540});
    int formulas = 0;
    for (const auto& page : pages.pages) {
        for (const auto& line : page) {
            for (const auto& run : line.runs) {
                // Grid rules use a one-point drawing line.
                if (line.size > 1 && run.scale > 0) {
                    CHECK(run.scale == line.size / 1000.);
                    ++formulas;
                }
            }
        }
    }
    CHECK(formulas == 6);
}

TEST_CASE("natural fit gives multiword labels more room without widening the table") {
    using namespace typiset;
    auto render = [&](const std::string& option) {
        const auto doc = compile("@import tables\n@table\n  width: 90%\n" + option +
                                 "  Name|Count\n  One two three four five six|3");
        const auto target = Target{260, 600};
        const auto rendered = layout(decode(encode(doc)), target);
        CHECK(pdf(rendered) == pdf(layout(doc, target)));
        return rendered.pages.front();
    };
    const auto regular = render("");
    const auto fitted = render("  fit: natural\n");
    CHECK(fitted.size() < regular.size());
    auto count_x = [](const auto& page) {
        for (const auto& line : page) {
            if (line.text == "3") {
                return line.x;
            }
        }
        return -1;
    };
    CHECK(count_x(fitted) > 0);
    CHECK(count_x(fitted) == count_x(regular));
}
