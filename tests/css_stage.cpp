#include <typiset/book.hpp>
#include <zeroerr/assert.h>
#include <zeroerr/unittest.h>
#include <stdexcept>

TEST_CASE("css: physical lengths, inherited leading and non-inherited margins survive TYPS") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = R"(
        document { line-height: 1pc; margin-left: 1cm; margin-top: 1in; }
        p { margin-bottom: 12px; font-size: 3.5mm; }
        @media (max-width: 360pt) {
            document { line-height: 16pt; margin-left: 8pt; }
            p { margin-top: .25in; }
        }
        p:nth-of-type(2) { line-height: 15pt; margin-bottom: 0; }
    )";
    auto ir = compile_ir("First.\n\nSecond.", "", sheet);
    CHECK(ir.nodes.front().css.inset == 28);
    CHECK(ir.nodes.front().css.marginTop == 72);
    const auto doc = lower_ir(ir);
    auto check_doc = [&](const Document& restored) {
        const auto& a = restored.blocks.at(0).appearance;
        CHECK(a.size == 10);
        CHECK(a.marginTop == -1);
        CHECK(a.marginBottom == 9);
        CHECK(a.lineHeight == 12);
        const auto narrow = a.resolved({360, 500});
        CHECK(narrow.inset == 0);
        CHECK(narrow.marginTop == 18);
        CHECK(narrow.lineHeight == 16);
        CHECK(a.resolved({361, 500}).lineHeight == 12);
        const auto b = restored.blocks.at(1).appearance.resolved({360, 500});
        CHECK(b.lineHeight == 15);
        CHECK(b.marginBottom == 0);
    };
    check_doc(doc);
    check_doc(decode(encode(doc)));
    check_doc(decode(encode_book(ir, doc, {{360, 500}})));
}

TEST_CASE("css: invalid lengths and property identifiers fail closed") {
    using namespace typiset;
    for (const auto* field : {"line-height:0",
                              "line-height:8.1",
                              "line-height:1.2x",
                              "line-height:-1.2",
                              "margin-top:-2pt",
                              "margin-bottom:10in",
                              "margin-top:3unknown"}) {
        Stylesheet sheet;
        sheet.css = std::string("p {") + field + ";}";
        bool failed = false;
        try {
            compile_ir("Text", "", sheet);
        } catch (const std::runtime_error&) {
            failed = true;
        }
        CHECK(failed);
    }
    Appearance style;
    style.rules.push_back({{}, {static_cast<CssDeclaration::Property>(999), 1}});
    bool failed = false;
    try {
        style.validate_style();
    } catch (const std::runtime_error&) {
        failed = true;
    }
    CHECK(failed);
}

TEST_CASE("css: inherited leading follows actual font sizes without cumulative rounding") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{180, 640}, 24, 1, 10});
    sheet.css = R"(document {line-height:1.2;}
                 p {font-size:9pt;}
                 @media(max-width:160pt){ p{font-size:12pt;} document{line-height:1.5;} }
                 p:nth-of-type(2){line-height:normal;})";
    std::string text;
    for (int i = 0; i < 45; ++i) {
        text += "Alpha ";
    }
    auto ir = compile_ir(text + "\n\n" + text, "", sheet);
    auto doc = lower_ir(ir);
    for (const auto& restored :
         {doc, decode(encode(doc)), decode(encode_book(ir, doc, {{180, 640}}))}) {
        auto page = layout(restored, {180, 640}).pages.front();
        CHECK(page.at(5).y - page.front().y == 54);
        CHECK(page.at(page.size() - 2).y - page.at(page.size() - 3).y == 12);
        auto phone = layout(restored, {160, 640}).pages.front();
        CHECK(phone.at(5).y - phone.front().y == 90);
        CHECK(phone.at(phone.size() - 2).y - phone.at(phone.size() - 3).y == 15);
    }
}

TEST_CASE("css: font weight and style cascade independently across media and inline labels") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = R"(document {font-weight:bold;}
      p {font-style:italic;}
      p:nth-of-type(2){font-style:normal;}
      p:nth-of-type(3){font-style:italic; font-weight:bold;}
      term {font-style:italic;}
      @media(max-width:360pt){document{font-weight:normal;}p:nth-of-type(3){font-style:normal;}})";
    auto ir = compile_ir("First\n\nSecond <term>word</term>\n\nThird", "", sheet);
    auto doc = lower_ir(ir);
    for (const auto& restored :
         {doc, decode(encode(doc)), decode(encode_book(ir, doc, {{420, 500}}))}) {
        const auto& blocks = restored.blocks;
        CHECK(blocks.at(0).appearance.resolved({420, 500}).face == 4);
        CHECK(blocks.at(0).appearance.resolved({320, 500}).face == 3);
        CHECK(blocks.at(1).appearance.face == 2);
        CHECK(blocks.at(1).appearance.spans.at(0).face == 4);
        CHECK(blocks.at(2).appearance.resolved({320, 500}).face == 2);
        const auto page = layout(restored, {420, 500});
        CHECK(page.pages[0][0].face == Face::boldItalic);
        CHECK(pdf(page).find("/Times-BoldItalic") != std::string::npos);
    }
}

TEST_CASE("css: positional selectors count siblings of mixed types in source order") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = R"(
        section:last-child > h2 {margin-bottom:15pt;}
        section > h2:first-child {margin-top:7pt;}
        p:first-of-type {margin-top:8pt;}
        p:nth-of-type(2n + 1) {font-size:13pt;}
        p:nth-last-of-type(-n + 2) {margin-bottom:6pt;}
        p:nth-last-child(2) {break-after:avoid;}
        p:last-child {margin-top:10pt;}
        p:only-of-type {margin-bottom:11pt;}
        li:only-child {margin-left:9pt;}
        @media (max-width:300pt){p:last-of-type {margin-bottom:12pt;}}
    )";
    auto doc = decode(encode(compile(
        "@article\n# Test\n## First\nA\n\nB\n\nC\n\nD\n\n## Next\nOnly\n\n- Item", "", sheet)));
    const auto& blocks = doc.blocks;
    REQUIRE(blocks.size() == 9);
    CHECK(blocks[1].appearance.marginTop == 7);
    CHECK(blocks[2].appearance.marginTop == 8);
    CHECK(blocks[2].appearance.size == 13);
    CHECK(blocks[3].appearance.size != 13);
    CHECK(blocks[3].appearance.marginBottom != 6);
    CHECK(blocks[4].appearance.size == 13);
    CHECK(blocks[4].appearance.marginBottom == 6);
    CHECK(blocks[4].appearance.breakAfter == 1);
    CHECK(blocks[5].appearance.marginTop == 10);
    CHECK(blocks[5].appearance.resolved({280, 540}).marginBottom == 12);
    CHECK(blocks[6].appearance.marginBottom == 15);
    CHECK(blocks[7].appearance.marginBottom == 11);
    CHECK(blocks[7].appearance.marginTop == 8);
    CHECK(blocks[8].appearance.inset == 9);
    for (const auto& bad : {"2n +", "n 3", "2 n", "--n", "9007199254740993", "1.2"}) {
        sheet.css = std::string("p:nth-last-child(") + bad + "){font-size:10pt;}";
        bool rejected = false;
        try {
            (void)compile("A", "", sheet);
        } catch (const std::exception&) {
            rejected = true;
        }
        CHECK(rejected);
    }
}

TEST_CASE("css: keeping the last two items prevents a lone item in the next column") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{500, 320}, 32, 2, 10});
    std::string md = "@article\n# Results\n";
    for (int i = 0; i < 22; ++i) {
        md += "1. Sample\n";
    }
    md += "1. Compare\n1. Report";
    auto plain = compile(md, "", sheet);
    sheet.css = "li:nth-last-of-type(2){break-after:avoid;}";
    auto kept = decode(encode(compile(md, "", sheet)));
    auto separated = [&](const Layout& out) {
        int first = -1;
        int last = -1;
        int column = 0;
        for (const auto& page : out.pages) {
            for (const auto& line : page) {
                if (line.text == "23. Compare") {
                    first = column + (line.x >= 250);
                }
                if (line.text == "24. Report") {
                    last = column + (line.x >= 250);
                }
            }
            column += 2;
        }
        CHECK(first >= 0);
        CHECK(last >= 0);
        return first != last;
    };
    bool reproduced = false;
    for (int h = 180; h <= 340; h += 4) {
        plain.profiles.front().target.height = kept.profiles.front().target.height = h;
        reproduced |= separated(layout(plain, {500, h}));
        CHECK(!separated(layout(kept, {500, h})));
    }
    CHECK(reproduced);
}

TEST_CASE("css: only prose immediately after a heading loses its first-line indent") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = R"(
        section > p, subsection > p { text-indent:10pt; }
        section > h2 + p, subsection>h3+p { text-indent:0; }
        document section h2 + ol > li:nth-child(2n + 1) {margin-left:14pt;}
        section > ol+p+p { margin-top:6pt; }
        @media (max-width:300pt) { ol + p {margin-top:12pt;} }
    )";
    const auto doc = decode(encode(
        compile("@article\n# Paper\n## Results\n\nOpening.\n\nLater.\n\n### Detail\nMore.\n\n"
                "## Protocol\n1. Sample\n1. Repeat\n\nAfter.\n\nEnd.",
                "",
                sheet)));
    const auto& b = doc.blocks;
    REQUIRE(b.size() == 11);
    CHECK(b[2].appearance.firstIndent == 0);
    CHECK(b[3].appearance.firstIndent == 10);
    CHECK(b[5].appearance.firstIndent == 0);
    CHECK(b[7].appearance.inset == 14);
    CHECK(b[8].appearance.inset == 0);
    CHECK(b[9].appearance.firstIndent == 10);
    CHECK(b[9].appearance.resolved({280, 540}).marginTop == 12);
    CHECK(b[10].appearance.marginTop == 6);
    for (const auto& bad : {"+ p", "h2 +", "h2 + > p", "h2 ++ p"}) {
        sheet.css = std::string(bad) + "{font-size:11pt;}";
        bool rejected = false;
        try {
            (void)compile("Text", "", sheet);
        } catch (const std::exception&) {
            rejected = true;
        }
        CHECK(rejected);
    }
}
