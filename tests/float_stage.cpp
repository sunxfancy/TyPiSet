#include "../src/boxes.hpp"
#include <typiset/typiset.hpp>
#include <zeroerr/assert.h>
#include <zeroerr/unittest.h>

TEST_CASE("floats: a short table and caption remain above the footnote and keep their anchor") {
    using namespace typiset;
    Stylesheet styles;
    styles.css = R"(table#t { float:bottom; }
        @media (max-width:300pt) {table#t {float:top;}}
        @media (max-width:260pt) {table > thead {float:none;}})";
    auto doc =
        decode(encode(compile("@import tables\n@article\n# Test\nBefore[^n].\n\n@table #t Counts\n "
                              " Name|Rank\n  A|1\n\nAfter [#t].\n\n[^n]: Shared note.",
                              {.styles = styles})));
    for (Target t : {Target{250, 540}, Target{280, 540}, Target{420, 600}}) {
        auto out = layout(doc, t);
        CHECK(out.pages.size() == 1);
        int before = 0;
        int after = 0;
        int caption = 0;
        int header = 0;
        int cell = 0;
        int note = 0;
        for (auto& l : out.pages.front()) {
            if (l.text.starts_with("Before")) {
                before = l.y;
            }
            if (l.text.starts_with("After")) {
                after = l.y;
            }
            if (l.text.find("Counts") != l.text.npos) {
                caption = l.y;
            }
            if (l.text == "Name") {
                header = l.y;
            }
            if (l.text == "A") {
                cell = l.y;
            }
            if (l.anchor == "fn:n") {
                note = l.y;
            }
        }
        CHECK(caption > 0);
        CHECK(header > caption);
        CHECK(cell > header);
        CHECK(note > cell);
        CHECK(before > 0);
        CHECK(after > before);
        if (t.width > 300) {
            CHECK(caption > after);
        } else if (t.width > 260) {
            CHECK(cell < before);
        } else {
            CHECK(before < caption);
            CHECK(cell < after);
        }
        CHECK(pdf(out).find("/Dest ") != std::string::npos);
    }
}

TEST_CASE("float deferral fills a hole but never crosses a forced break") {
    using namespace typiset::flow;
    VBox body;
    body.append({{0, 0, 10, "Before"}, 55, 0, false});
    body.append({{0, 0, 10, "Graph"}, 50, 5, false});
    body.float_group(1, 3, 100);
    Box following{{0, 0, 10, "Following"}, 20, 0, false};
    following.line.anchor = "run-in";
    body.append(std::move(following));
    Box next{{0, 0, 10, "Next"}, 10, 0, false};
    next.break_before = 2;
    body.append(std::move(next));
    CHECK(body.fit_column(0, 100) == 2);
    std::vector<typiset::Line> lines;
    body.place(lines, 0, 2, 0, 0, 100, 200);
    CHECK(lines.back().text == "Following");
    CHECK(lines.back().anchor == "run-in");
    CHECK(body.fit_column(2, 100) == 3);
    body.place(lines, 2, 3, 0, 0, 100, 200);
    CHECK(lines.back().text == "Graph");
}

TEST_CASE("composite table carries its conditional trailing break to the next paragraph") {
    using namespace typiset;
    Stylesheet styles;
    styles.css = R"(table { break-after:page; }
        @media (max-width:300pt) {table {break-after:auto; break-inside:avoid;}})";
    const auto doc = decode(encode(compile("@import tables\n@article\n# Test\nBefore.\n\n@table #t "
                                           "Counts\n  Name|Rank\n  A|1\n  B|2\n\nFollowing.",
                                           {.styles = styles})));
    for (Target target : {Target{280, 540}, Target{420, 600}}) {
        const auto out = layout(doc, target);
        CHECK(out.pages.size() == (target.width > 300 ? 2u : 1u));
        bool last_cell = false;
        bool following = false;
        for (const auto& line : out.pages.front()) {
            last_cell |= line.text == "B";
        }
        for (const auto& line : out.pages.back()) {
            following |= line.text.starts_with("Following");
        }
        CHECK(last_cell);
        CHECK(following);
    }
}

TEST_CASE("floats: a spanning top figure lets following prose fill the current columns") {
    using namespace typiset;
    Stylesheet style;
    style.pages.push_back({{612, 792}, 54, 2, 10});
    style.css = "figure{float:top;column-span:all;}";
    auto doc = decode(encode(compile("@import figures\n@article\n# Example\nBefore.\n\n"
                                     "@figure #plot Chart\n  profile.png\n\nAfter [#plot].",
                                     {.styles = style, .root = TYPISET_EXAMPLES})));
    auto result = layout(doc, {612, 792});
    REQUIRE(result.pages.size() == 2);
    bool after = false;
    int images = 0;
    int anchors = 0;
    for (const auto& line : result.pages.front()) {
        after |= line.text.starts_with("After");
    }
    for (const auto& line : result.pages.back()) {
        anchors += line.anchor == "plot";
        if (line.draw_width) {
            ++images;
            CHECK(line.y == 54);
            CHECK(line.draw_width > 450);
        }
    }
    CHECK(after);
    CHECK(images == 1);
    CHECK(anchors == 1);
}

TEST_CASE("top floats defer together without stranding an intervening heading") {
    using namespace typiset::flow;
    for (int remaining : {20, 35}) {
        VBox body;
        body.append({{0, 0, 10, "Before"}, 100 - remaining, 0, false});
        body.append({{0, 0, 10, "First"}, 40, 3, false});
        body.float_group(1, 1, 100);
        Box heading{{0, 0, 10, "Section"}, 15, 0, true};
        heading.line.heading_level = 1;
        heading.line.anchor = "section";
        body.append(std::move(heading));
        body.append({{0, 0, 10, "Second"}, 40, 3, false});
        body.float_group(3, 1, 100);
        body.append({{0, 0, 10, "Text"}, 15, 0, false});
        auto stop = body.fit_column(0, 100);
        CHECK(stop == (remaining == 20 ? 1u : 3u));
        if (remaining == 35) {
            std::vector<typiset::Line> lines;
            body.place(lines, 0, stop, 0, 0, 100, 200);
            CHECK(lines.at(1).text == "Section");
            CHECK(lines.at(2).text == "Text");
            CHECK(body.fit_column(stop, 100) == 5);
            body.place(lines, stop, 5, 0, 0, 100, 200);
            CHECK(lines.at(3).text == "First");
            CHECK(lines.at(4).text == "Second");
        }
    }
}

TEST_CASE("top float limit is local to each column and can be reset by a media query") {
    using namespace typiset;
    Stylesheet style;
    style.css = R"(table {float:top;} h1 {typiset-top-float-limit:1;}
        @media (min-width:400pt) {h1 {typiset-top-float-limit:auto;}})";
    auto doc = decode(encode(compile(R"(@import tables
@article
# Example

@table #first First
  Name|Rank
  A|1

@table #second Second
  Name|Rank
  B|2

Following paragraph.
)",
                                     {.styles = style})));
    auto narrow = layout(doc, {320, 640});
    auto wide = layout(doc, {480, 640});
    CHECK(narrow.pages.size() == 2);
    CHECK(wide.pages.size() == 1);
    auto contains = [](const auto& page, const std::string& text) {
        return std::any_of(page.begin(), page.end(), [&](const auto& line) {
            return line.text.find(text) != std::string::npos;
        });
    };
    CHECK(contains(narrow.pages.front(), "First"));
    CHECK(contains(narrow.pages.front(), "Following"));
    CHECK(contains(narrow.pages.back(), "Second"));
}

TEST_CASE("spanning top table leaves following text in the current columns") {
    using namespace typiset;
    Stylesheet style;
    style.pages.push_back({{612, 792}, 54, 2, 10});
    style.css = "table {float:top; column-span:all;}";
    auto doc = decode(encode(compile("@import tables\n@article\n# Example\nBefore.\n\n"
                                     "@table #counts Counts\n  Name|Rank\n  Alpha|1\n  Beta|2\n\n"
                                     "After [#counts].",
                                     {.styles = style})));
    auto result = layout(doc, {612, 792});
    REQUIRE(result.pages.size() == 2);
    bool after = false;
    bool cell = false;
    int captions = 0;
    int anchors = 0;
    for (const auto& line : result.pages.front()) {
        after |= line.text.starts_with("After");
    }
    for (const auto& line : result.pages.back()) {
        captions += line.text.find("Counts") != std::string::npos;
        anchors += line.anchor == "counts";
        cell |= line.text == "Beta";
    }
    CHECK(after);
    CHECK(cell);
    CHECK(captions == 1);
    CHECK(anchors == 1);
}

TEST_CASE("vertical justification distributes spare space only across eligible gaps") {
    using namespace typiset::flow;
    VBox body;
    body.justify_columns = true;
    for (int i = 0; i < 5; ++i) {
        Box row{{0, 0, 10, "Text"}, 20, 0, false};
        row.stretch_before = i == 1 ? 3 : i == 3 ? 6 : 0;
        body.append(std::move(row));
    }
    std::vector<typiset::Line> lines;
    auto stop = body.fit_column(0, 89);
    REQUIRE(stop == 4);
    CHECK(body.place(lines, 0, stop, 0, 0, 89, 200) == 89);
    CHECK(lines.at(1).y - lines.at(0).y == 23);
    CHECK(lines.at(2).y - lines.at(1).y == 20);
    CHECK(lines.at(3).y - lines.at(2).y == 26);
    CHECK(body.place(lines, 0, 5, 0, 0, 109, 200) == 100);
}

TEST_CASE("a deferred spanning figure carries its caption note below the image") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{612, 792}, 54, 2, 10});
    sheet.css = "figure{float:top;column-span:all;}";
    auto doc = compile("@import figures\n@article\n# Test\nBefore.\n\n"
                       "@figure #plot Chart[^source]\n  profile.png\n\nAfter.\n\n"
                       "[^source]: Measured data.",
                       {.styles = sheet, .root = TYPISET_EXAMPLES});
    auto result = layout(doc, {612, 792});
    REQUIRE(result.pages.size() == 2);
    bool after = false;
    int caption = 0;
    int note = 0;
    int count = 0;
    for (const auto& line : result.pages.front()) {
        after |= line.text.starts_with("After");
    }
    for (const auto& line : result.pages.back()) {
        if (line.text.find("Chart") != std::string::npos) {
            caption = line.y;
        }
        if (line.anchor == "fn:source") {
            ++count;
            note = line.y;
        }
    }
    CHECK(after);
    CHECK(count == 1);
    CHECK(caption > 0);
    CHECK(note > caption);
}

TEST_CASE("later column float waits behind a pending spanning float") {
    using namespace typiset::flow;
    VBox body;
    body.append({{0, 0, 10, "Before"}, 20, 0, false});
    body.append({{0, 0, 10, "Graph"}, 30, 0, false});
    body.float_group(1, 1, 100);
    body.append({{0, 0, 10, "Following"}, 20, 0, false});
    CHECK(body.fit_column(0, 100, 1) == 2);
    std::vector<typiset::Line> lines;
    body.place(lines, 0, 2, 0, 0, 100, 200);
    CHECK(lines.back().text == "Following");
    CHECK(body.fit_column(2, 100) == 3);
}

TEST_CASE("section footnotes stay on the heading page after decoding") {
    using namespace typiset;
    auto doc = decode(encode(compile("@article\n# Title\n\n## Methods[^n] {#method}\n\n"
                                     "First.\n\n[^n]: Heading note.")));
    auto out = layout(doc, Target{420, 600});
    CHECK(out.pages.size() == 1);
    bool call = false;
    bool note = false;
    for (const auto& line : out.pages.front()) {
        call |= line.text.find("Methods[1]") != line.text.npos;
        note |= line.text.find("Heading note.") != line.text.npos;
    }
    CHECK(call);
    CHECK(note);
}

TEST_CASE("column justification shares space with bounded margins only once") {
    using namespace typiset::flow;
    VBox body;
    body.justify_columns = true;
    for (int i = 0; i < 4; ++i) {
        Box row{{0, 0, 10, "Text"}, 20, 0, false};
        row.stretch_before = 3;
        if (i == 2) {
            row.paragraph_start = row.bounded_before = true;
            row.gap = row.preferred_gap = 2;
            row.gap_max = 5;
        }
        body.append(std::move(row));
    }
    std::vector<typiset::Line> lines;
    CHECK(body.place(lines, 0, 3, 0, 0, 71, 200) == 71);
    CHECK(lines.at(1).y - lines.at(0).y == 26);
    CHECK(lines.at(2).y - lines.at(1).y == 25);
}

TEST_CASE("pagination: spread a nearly empty final page across legal breaks") {
    typiset::flow::VBox body;
    for (int i = 0; i < 21; ++i) {
        body.append({{}, 10, 0, false});
    }
    CHECK(body.fit(0, 100, true) == 10);
    typiset::flow::VBox::PageSequence plan;
    CHECK(body.plan_pages(0, 100, plan) == 10);
    CHECK(body.plan_pages(10, 100, plan) == 19);
    body.append({{}, 10, 0, false});
    body.append({{}, 10, 0, false});
    plan = {};
    CHECK(body.plan_pages(10, 100, plan) == 20);
}

TEST_CASE("math: optimize complete operator runs and preserve indivisible groups") {
    typiset::Formula f;
    f.width = 12000;
    f.breaks = {{6000, 1, 0}, {8500, 2, 0}};
    auto rows = typiset::flow::split(f, 100, 10);
    REQUIRE(rows.size() == 3);
    CHECK(rows[1].x == 6000);
    CHECK(rows.back().x == f.width);
    f.breaks = {{11000, 1, 0}};
    rows = typiset::flow::split(f, 100, 10);
    REQUIRE(rows.size() == 3);
    CHECK(rows[1].x == 11000);
}

TEST_CASE("pagination: optimize a complete section without crossing a forced boundary") {
    using namespace typiset::flow;
    VBox body;
    for (int i = 0; i < 41; ++i) {
        body.append({{}, 10, 0, false});
    }
    body.request_break(2);
    body.append({{}, 10, 0, false});
    VBox::PageSequence plan;
    CHECK(body.plan_pages(0, 100, plan) == 10);
    CHECK(plan.end == 41);
    CHECK(plan.cuts.size() == 41);
    CHECK(body.read_end() == 42);
    CHECK(body.plan_pages(30, 100, plan) == 39);
    CHECK(body.plan_pages(39, 100, plan) == 41);
    CHECK(body.plan_pages(41, 100, plan) == 42);
}

TEST_CASE("pagination: an early cut reduces uneven space across four pages") {
    using namespace typiset::flow;
    VBox body;
    for (int height : {80, 20, 60, 60, 40, 100}) {
        body.append({{}, height, 0, false});
    }
    VBox::PageSequence plan;
    CHECK(body.fit(0, 100, true) == 2);
    CHECK(body.plan_pages(0, 100, plan) == 1);
    CHECK(body.plan_pages(1, 100, plan) == 3);
    CHECK(body.plan_pages(3, 100, plan) == 5);
    CHECK(body.plan_pages(5, 100, plan) == 6);
}

TEST_CASE("bottom tables follow the balanced column edge only in balanced mode") {
    using namespace typiset;
    auto table_bottom = [&](const std::string& mode) {
        Stylesheet style;
        style.pages.push_back({{480, 540}, 24, 2, 12});
        style.css = "table {float:bottom;} h1 {column-fill:" + mode + ";}";
        auto doc = compile("@import tables\n@article\n# Study\n\nFirst.\n\n"
                           "@table #t Counts\n  Name|Rank\n  Sample|1\n\n"
                           "Second.\n\nThird.\n\nFourth.\n\nLast.",
                           {.styles = style});
        auto result = layout(doc, {480, 540});
        REQUIRE(result.pages.size() == 1);
        for (const auto& line : result.pages.front()) {
            if (line.text == "Sample") {
                return line.y;
            }
        }
        return -1;
    };
    const auto compact = table_bottom("balance");
    CHECK(compact > 0);
    CHECK(compact < 200);
    CHECK(table_bottom("auto") > 480);
}

TEST_CASE("table alignment respects row padding at both edges") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = "table {table-row-padding:8pt;}";
    auto doc = compile("@import tables\n@table #t Results\n  widths: *,*,*\n"
                       "  First|Second|Third\n  \u200bva0=t;va2=b\u200bTop|Center|Bottom",
                       {.styles = sheet});
    auto result = layout(doc, {360, 440});
    int top = 0;
    int center = 0;
    int bottom = 0;
    for (const auto& line : result.pages.front()) {
        if (line.text == "Top") {
            top = line.y;
        }
        if (line.text == "Center") {
            center = line.y;
        }
        if (line.text == "Bottom") {
            bottom = line.y;
        }
    }
    CHECK(center > 0);
    CHECK(top == center);
    CHECK(bottom == center);
}
