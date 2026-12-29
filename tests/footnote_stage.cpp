#include <typiset/book.hpp>
#include <zeroerr/assert.h>
#include <zeroerr/unittest.h>
#include <stdexcept>

TEST_CASE("footnotes: first use, column placement, inline math and repeated links") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{420, 260}, 18, 2, 10});
    auto doc = decode(encode(
        compile("@article\n# Notes\n## Analysis\nFirst[^b] and again[^b].\n\nSecond[^a].\n\n[^a]: "
                "Last definition in use order.\n\n[^b]: First definition with $x$.",
                "",
                sheet)));
    for (auto target : {Target{420, 260}, Target{180, 190}}) {
        const auto out = layout(doc, target);
        int links = 0, notes = 0;
        for (auto& page : out.pages) {
            for (auto& l : page) {
                for (auto& link : l.links) {
                    if (!link.target.starts_with("fn:")) {
                        continue;
                    }
                    ++links;
                    bool same = false;
                    for (auto& f : page) {
                        if (f.anchor == link.target && f.y > l.y && (f.x < 210) == (l.x < 210)) {
                            same = true;
                        }
                    }
                    CHECK(same);
                }
                if (l.anchor.starts_with("fn:")) {
                    ++notes;
                }
            }
        }
        CHECK(links == 3);
        CHECK(notes == 2);
        CHECK(pdf(out).find("/Subtype /Link") != std::string::npos);
    }
}

TEST_CASE("footnotes: invalid notes fail explicitly") {
    using namespace typiset;
    for (const std::string bad : {"Missing[^id].",
                                  "[^x]: Unused",
                                  "A[^x].\n\n[^x]: A\n\n[^x]: B",
                                  "A[^x].\n\n[^x]: Nested[^x].",
                                  "A[^bad id]."}) {
        bool failed = false;
        try {
            compile("@article\n# Test\n" + bad);
        } catch (const std::runtime_error&) {
            failed = true;
        }
        CHECK(failed);
    }
}

TEST_CASE("footnotes: long notes split by measured lines and preserve each token exactly once") {
    using namespace typiset;
    Stylesheet styles;
    styles.pages.push_back({{420, 220}, 18, 2, 10});
    std::string text = "@article\n# Paper\nFirst[^x].\n\nAfterwards.\n\n[^x]:";
    std::string expected;
    for (int i = 0; i < 800; ++i) {
        expected += " item" + std::to_string(i);
    }
    auto ir = compile_ir(text + expected, "", styles);
    auto doc = decode(encode_book(ir, lower_ir(ir), {{420, 220}, {180, 180}}));
    for (auto t : {Target{420, 220}, Target{180, 180}}) {
        auto out = layout(doc, t);
        CHECK(out.pages.size() > 2);
        int anchors = 0, following = 0;
        std::string actual;
        for (auto& page : out.pages) {
            for (auto& l : page) {
                if (l.anchor == "fn:x") {
                    ++anchors;
                }
                if (l.text == "Afterwards.") {
                    ++following;
                }
                if (l.text.find("item") == l.text.npos) {
                    continue;
                }
                CHECK(l.y > l.size);
                CHECK(l.y < t.height - 10);
                actual += " " + l.text;
            }
        }
        CHECK(anchors == 1);
        CHECK(following == 1);
        CHECK(actual == " [1]" + expected);
        CHECK(pdf(out).find("/Subtype /Link") != std::string::npos);
    }
}

TEST_CASE("footnotes: a citation on a later page links back without duplicating the note") {
    using namespace typiset;
    Stylesheet styles;
    styles.css = "p:nth-of-type(2){break-before:page;}";
    auto ir =
        compile_ir("@article\n# Notes\nFirst[^x].\n\nLater[^x].\n\n[^x]: Shared text.", "", styles);
    auto doc = lower_ir(ir);
    auto pages = layout(decode(encode_book(ir, doc, {{320, 480}})), {320, 480});
    CHECK(pages.pages.size() == 2);
    int notes = 0;
    for (auto& l : pages.pages[0]) {
        if (l.anchor == "fn:x") {
            ++notes;
            CHECK(l.y > 400);
        }
    }
    CHECK(notes == 1);
    for (auto& l : pages.pages[1]) {
        CHECK(l.anchor != "fn:x");
    }
    CHECK(pages.pages[1].front().links.at(0).target == "fn:x");
}

TEST_CASE("footnotes: proportional leading follows note size and survives archive reflow") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{180, 520}, 20, 1, 12});
    sheet.css = "document { line-height: 1.5; }";
    std::string text = "@article\n# Notes\nSource[^a].\n\n[^a]:";
    for (int i = 0; i < 24; ++i) {
        text += " measured";
    }
    auto doc = decode(encode(compile(text, "", sheet)));
    auto page = layout(doc, {180, 520}).pages.front();
    std::vector<int> baselines;
    for (const auto& line : page) {
        if (line.text.find("measured") != std::string::npos) {
            CHECK(line.size == 10);
            baselines.push_back(line.y);
        }
    }
    CHECK(baselines.size() >= 3);
    for (size_t i = 1; i < baselines.size(); ++i) {
        CHECK(baselines[i] - baselines[i - 1] == 15);
    }
}
