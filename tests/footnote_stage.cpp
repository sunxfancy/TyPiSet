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
                {.styles = sheet})));
    for (auto target : {Target{420, 260}, Target{180, 190}}) {
        const auto out = layout(doc, target);
        int links = 0;
        int notes = 0;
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
    auto ir = compile_ir(text + expected, {.styles = styles});
    auto doc = decode(encode_book(ir, lower_ir(ir), {.targets = {{420, 220}, {180, 180}}}));
    for (auto t : {Target{420, 220}, Target{180, 180}}) {
        auto out = layout(doc, t);
        CHECK(out.pages.size() > 2);
        int anchors = 0;
        int following = 0;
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
    auto ir = compile_ir("@article\n# Notes\nFirst[^x].\n\nLater[^x].\n\n[^x]: Shared text.",
                         {.styles = styles});
    auto doc = lower_ir(ir);
    auto pages = layout(decode(encode_book(ir, doc, {.targets = {{320, 480}}})), {320, 480});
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
    auto doc = decode(encode(compile(text, {.styles = sheet})));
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

TEST_CASE("footnotes: adjacent definitions have independent selectors and wrapped links") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages = {{{420, 400}, 18, 2, 10}, {{180, 410}, 18, 1, 12}};
    sheet.css = R"(document {font-size:13pt;} p{font-size:12pt;}
        footnote[ref=src]{font-size:7pt;}
        @media(max-width:250pt){footnote[ref=src]{font-size:11pt;}})";
    const std::string source =
        "@article\n# Notes\nSee data[^src] and code[^other].\n\n"
        "[^src]: Read [the full measurement protocol and the detailed instructions for reproducing "
        "the experiment](https://github.com/elite-lang/Lex).\n"
        "[^other]: Additional details.";
    const auto ir = compile_ir(source, {.styles = sheet});
    int notes = 0;
    for (const auto& node : ir.nodes) {
        notes += node.tag == "footnote";
    }
    CHECK(notes == 2);
    const auto doc = decode(encode(lower_ir(ir)));
    for (auto target : {Target{420, 400}, Target{180, 410}}) {
        const auto out = layout(doc, target);
        int anchors = 0;
        int fragments = 0;
        for (const auto& page : out.pages) {
            for (const auto& line : page) {
                if (line.anchor == "fn:src") {
                    CHECK(line.size == (target.width == 420 ? 7 : 11));
                    ++anchors;
                }
                if (line.anchor == "fn:other") {
                    CHECK(line.size == (target.width == 420 ? 8 : 10));
                    ++anchors;
                }
                for (const auto& link : line.links) {
                    fragments += link.target == "https://github.com/elite-lang/Lex";
                }
            }
        }
        CHECK(anchors == 2);
        CHECK(fragments >= 2);
    }
}

TEST_CASE("footnotes: fixed leading and indent distinguish inherited and direct media rules") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages = {{{220, 640}, 20, 1, 12}, {{280, 640}, 20, 1, 12}};
    sheet.css = R"(document {line-height:1.6;text-indent:28pt hanging;}
        footnote[ref=a]{line-height:14pt;text-indent:12pt hanging;}
        @media(max-width:240pt){
            document{line-height:27pt;}
            footnote[ref=a]{line-height:17pt;text-indent:6pt;}
        })";
    const auto doc = decode(
        encode(compile("@article\n# Notes\nSee[^a] and[^b].\n\n"
                       "[^a]: Sample measurements from the second run are included here for "
                       "comparison with the original experiment. Additional observations follow.\n"
                       "[^b]: More measurements for comparison.",
                       {.styles = sheet})));
    for (Target target : {Target{220, 640}, Target{280, 640}}) {
        const bool narrow = target.width == 220;
        const auto inherited = doc.blocks.back().appearance.resolved(target);
        CHECK(inherited.paragraph.line_height ==
              (narrow ? 0 : Appearance::kFixedLeadingLimit + 1600));
        CHECK(inherited.paragraph.first_indent == 0);
        CHECK(inherited.paragraph.hanging_indent <= 0);
        const auto out = layout(doc, target);
        int count = 0;
        int prior = 0;
        for (const auto& line : out.pages.front()) {
            if (line.anchor == "fn:b") {
                break;
            }
            if (!count && line.anchor != "fn:a") {
                continue;
            }
            CHECK(line.x == 20 + (narrow ? (count ? 0 : 6) : (count ? 12 : 0)));
            if (count) {
                CHECK(line.y - prior == (narrow ? 17 : 14));
            }
            prior = line.y;
            ++count;
        }
        CHECK(count >= 3);
    }
}

TEST_CASE("footnotes: a figure caption keeps the first callout and its note together") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{420, 240}, 18, 1, 10});
    sheet.css = "figure { float: top; }";
    auto doc = decode(encode(compile("@import figures\n@article\n# Test\nBefore.\n\n"
                                     "@figure #plot Chart[^detail]\n  profile.png\n\n"
                                     "Again[^detail].\n\n[^detail]: Source data.",
                                     {.styles = sheet, .root = TYPISET_EXAMPLES})));
    auto out = layout(doc, {420, 240});
    int calls = 0;
    int notes = 0;
    for (const auto& page : out.pages) {
        int caption = 0;
        int note = 0;
        for (const auto& line : page) {
            if (line.anchor == "fn:detail") {
                ++notes;
                note = line.y;
            }
            for (const auto& link : line.links) {
                if (link.target == "fn:detail") {
                    ++calls;
                    if (line.text.find("Chart") != std::string::npos) {
                        caption = line.y;
                    }
                }
            }
        }
        if (note) {
            CHECK(caption > 0);
            CHECK(note > caption);
        }
    }
    CHECK(calls == 2);
    CHECK(notes == 1);
}

TEST_CASE("footnotes: author, abstract and prose share the footer in source order") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{420, 420}, 24, 1, 10});
    auto doc = decode(encode(
        compile("@article\n# Test\n@author Alice[^a]\n@abstract Summary[^b].\n"
                "## Introduction\nBody[^c].\n\n[^a]: First.\n\n[^b]: Second.\n\n[^c]: Third.",
                {.styles = sheet})));
    auto out = layout(doc, {420, 420});
    REQUIRE(out.pages.size() == 1);
    int a = 0;
    int b = 0;
    int c = 0;
    int rules = 0;
    for (const auto& line : out.pages.front()) {
        rules += line.size == 1 && !line.runs.empty();
        if (line.anchor == "fn:a") {
            a = line.y;
        }
        if (line.anchor == "fn:b") {
            b = line.y;
        }
        if (line.anchor == "fn:c") {
            c = line.y;
        }
    }
    CHECK(a > 0);
    CHECK(rules == 1);
    CHECK(b >= a + 8);
    CHECK(c >= b + 8);
    CHECK(c <= 396);
}

TEST_CASE("footnotes: run-in statement prose keeps footnote links after math") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{420, 450}, 18, 1, 10});
    sheet.css = "proof > heading, lemma > heading { typiset-run-in: auto; }";
    auto doc = decode(
        encode(compile("@article\n# Notes\n## Scope\n@lemma\n  Assume $x$ exists[^a].\n\n"
                       "@proof\n  By uniqueness[^a], $x$ is fixed.\n\n[^a]: Shared explanation.",
                       {.styles = sheet})));
    const auto out = layout(doc, {420, 450});
    int calls = 0;
    int notes = 0;
    for (const auto& line : out.pages.front()) {
        if (line.anchor == "fn:a") {
            ++notes;
        }
        for (const auto& link : line.links) {
            if (link.target == "fn:a") {
                ++calls;
            }
        }
    }
    CHECK(calls == 2);
    CHECK(notes == 1);
}
