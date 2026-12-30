#include "bibliography.hpp"
#include "i18n.hpp"
#include "numeric.hpp"
#include "units.hpp"
#include <typiset/typiset.hpp>
#include <zeroerr/assert.h>
#include <zeroerr/unittest.h>

TEST_CASE("native package helpers keep locale, units and bibliography contracts") {
    using namespace typiset;
    CHECK(i18n::heading("en", "Table 1", "Results") == "Table 1. Results");
    CHECK(i18n::heading("zh-CN", "表 1", "结果") == "表 1  结果");
    CHECK(i18n::academic_heading("en", "Theorem 1.1", "Bound", false) == "Theorem 1.1 (Bound).");
    CHECK(i18n::join_list("en", {"A", "B", "C"}) == "A, B, and C");
    CHECK(i18n::pluralize("en", "Theorem") == "Theorems");
    CHECK(i18n::author_list("en", {"Knuth", " Hopper", "Someone"}) == "Knuth et al.");

    auto sample = numeric::summarize("2,4,6");
    CHECK(sample.n == 3);
    CHECK(sample.mean == 4);
    CHECK(sample.deviation == 2);
    CHECK(sample.median == 4);

    auto converted = units::convert("72 km/h -> m/s");
    CHECK(converted.result == 20);
    CHECK(units::format_measurement("12.340(15) V").find("12.340") != std::string::npos);
    CHECK(units::format_measurement("1.234(5)e-3 A").find("10^{-3}") != std::string::npos);

    auto rows = numeric::expand_spans({{"A", "1"}, {"^", "2"}, {"B", ">"}});
    CHECK(rows[1][0] == "A");
    CHECK(rows[2][1] == "B");

    auto records = bib::read_bib("@book{k,author={Knuth, Donald E.},title={Notes},year=1984}");
    CHECK(records.size() == 1);
    CHECK(records[0].family_names.at(0) == "Knuth");
    CHECK(bib::format_bib(records[0], false, 0, 0).find("Knuth") != std::string::npos);
    CHECK(bib::cite(records[0], "author-year", "k", false, "en") == "(Knuth, 1984)");
}
