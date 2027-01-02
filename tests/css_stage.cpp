#include <typiset/book.hpp>
#include <zeroerr/assert.h>
#include <zeroerr/unittest.h>
#include <set>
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
    auto ir = compile_ir("First.\n\nSecond.", {.styles = sheet});
    CHECK(ir.nodes.front().css.inset == 28);
    CHECK(ir.nodes.front().css.paragraph.margin_top == 72);
    const auto doc = lower_ir(ir);
    auto check_doc = [&](const Document& restored) {
        const auto& a = restored.blocks.at(0).appearance;
        CHECK(a.size == 10);
        CHECK(a.paragraph.margin_top == -1);
        CHECK(a.paragraph.margin_bottom == 9);
        CHECK(a.paragraph.line_height == 12);
        const auto narrow = a.resolved({360, 500});
        CHECK(narrow.inset == 0);
        CHECK(narrow.paragraph.margin_top == 18);
        CHECK(narrow.paragraph.line_height == 16);
        CHECK(a.resolved({361, 500}).paragraph.line_height == 12);
        const auto b = restored.blocks.at(1).appearance.resolved({360, 500});
        CHECK(b.paragraph.line_height == 15);
        CHECK(b.paragraph.margin_bottom == 0);
    };
    check_doc(doc);
    check_doc(decode(encode(doc)));
    check_doc(decode(encode_book(ir, doc, {.targets = {{360, 500}}})));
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
            compile_ir("Text", {.styles = sheet});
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
    auto ir = compile_ir(text + "\n\n" + text, {.styles = sheet});
    auto doc = lower_ir(ir);
    for (const auto& restored :
         {doc, decode(encode(doc)), decode(encode_book(ir, doc, {.targets = {{180, 640}}}))}) {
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
    auto ir = compile_ir("First\n\nSecond <term>word</term>\n\nThird", {.styles = sheet});
    auto doc = lower_ir(ir);
    for (const auto& restored :
         {doc, decode(encode(doc)), decode(encode_book(ir, doc, {.targets = {{420, 500}}}))}) {
        const auto& blocks = restored.blocks;
        CHECK(blocks.at(0).appearance.resolved({420, 500}).face == 4);
        CHECK(blocks.at(0).appearance.resolved({320, 500}).face == 3);
        CHECK(blocks.at(1).appearance.face == 2);
        CHECK(blocks.at(1).appearance.spans.at(0).face == 4);
        CHECK(blocks.at(2).appearance.resolved({320, 500}).face == 2);
        const auto page = layout(restored, {420, 500});
        CHECK(page.pages[0][0].face == Face::bold_italic);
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
    auto doc = decode(
        encode(compile("@article\n# Test\n## First\nA\n\nB\n\nC\n\nD\n\n## Next\nOnly\n\n- Item",
                       {.styles = sheet})));
    const auto& blocks = doc.blocks;
    REQUIRE(blocks.size() == 9);
    CHECK(blocks[1].appearance.paragraph.margin_top == 7);
    CHECK(blocks[2].appearance.paragraph.margin_top == 8);
    CHECK(blocks[2].appearance.size == 13);
    CHECK(blocks[3].appearance.size != 13);
    CHECK(blocks[3].appearance.paragraph.margin_bottom != 6);
    CHECK(blocks[4].appearance.size == 13);
    CHECK(blocks[4].appearance.paragraph.margin_bottom == 6);
    CHECK(blocks[4].appearance.breaks.after == 1);
    CHECK(blocks[5].appearance.paragraph.margin_top == 10);
    CHECK(blocks[5].appearance.resolved({280, 540}).paragraph.margin_bottom == 12);
    CHECK(blocks[6].appearance.paragraph.margin_bottom == 15);
    CHECK(blocks[7].appearance.paragraph.margin_bottom == 11);
    CHECK(blocks[7].appearance.paragraph.margin_top == 8);
    CHECK(blocks[8].appearance.inset == 9);
    for (const auto& bad : {"2n +", "n 3", "2 n", "--n", "9007199254740993", "1.2"}) {
        sheet.css = std::string("p:nth-last-child(") + bad + "){font-size:10pt;}";
        bool rejected = false;
        try {
            (void)compile("A", {.styles = sheet});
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
    auto plain = compile(md, {.styles = sheet});
    sheet.css = "li:nth-last-of-type(2){break-after:avoid;}";
    auto kept = decode(encode(compile(md, {.styles = sheet})));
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
                {.styles = sheet})));
    const auto& b = doc.blocks;
    REQUIRE(b.size() == 11);
    CHECK(b[2].appearance.paragraph.first_indent == 0);
    CHECK(b[3].appearance.paragraph.first_indent == 10);
    CHECK(b[5].appearance.paragraph.first_indent == 0);
    CHECK(b[7].appearance.inset == 14);
    CHECK(b[8].appearance.inset == 0);
    CHECK(b[9].appearance.paragraph.first_indent == 10);
    CHECK(b[9].appearance.resolved({280, 540}).paragraph.margin_top == 12);
    CHECK(b[10].appearance.paragraph.margin_top == 6);
    for (const auto& bad : {"+ p", "h2 +", "h2 + > p", "h2 ++ p"}) {
        sheet.css = std::string(bad) + "{font-size:11pt;}";
        bool rejected = false;
        try {
            (void)compile("Text", {.styles = sheet});
        } catch (const std::exception&) {
            rejected = true;
        }
        CHECK(rejected);
    }
}

TEST_CASE("css: habitual shorthands, aliases, relative units and paint survive TYPS") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{360, 640}, 24, 1, 12});
    sheet.css = R"(
        document { font-size: 12pt; }
        p { margin: 0.5em 1em; padding: 2pt 4pt; background-color: #def;
            text-decoration: underline; letter-spacing: 0.5pt; color: crimson; }
        p:nth-of-type(2) { font-weight: 700; font-style: oblique; text-align: end;
                          hyphens: none; page-break-before: always; line-height: 140%; }
        h2 ~ p { text-indent: 1.5em; }
        p:not(.lead) { margin-right: 6pt; }
        @media (max-width: 400px) { p { padding-left: 8px; } }
    )";
    auto ir = compile_ir("## Head\n\nLead paragraph with extra words for wrapping.\n\n"
                         "<p class=\"lead\">Second paragraph stays distinct.</p>",
                         {.styles = sheet});
    const auto doc = decode(encode(lower_ir(ir)));
    CHECK(doc.blocks.size() >= 3);
    const auto& first = doc.blocks.at(1).appearance;
    CHECK(first.paragraph.margin_top == 6);
    CHECK(first.paragraph.margin_bottom == 6);
    CHECK(first.inset == 12);
    CHECK(first.inset_right == 6);
    CHECK(first.padding.top == 2);
    CHECK(first.padding.left == 4);
    CHECK(first.background == 0xddeeff);
    CHECK(first.decoration == 1);
    CHECK(first.font.letter_spacing == 500);
    CHECK(first.color == 0xdc143c);
    CHECK(first.paragraph.first_indent == 18);
    const auto narrow = first.resolved({300, 640});
    CHECK(narrow.padding.left == 6);
    const auto& second = doc.blocks.at(2).appearance;
    CHECK(second.face == 4);
    CHECK(second.paragraph.alignment == TextAlign::right);
    CHECK(second.breaks.before == 2);
    CHECK(second.paragraph.line_height == 256 + 1400);
    CHECK(second.inset_right == 12);
    const auto page = layout(doc, {360, 640});
    CHECK(!page.pages.empty());
    CHECK(pdf(page).find(" h f") != std::string::npos);
    CHECK(encode(doc) == encode(decode(encode(doc))));
}

TEST_CASE("css: tables, listings and aligned rows carry box paint into layout") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{360, 640}, 24, 1, 12});
    sheet.css = R"(
        table { margin-left: 12pt; margin-right: 18pt; background-color: #eef5ff;
                text-decoration: underline; }
        code { letter-spacing: 2pt; background-color: #eef5ff; }
        aligned { margin-left: 10pt; background-color: #eef5ff; text-decoration: underline; }
    )";
    const auto table =
        layout(compile("| Left | Right |\n| --- | --- |\n| alpha | beta |", {.styles = sheet}),
               {360, 640});
    bool table_text = false;
    bool table_fill = false;
    bool table_rule = false;
    int table_x = 1000;
    for (const auto& line : table.pages.front()) {
        if (line.text == "alpha" || (!line.runs.empty() && line.runs.front().content == "alpha")) {
            table_text = true;
            table_x = std::min(table_x, line.x);
        }
        if (line.color == 0xeef5ff) {
            table_fill = true;
        }
        if (line.runs.size() == 1 && line.runs.front().scale == .01 && line.color != 0xeef5ff) {
            table_rule = true;
        }
    }
    CHECK(table_text);
    CHECK(table_fill);
    CHECK(table_rule);
    CHECK(table_x >= 24 + 12);

    const auto code =
        layout(compile("@import listings\n\n:::code\nABCD\n:::", {.styles = sheet}), {360, 640});
    bool tracked = false;
    bool code_fill = false;
    for (const auto& line : code.pages.front()) {
        if (line.face == Face::mono && line.runs.size() >= 4) {
            tracked = line.runs[1].offset > line.size * 0.6 + 1;
        }
        if (line.color == 0xeef5ff) {
            code_fill = true;
        }
    }
    CHECK(tracked);
    CHECK(code_fill);

    const auto aligned =
        layout(compile("@import align\n\n@align\n  a &= b\n", {.styles = sheet}), {360, 640});
    bool aligned_fill = false;
    bool aligned_shift = false;
    for (const auto& line : aligned.pages.front()) {
        if (line.color == 0xeef5ff) {
            aligned_fill = true;
        }
        if (!line.runs.empty() && line.runs.front().scale > 0 && line.x >= 24 + 10) {
            aligned_shift = true;
        }
    }
    CHECK(aligned_fill);
    CHECK(aligned_shift);
    CHECK(pdf(table).find("0.933333 0.960784 1.000000") != std::string::npos);
}

TEST_CASE("css: inline paint, borders, families and language selectors reach layout") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{360, 640}, 24, 1, 12});
    sheet.css = R"(
        p { border: 1pt solid navy; font-family: monospace; }
        term { color: crimson; text-decoration: underline; }
        :lang(en) p { white-space: nowrap; }
        h2 { text-transform: uppercase; line-height: 1.2em; }
    )";
    const auto doc = decode(encode(compile(
        "## Intro\n\nSee <term>word</term> here and more words that would wrap on a narrow line.",
        {.styles = sheet})));
    CHECK(doc.blocks.at(0).text == "INTRO");
    CHECK(doc.blocks.at(0).appearance.paragraph.line_height == 256 + 1200);
    CHECK(doc.blocks.at(1).appearance.font.family == 2);
    CHECK(doc.blocks.at(1).appearance.border.width == 1);
    CHECK(doc.blocks.at(1).appearance.paragraph.white_space == WhiteSpace::nowrap);
    CHECK(doc.blocks.at(1).appearance.spans.at(0).color == 0xdc143c);
    CHECK(doc.blocks.at(1).appearance.spans.at(0).decoration == 1);
    CHECK(encode(doc)[4] == 16);
    const auto page = layout(doc, {360, 640});
    bool crimson = false;
    bool border = false;
    for (const auto& line : page.pages.front()) {
        if (line.color == 0xdc143c) {
            crimson = true;
        }
        if (line.color == 128 && !line.runs.empty()) {
            border = true;
        }
    }
    CHECK(crimson);
    CHECK(border);
    std::set<int> prose_y;
    bool mono = false;
    for (const auto& line : page.pages.front()) {
        bool hit = line.text.find("narrow") != std::string::npos ||
                   line.text.find("See") != std::string::npos;
        bool run_mono = false;
        for (const auto& run : line.runs) {
            hit = hit || run.content.find("narrow") != std::string::npos ||
                  run.content.find("See") != std::string::npos;
            run_mono = run_mono || Face(run.face) == Face::mono;
        }
        if (hit) {
            prose_y.insert(line.y);
            mono = mono || line.face == Face::mono || run_mono;
        }
    }
    CHECK(prose_y.size() == 1);
    CHECK(mono);
    CHECK(pdf(page).find("0.862745 0.078431 0.235294") != std::string::npos);
}

TEST_CASE("css: unsupported paint and relative values still fail closed") {
    using namespace typiset;
    for (const auto* css : {"p { outline: none; }",
                            "p { letter-spacing: -1pt; }",
                            "p { margin: 1em 2em 3em 4em 5em; }",
                            "p:not(p q) { color: red; }",
                            "@media (max-width: 12em) { p { color: red; } }"}) {
        Stylesheet sheet;
        sheet.css = css;
        bool failed = false;
        try {
            compile_ir("Text", {.styles = sheet});
        } catch (const std::runtime_error&) {
            failed = true;
        }
        CHECK(failed);
    }
}

TEST_CASE("css: aligned bottom spacing applies once after the last row") {
    using namespace typiset;
    auto measure = [](int margin) {
        Stylesheet sheet;
        sheet.pages.push_back({{360, 640}, 24, 1, 12});
        sheet.css = "aligned { padding-bottom: 3pt; margin-bottom: " + std::to_string(margin) +
                    "pt; } p { margin-top: 0; }";
        const auto sample =
            layout(compile("@import align\n\n@align\n  a &= b\n  c &= d\n\nFollowing\n",
                           {.styles = sheet}),
                   {360, 640});
        for (const auto& line : sample.pages.front()) {
            if (line.text == "Following") {
                return line.y;
            }
        }
        throw std::runtime_error("missing following paragraph");
    };
    CHECK(measure(17) - measure(2) == 15);
}

TEST_CASE("css: lettered items can resume indentation after a display") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = "equation + p { text-indent:0; } equation + p.lettered-item { text-indent:12pt; }";
    const auto doc =
        decode(encode(compile("@article\n# Paper\n@theorem\n  (a) First.\n\n  $$\n  x=y\n  $$\n\n"
                              "  (b) Second.\n\n  $$\n  y=z\n  $$\n\n  where z is positive.",
                              {.styles = sheet})));
    int checked = 0;
    for (const auto& block : doc.blocks) {
        if (block.text == "(b) Second." || block.text == "where z is positive.") {
            CHECK(block.appearance.paragraph.first_indent == (block.text.front() == '(' ? 12 : 0));
            ++checked;
        }
    }
    CHECK(checked == 2);
}

TEST_CASE("css: alignment numbering styles the entire display and stops at prose") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = "aligned { margin-top:2pt; } aligned.numbered-display { margin-top:11pt; }";
    const auto doc = decode(encode(compile(R"(@article
# Paper
@proof
  First display.

  @align
    x &= y \nonumber
    &= z
    &= w \nonumber

  Second display.

  @align
    a &= b \nonumber
    &= c \nonumber
)",
                                           {.styles = sheet})));
    std::vector<int> margins;
    for (const auto& block : doc.blocks) {
        if (!block.formulas.empty()) {
            margins.push_back(block.appearance.paragraph.margin_top);
        }
    }
    const std::vector<int> expected{11, 11, 11, 2, 2};
    CHECK(margins == expected);
}

TEST_CASE("css: left alignment requires empty left sides throughout a display") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = "aligned { margin-top:2pt; } aligned.left-aligned { margin-top:11pt; }";
    const auto doc = decode(encode(compile(R"(@import align
@article
# Paper
@align
  &a = b
  &c = d

@align
  x &= y
  &= z
)",
                                           {.styles = sheet})));
    std::vector<int> margins;
    for (const auto& block : doc.blocks) {
        if (!block.formulas.empty()) {
            margins.push_back(block.appearance.paragraph.margin_top);
        }
    }
    const std::vector<int> expected{11, 11, 2, 2};
    CHECK(margins == expected);
}

TEST_CASE("css: piecewise displays are recognized across lines and inside statements") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = "equation { margin-top:2pt; } equation.piecewise { margin-top:11pt; }";
    const auto doc = decode(encode(compile(R"(@article
# Paper

$$
f(x) =
\begin{cases}
1 & x>0 \\
0 & x=0
\end{cases}
$$

$$x=y$$

@proof
  $$
  g(x)=\begin{cases}1 & x>0 \\ 0 & x=0\end{cases}
  $$
)",
                                           {.styles = sheet})));
    std::vector<int> margins;
    for (const auto& block : doc.blocks) {
        if (!block.formulas.empty() && block.formulas.front().display) {
            margins.push_back(block.appearance.paragraph.margin_top);
        }
    }
    const std::vector<int> expected{11, 2, 11};
    CHECK(margins == expected);
}

TEST_CASE("css: explicit display padding replaces only the corresponding default clearance") {
    using namespace typiset;
    auto render = [](const std::string& padding) {
        Stylesheet sheet;
        sheet.css = "p {margin-top:0; margin-bottom:0;} equation {font-size:12pt;"
                    "margin-top:0; margin-bottom:0;" +
                    padding + "}";
        auto doc = decode(encode(compile("Before\n\n$$\nx=y\n$$\n\nAfter", {.styles = sheet})));
        return layout(doc, {360, 640}).pages.front();
    };
    auto normal = render("");
    auto top = render("padding-top:0;");
    auto bottom = render("padding-bottom:0;");
    auto both = render("padding-top:5pt; padding-bottom:4pt;");
    REQUIRE(normal.size() >= 3);
    CHECK(top.at(1).y == normal.at(1).y - 3);
    CHECK(bottom.at(1).y == normal.at(1).y);
    CHECK(bottom.at(2).y == normal.at(2).y - 3);
    CHECK(both.at(1).y == normal.at(1).y + 2);
    CHECK(both.at(2).y == normal.at(2).y + 3);
}

TEST_CASE("css: run-in notes can use a roman face without changing label punctuation") {
    using namespace typiset;
    for (const std::string mode : {"auto", "normal-note"}) {
        Stylesheet sheet;
        sheet.css = "lemma > heading { font-weight:bold; typiset-run-in:" + mode + "; }";
        const auto doc = decode(encode(
            compile("@article\n# Paper\n## Results\n@lemma Bounds (local)\n  Assume $x$ exists.",
                    {.styles = sheet})));
        const auto& block = doc.blocks.back();
        const auto& spans = block.appearance.spans;
        REQUIRE(!spans.empty());
        CHECK(spans.front().face == static_cast<int>(Face::bold));
        if (mode == "normal-note") {
            REQUIRE(spans.size() >= 3);
            CHECK(spans[1].face == static_cast<int>(Face::roman));
            CHECK(block.text.substr(spans[1].start, spans[1].end - spans[1].start) ==
                  " (Bounds (local))");
            CHECK(spans[2].face == static_cast<int>(Face::bold));
            CHECK(block.text.substr(spans[2].start, 1) == ".");
        } else {
            CHECK(block.text.substr(0, spans.front().end).ends_with(" (Bounds (local))."));
        }
        CHECK(block.formulas.size() == 1);
    }
}

TEST_CASE("math: optical correction shares spare descent without moving the next paragraph") {
    using namespace typiset;
    Stylesheet style;
    style.css = "equation {font-size:12pt;}";
    auto doc = compile("Before\n\n$$\nx=y\n$$\n\nAfter", {.styles = style});
    auto& formula = doc.blocks.at(1).formulas.at(0);
    formula.ascent = 1000;
    formula.descent = 250;
    const auto full = layout(doc, {360, 640}).pages.front();
    formula.descent = 0;
    const auto shallow = layout(doc, {360, 640}).pages.front();
    CHECK(shallow.at(1).y == full.at(1).y + 1);
    CHECK(shallow.at(2).y == full.at(2).y);
}

TEST_CASE("aligned padding replaces outer math clearance without changing row spacing") {
    using namespace typiset;
    auto render = [](const std::string& padding) {
        Stylesheet sheet;
        sheet.css =
            "p {margin-top:0;} aligned {font-size:12pt; line-height:normal; margin-bottom:0;" +
            padding + "}";
        auto doc = compile("@import align\n\nBefore\n\n@align\n  a &= b\n  c &= d\n\nAfter",
                           {.styles = sheet});
        return layout(doc, {360, 640}).pages.front();
    };
    const auto normal = render("");
    const auto tight = render("padding-top:0; padding-bottom:0;");
    REQUIRE(normal.size() >= 4);
    REQUIRE(tight.size() == normal.size());
    CHECK(tight[1].y == normal[1].y - 3);
    CHECK(tight[2].y == normal[2].y - 3);
    CHECK(tight[3].y == normal[3].y - 6);
}
