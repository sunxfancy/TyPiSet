#include <typiset/typiset.hpp>
#include <zeroerr/assert.h>
#include <zeroerr/unittest.h>

TEST_CASE("conference: title policy, column abstract and centered Roman section") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{612, 792}, 45, 2, 10});
    sheet.css = R"(h1{column-gap:18pt;typiset-folio:none;text-wrap:balance;}
    abstract, keywords {column-span:none;}
    h2{text-align:center;typiset-numbering:upper-roman;}
    @media (max-width:360pt){ h1{typiset-folio:auto;} })";
    auto doc = decode(encode(
        compile("@article\n# Paper\n@abstract A longer abstract for a narrow column with enough "
                "words to require a line break in this paper.\n@keywords test\n## Heading\nBody",
                {.styles = sheet})));
    CHECK(doc.blocks.front().appearance.paragraph.balance == 1);
    CHECK(doc.blocks.front().appearance.column_gap == 18);
    auto page = layout(doc, {612, 792}).pages.front();
    CHECK(page.back().text != "1");
    CHECK(page.at(1).text.size() < doc.blocks.at(1).text.size());
    bool centered = false;
    for (const auto& line : page) {
        if (line.text.starts_with("I.")) {
            centered = line.x > 45 && line.x != 315;
        }
    }
    CHECK(centered);
    CHECK(layout(doc, {320, 600}).pages.front().back().text == "1");
}

TEST_CASE("manuscript page and column starts survive reflow without blank pages") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{612, 792}, 45, 2, 10});
    sheet.css = R"(p:nth-of-type(2){break-before:column;}
                 p:nth-of-type(3){break-before:page;break-after:avoid;}
                 p:nth-of-type(4){break-inside:avoid;})";
    auto d = decode(
        encode(compile("@article\n# Paper\nOne\n\nTwo\n\nThree\n\nFour", {.styles = sheet})));
    auto paper = layout(d, {612, 792});
    CHECK(paper.pages.size() == 2);
    CHECK(paper.pages.at(0).at(2).text == "Two");
    CHECK(paper.pages.at(0).at(2).x > 306);
    CHECK(paper.pages.at(1).front().text == "Three");
    auto phone = layout(d, {280, 540});
    CHECK(phone.pages.size() == 3);
    CHECK(phone.pages.at(1).front().text == "Two");
    CHECK(phone.pages.at(2).front().text == "Three");
}

TEST_CASE("bibliography DOI links remain live after reflow and ignore unsafe suffixes") {
    using namespace typiset;
    const std::string source = "@article\n# Paper\nSee [@a].\n@ref a D. Knuth. DOI ";
    const auto doc = decode(encode(compile(source + "10.1093/comjnl/27.2.97.")));
    CHECK(doc.blocks.back().links.at(0).target == "https://doi.org/10.1093/comjnl/27.2.97");
    CHECK(pdf(layout(doc, {180, 360})).find("/S /URI") != std::string::npos);
    CHECK(compile(source + "10.1093/bad?x").blocks.back().links.empty());
}

TEST_CASE("spanning table balances preceding columns and resumes the body below the grid") {
    using namespace typiset;
    Stylesheet styles;
    styles.pages.push_back({{612, 792}, 45, 2, 10});
    styles.css = "@media (min-width: 600pt){table {column-span:all;}}";
    auto doc = decode(encode(compile("@import tables\n@article\n# Test\n## "
                                     "Analysis\nBefore\n\n@table #t Results\n  A|B\n  1|2\n\nAfter",
                                     {.styles = styles})));
    const auto out = layout(doc, {612, 792});
    CHECK(out.pages.size() == 1);
    int before = 0;
    int header = 0;
    int after = 0;
    for (auto& l : out.pages.front()) {
        if (l.text == "Before") {
            before = l.y;
        }
        if (l.text == "B") {
            header = l.y;
            CHECK(l.x > 500);
        }
        if (l.text == "After") {
            after = l.y;
            CHECK(l.x < 300);
        }
    }
    CHECK(before > 0);
    CHECK(header > before);
    CHECK(after > header);
}

TEST_CASE("metadata: XML escaping, non-ASCII names and inline math placeholders") {
    typiset::Layout page{{612, 792}, {{}}};
    page.paper.title = "论文 & <Draft>";
    page.paper.authors = {"王明", "A & B"};
    page.paper.summary = "Cost \x01.";
    page.paper.keywords = "几何，算法; text";
    auto bytes = typiset::pdf(page);
    CHECK(bytes.find("论文 &amp; &lt;Draft&gt;") != bytes.npos);
    CHECK(bytes.find("王明</rdf:li><rdf:li>A &amp; B") != bytes.npos);
    CHECK(bytes.find("Cost ….") != bytes.npos);
    CHECK(bytes.find("几何</rdf:li><rdf:li>算法") != bytes.npos);
}

TEST_CASE("running heads: first section on page, continuation, and narrow-screen opt-out") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{420, 360}, 36, 1, 10});
    sheet.pages.push_back({{240, 360}, 24, 1, 10});
    sheet.css = R"(h1 {typiset-running-head: section; typiset-folio:none;}
      h2, p:nth-of-type(2) {break-before:page;}
      @media(max-width:300pt) { h1 {typiset-running-head:none;} })";
    auto doc = decode(
        encode(compile("@article\n# Paper\nIntro\n\n## Methods\nOne\n\nTwo\n\n## Results\nThree",
                       {.styles = sheet})));
    auto result = layout(doc, {420, 360});
    CHECK(result.pages.size() == 4);
    CHECK(result.pages.front().front().y >= 36);
    for (size_t i = 1; i < result.pages.size(); ++i) {
        auto& head = result.pages[i].front();
        CHECK(head.y < 36);
        CHECK(head.heading_level == 0);
        CHECK(head.anchor.empty());
        CHECK(head.text.find(i == 3 ? "Results" : "Methods") != std::string::npos);
    }
    auto phone = layout(doc, {240, 360});
    CHECK(phone.pages.size() == result.pages.size());
    for (auto& page : phone.pages) {
        CHECK(page.front().y >= 24);
    }
    doc.blocks.front().appearance.running_head = 1;
    auto titled = layout(doc, {420, 360});
    CHECK(titled.pages.at(1).front().text == "Paper");
    CHECK(titled.pages.at(1).at(1).y == result.pages.at(1).at(1).y);
}

TEST_CASE("page margins: content, mirrored binding, running heads and folios follow edges") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{420, 360}, 48, 1, 10, 12, 32, 54, 60});
    sheet.css = "h1 { typiset-running-head: title; } p:nth-of-type(2) { break-before:page; }";
    auto doc = decode(encode(compile("@article\n# Paper\nFirst\n\nSecond", {.styles = sheet})));
    auto p = resolve(doc, {420, 360});
    CHECK(p.left_margin() == 60);
    CHECK(p.bottom_margin() == 54);
    CHECK(p.right_margin() == 32);
    auto pages = layout(doc, p.target).pages;
    CHECK(pages.size() == 2);
    CHECK(pages.at(0).at(1).x == 72);
    CHECK(pages.at(1).at(1).x == 60);
    CHECK(pages.at(1).at(1).y == 58);
    CHECK(pages.at(1).front().y < 48);
    CHECK(pages.at(1).back().y == 333);
    CHECK(pages.at(1).back().x == 216);
}

TEST_CASE("page gap: each target chooses a gap unless the title overrides it") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{420, 360}, 36, 2, 10});
    sheet.pages.back().column_gap = 24;
    sheet.pages.push_back({{400, 360}, 36, 2, 10});
    sheet.pages.back().column_gap = 0;
    sheet.css = "p:nth-of-type(2){break-before:column;}";
    auto doc = decode(encode(compile("@article\n# Paper\nOne\n\nTwo", {.styles = sheet})));
    CHECK(layout(doc, {420, 360}).pages.at(0).at(2).x == 222);
    CHECK(layout(doc, {400, 360}).pages.at(0).at(2).x == 200);
    doc.blocks.front().appearance.column_gap = 12;
    CHECK(layout(doc, {420, 360}).pages.at(0).at(2).x == 216);
}

TEST_CASE("forced after breaks: combine with before rules, cross spans and omit trailing pages") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{420, 360}, 36, 2, 10});
    sheet.css = R"(p:nth-of-type(1){break-after:column;}
                 p:nth-of-type(2){break-after:page;}
                 p:nth-of-type(3){break-before:column;column-span:all;break-after:page;}
                 p:nth-of-type(4){break-before:page;break-after:page;}
                 @media(max-width:300pt){p{break-after:auto!important;break-before:auto!important;}})";
    auto doc = decode(
        encode(compile("@article\n# Test\nFirst\n\nSecond\n\nWide\n\nLast", {.styles = sheet})));
    auto result = layout(doc, {420, 360});
    CHECK(result.pages.size() == 3);
    CHECK(result.pages.front().at(1).text == "First");
    CHECK(result.pages.front().at(2).text == "Second");
    CHECK(result.pages.front().at(2).x > 210);
    CHECK(result.pages.at(1).front().text == "Wide");
    CHECK(result.pages.at(2).front().text == "Last");
    CHECK(layout(doc, {280, 540}).pages.size() == 1);
}

TEST_CASE("pipe tables: literal bars and math stay inside their cells") {
    using namespace typiset;
    const auto doc = decode(encode(compile(R"(@article
# Results

| A\|B | Value |
| :--- | ---: |
| $|x|$ | 12 |
| \(P(A|B)\) | 24 |
| \$5\|item | 36 |
)")));
    CHECK(doc.blocks.at(2).formulas.size() == 1);
    CHECK(doc.blocks.at(3).formulas.size() == 1);
    CHECK(doc.blocks.at(4).formulas.empty());
    auto pages = layout(doc, {612, 792}).pages;
    int values = 0;
    int literals = 0;
    for (const auto& line : pages.front()) {
        if (line.text == "12" || line.text == "24" || line.text == "36") {
            CHECK(line.x > 306);
            ++values;
        }
        if (line.text == "A|B" || line.text == "$5|item") {
            ++literals;
        }
    }
    CHECK(values == 3);
    CHECK(literals == 2);
}

TEST_CASE("Markdown column markers align values and reject malformed separators") {
    using namespace typiset;
    const std::string prefix =
        "@article\n@page 360 460 30 1 11\n# Study\n\n| Name | Set | Value |\n";
    const std::string rows = "\n| LongName | MMM | 12345 |\n| X | I | 1 |\n";
    auto doc = decode(encode(compile(prefix + "| :--- | :---: | ---: |" + rows)));
    auto pages = layout(doc, {360, 460}).pages;
    auto x = [&](std::string_view label) {
        for (const auto& line : pages.front()) {
            if (line.text == label) {
                return line.x;
            }
        }
        throw std::runtime_error("missing table cell");
    };
    CHECK(x("LongName") == x("X"));
    CHECK(x("I") > x("MMM") + 8);
    CHECK(x("I") < x("MMM") + 16);
    CHECK(x("1") == x("12345") + 20);
    for (const auto* rule : {"| :-- | --- | --- |",
                             "| ::--- | --- | --- |",
                             "| --- | ---:: | --- |",
                             "| --- | --- | :--:- |"}) {
        bool failed = false;
        try {
            compile(prefix + rule + rows);
        } catch (const std::runtime_error&) {
            failed = true;
        }
        CHECK(failed);
    }
}

TEST_CASE("aligned continuations share the axis and stay with the leading row") {
    using namespace typiset;
    auto doc = decode(encode(compile(R"(@import align
@article
# Study

See \eqref{end}.

@align
  x &= a + b \notag
  &= c \notag
  #end &\leq d
)")));
    CHECK(doc.blocks.back().formulas.size() == 1);
    CHECK(doc.blocks.back().formulas.front().number == 1);
    for (int width : {200, 420}) {
        auto result = layout(doc, {width, 360});
        double axis = -1;
        int rows = 0;
        for (const auto& page : result.pages) {
            for (const auto& line : page) {
                if (line.runs.empty() || line.runs.front().scale == 0) {
                    continue;
                }
                if (!rows) {
                    axis = line.runs.at(1).offset;
                } else {
                    CHECK(line.runs.at(0).offset == axis);
                }
                ++rows;
            }
        }
        CHECK(rows == 3);
    }
    bool rejected = false;
    try {
        compile("@import align\n@align\n  &= x");
    } catch (const std::runtime_error&) {
        rejected = true;
    }
    CHECK(rejected);
}

TEST_CASE("Markdown figures: forward references share numbering with the figures package") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{612, 792}, 45, 2, 10});
    sheet.css = "figure#wide-trace {column-span: all; break-before: page;}";
    const std::string source = R"(@import figures
@article
# Study
See [#wide-trace] and [#detail].

@figure #first Initial
  profile.png

![Trace](profile.png) {#wide-trace}

@figure #detail Detail
  profile.png

Return to [#wide-trace].)";
    auto doc = decode(encode(compile(source, {.styles = sheet, .root = TYPISET_EXAMPLES})));
    CHECK(doc.blocks.at(1).text == "See Figure 2 and Figure 3.");
    CHECK(doc.blocks.at(1).links.at(0).target == "wide-trace");
    const auto pages = layout(doc, {612, 792}).pages;
    CHECK(pages.size() >= 2);
    int found = 0;
    for (const auto& line : pages.at(1)) {
        if (line.anchor == "wide-trace") {
            CHECK(line.draw_width == 522);
            ++found;
        }
        if (line.text == "Figure 2. Trace") {
            ++found;
        }
    }
    CHECK(found == 2);
    bool duplicate = false;
    try {
        compile(source + "\n\n![Again](profile.png) {#detail}",
                {.styles = sheet, .root = TYPISET_EXAMPLES});
    } catch (const std::runtime_error&) {
        duplicate = true;
    }
    CHECK(duplicate);
}

TEST_CASE("Markdown figures: style captions and span columns only on wide targets") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{612, 792}, 45, 2, 10});
    sheet.pages.push_back({{280, 540}, 18, 1, 11});
    sheet.css = R"(figure { font-size: 11pt; text-align: center; }
                   @media (min-width: 600pt) {
                       figure:first-of-type {column-span: all; font-size: 8pt;}
                   })";
    auto doc = decode(encode(compile("@article\n# Study\n## Results\n\n![Full](profile.png)\n\n"
                                     "Discussion.\n\n![Detail](profile.png)\n\nEnd.",
                                     {.styles = sheet, .root = TYPISET_EXAMPLES})));
    for (int width : {612, 280}) {
        const bool wide = width == 612;
        const auto pages = layout(doc, {width, wide ? 792 : 540}).pages;
        int figures = 0;
        for (const auto& page : pages) {
            const Line* image = nullptr;
            for (const auto& line : page) {
                if (line.draw_width) {
                    image = &line;
                }
                if (!line.text.starts_with("Figure ")) {
                    continue;
                }
                CHECK(image != nullptr);
                if (!image) {
                    continue;
                }
                const bool full = line.text == "Figure 1. Full";
                CHECK(image->draw_width == (wide ? (full ? 522 : 253) : 244));
                CHECK(line.size == (wide && full ? 8 : 11));
                CHECK(line.x > image->x + 40);
                CHECK(line.y >= image->y + image->draw_height);
                ++figures;
                image = nullptr;
            }
        }
        CHECK(figures == 2);
    }
}

TEST_CASE("Markdown pipe tables: target styles and continuation headers survive archiving") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = "table {font-size: 9pt;} @media (min-width: 600pt) {"
                "table {column-span: all; float: bottom; font-size: 11pt;}}";
    sheet.pages.push_back({{612, 360}, 30, 2, 10});
    sheet.pages.push_back({{280, 360}, 18, 1, 11});
    std::string source = "@article\n# Paper\n\n| Sensor | Value |\n| --- | --- |\n";
    for (int i = 0; i < 80; ++i) {
        source += "| S" + std::to_string(i) + " | 42 |\n";
    }
    auto doc = decode(encode(compile(source, {.styles = sheet})));
    for (int width : {280, 612}) {
        const auto pages = layout(doc, {width, 360}).pages;
        CHECK(pages.size() > 2);
        int next = 0;
        for (const auto& page : pages) {
            int headers = 0;
            int labels = 0;
            const int start = next;
            for (const auto& line : page) {
                if (line.text == "Value") {
                    ++headers;
                    CHECK(line.size == (width == 612 ? 11 : 9));
                    CHECK(line.x >= width / 2);
                } else if (line.text == "(continued)") {
                    ++labels;
                } else if (line.text.starts_with("S") && line.text != "Sensor") {
                    CHECK(line.text == "S" + std::to_string(next));
                    ++next;
                }
            }
            CHECK(next > start);
            CHECK(headers == 1);
            CHECK(labels == int(start > 0));
        }
        CHECK(next == 80);
    }
}

TEST_CASE("narrow bylines: keep each contact with its author across page boundaries") {
    using namespace typiset;
    for (int height : {360, 420, 540}) {
        Stylesheet sheet;
        sheet.pages.push_back({{280, height}, 18, 1, 11});
        std::string source = "@article\n# Study\n";
        for (int i = 0; i < 12; ++i) {
            const auto id = std::to_string(i);
            source += "@author Researcher" + id + "\n@affiliation Institute" + id +
                      "\n@affiliation user" + id + "@example.org\n";
        }
        auto pages =
            layout(decode(encode(compile(source, {.styles = sheet}))), {280, height}).pages;
        CHECK(pages.size() > 1);
        int seen = 0;
        for (const auto& page : pages) {
            std::string author;
            for (const auto& line : page) {
                if (line.text.starts_with("Researcher")) {
                    author = line.text.substr(10);
                } else if (line.text.starts_with("user")) {
                    CHECK(line.text == "user" + author + "@example.org");
                    CHECK(author == std::to_string(seen));
                    ++seen;
                }
            }
        }
        CHECK(seen == 12);
    }
}

TEST_CASE("forced after breaks: a byline boundary survives author grouping") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{612, 792}, 45, 2, 10});
    sheet.css = "author:nth-of-type(2){break-after:page;}";
    auto doc = compile("@article\n# Paper\n@author Alice\n@author Bob\n## Method\nText",
                       {.styles = sheet});
    auto pages = layout(doc, {612, 792}).pages;
    CHECK(pages.size() == 2);
    CHECK(pages.front().at(2).text == "Bob");
    CHECK(pages.back().front().text.find("Method") != std::string::npos);
}

TEST_CASE("paper citations: groups preserve numbering, links and per-key emphasis") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = R"(ref[target="a"]{font-weight:bold;})";
    auto doc = decode(encode(compile("@article\n# Title\nSee [@b; @a; @b] and [@a,@c].\n"
                                     "@ref a Alpha\n@ref b Beta\n@ref c Gamma",
                                     {.styles = sheet})));
    const auto& line = doc.blocks.at(1);
    CHECK(line.text == "See [1], [2] and [2], [3].");
    CHECK(line.links.size() == 4);
    CHECK(line.links.at(0).target == "bib:b");
    CHECK(line.links.at(1).target == "bib:a");
    CHECK(line.links.at(3).target == "bib:c");
    CHECK(line.appearance.spans.size() == 2);
    CHECK(doc.blocks.at(3).text == "[1] Beta");
    CHECK(doc.blocks.at(5).text == "[3] Gamma");
    CHECK(pdf(layout(doc, {240, 400})).find("/Dest [") != std::string::npos);
}

TEST_CASE("paper citations: plus signs in BibTeX keys survive grouped links and archiving") {
    using namespace typiset;
    PackageSource bib{"work.bib",
                      "@book{a+,author={Knuth, Donald E.},title={Alpha},year=1984}\n"
                      "@book{b,author={Hopper, Grace},title={Beta},year=1952}",
                      PackageKind::bibliography};
    auto doc =
        decode(encode(compile("@article\n@cite-style author-year\n# Test\nSee [@a+; @b] and [@a+].",
                              {.packages = {bib}})));
    const auto& line = doc.blocks.at(1);
    CHECK(line.text == "See (Knuth, 1984; Hopper, 1952) and (Knuth, 1984).");
    CHECK(line.links.at(0).target == "bib:a+");
    CHECK(line.links.at(2).target == "bib:a+");
}

TEST_CASE("paper citations: grouped author-year labels have independent link spans") {
    using namespace typiset;
    PackageSource bib{"work.bib",
                      "@book{a,author={Knuth, Donald E.},title={Alpha},year=1984}\n"
                      "@book{b,author={Hopper, Grace},title={Beta},year=1952}",
                      typiset::PackageKind::bibliography};
    auto doc = compile("@article\n@cite-style author-year\n# Test\nSee [@a; @b] and [@b].",
                       {.packages = {bib}});
    const auto& line = doc.blocks.at(1);
    CHECK(line.text == "See (Knuth, 1984; Hopper, 1952) and (Hopper, 1952).");
    CHECK(line.links.size() == 3);
    const auto& second = line.links.at(1);
    CHECK(line.text.substr(second.start, second.end - second.start) == "Hopper, 1952");
    for (auto bad : {"[@a;]", "[@a, b]", "[@a; @missing]", "[+@a; @b]", "[@a,,@b]"}) {
        bool failed = false;
        try {
            compile(std::string("@article\n@cite-style author-year\n# Test\n") + bad,
                    {.packages = {bib}});
        } catch (const std::runtime_error&) {
            failed = true;
        }
        CHECK(failed);
    }
}

TEST_CASE("citations: page locators preserve identity and individual linked labels") {
    using namespace typiset;
    PackageSource bib{"work.bib",
                      "@book{a,author={Knuth, Donald E.},title={Alpha},year=1984}\n"
                      "@book{b,author={Hopper, Grace},title={Beta},year=1952}",
                      typiset::PackageKind::bibliography};
    const std::string prose = "See [@a, p.7; @b, pp. 8 - 12; @a, p. 7; @a, p. 9].";
    auto doc = decode(encode(compile("@article\n# Test\n" + prose, {.packages = {bib}})));
    const auto& line = doc.blocks.at(1);
    CHECK(line.text == "See [1, p. 7], [2, pp. 8-12], [1, p. 9].");
    CHECK(line.links.size() == 3);
    CHECK(line.links[0].target == line.links[2].target);
    CHECK(doc.blocks.size() == 5);
    auto year =
        compile("@article\n@cite-style author-year\n# Test\n" + prose + " Also [+@a, p. 3].",
                {.packages = {bib}});
    const auto& y = year.blocks.at(1);
    CHECK(y.text == "See (Knuth, 1984, p. 7; Hopper, 1952, pp. 8-12; Knuth, 1984, p. 9). Also "
                    "Knuth (1984, p. 3).");
    auto link = y.links.at(1);
    CHECK(y.text.substr(link.start, link.end - link.start) == "Hopper, 1952, pp. 8-12");
    for (auto bad : {"[@a, p. 0]", "[@a, pp. 5-2]", "[@a, pp. 2]", "[@a, p. 1-2]", "[@a, p. 7x]"}) {
        bool failed = false;
        try {
            compile(std::string("@article\n# Title\n") + bad, {.packages = {bib}});
        } catch (const std::runtime_error&) {
            failed = true;
        }
        CHECK(failed);
    }
}

TEST_CASE("compact citation ranges retain endpoints and all bibliography entries") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = R"(p {typiset-citation-ranges:compact;} ref {font-weight:bold;})";
    auto doc = decode(
        encode(compile("@article\n# Title\nSee [@a;@b;@c;@d] then [@d;@c;@b] and [@a;@b,p. 8;@c].\n"
                       "@ref a Alpha\n@ref b Beta\n@ref c Gamma\n@ref d Delta",
                       {.styles = sheet})));
    const auto& line = doc.blocks.at(1);
    CHECK(line.text == "See [1]-[4] then [4], [3], [2] and [1], [2, p. 8], [3].");
    CHECK(line.links.size() == 8);
    CHECK(line.links.at(0).target == "bib:a");
    CHECK(line.links.at(1).target == "bib:d");
    CHECK(line.appearance.spans.size() == 8);
    CHECK(doc.blocks.at(4).text == "[2] Beta");
    CHECK(doc.blocks.at(5).text == "[3] Gamma");
}

TEST_CASE("appendices and unnumbered sections keep structural depth and independent counters") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = R"(section#thanks > h2 { typiset-numbering:none; }
                 section[id^="app-"] > h2 {typiset-numbering:appendix;})";
    auto doc = decode(encode(compile(
        "@article\n# Title\n## Main\n## Thanks {#thanks}\n### Support\n"
        "## Method {#app}\n## Data {#app-data}\n### Samples\n## More\n## Proof {#app-proof}\n"
        "See [#app-data] and [#thanks].",
        {.styles = sheet})));
    const auto& b = doc.blocks;
    CHECK(b.at(2).text == "Thanks");
    CHECK(b.at(3).text == "Support");
    CHECK(b.at(4).text == "2   Method");
    CHECK(b.at(5).text == "Appendix A   Data");
    CHECK(b.at(6).text == "A.1   Samples");
    CHECK(b.at(7).text == "3   More");
    CHECK(b.at(8).text == "Appendix B   Proof");
    CHECK(b.at(9).links.size() == 2);
    CHECK(b.at(9).links.at(0).target == "app-data");
}

TEST_CASE("review numbers restart at each page without changing measured lines") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = R"(@media (min-width: 300pt) { h1 {typiset-line-numbers:page;} })";
    std::string md = "@article\n# Title\n## Section\n";
    for (int i = 0; i < 32; ++i) {
        md += "A sentence with enough words to wrap on a small page.\n\n";
    }
    auto plain = layout(compile(md), {320, 360});
    auto numbered = layout(decode(encode(compile(md, {.styles = sheet}))), {320, 360});
    CHECK(plain.pages.size() > 1);
    CHECK(plain.pages.size() == numbered.pages.size());
    for (size_t n = 0; n < plain.pages.size(); ++n) {
        size_t idx = 0;
        int number = 0;
        for (const auto& line : numbered.pages.at(n)) {
            if (line.color == 0x666666) {
                ++number;
                CHECK(line.text == std::to_string(number));
            } else {
                const auto& before = plain.pages.at(n).at(idx++);
                CHECK(line.x == before.x);
                CHECK(line.y == before.y);
                CHECK(line.text == before.text);
            }
        }
        CHECK(idx == plain.pages.at(n).size());
        CHECK(number > 0);
    }
}

TEST_CASE("ORCID: validate canonical author links before archiving") {
    using namespace typiset;
    const std::string prefix = "@article\n# Study\n@author [Author](https://";
    const std::string id = "orcid.org/0000-0002-1694-233X";
    auto doc = decode(encode(compile(prefix + id + ")")));
    CHECK(doc.blocks.at(1).links.at(0).target == "https://" + id);
    for (auto bad : {"orcid.org/0000-0002-1694-233x",
                     "orcid.org/0000-0002-1694-2330",
                     "orcid.org/0000_0002-1694-233X",
                     "orcid.org/0000-0002-1694-233X/",
                     "orcid.org/0000-0002-1694-233X?q=1",
                     "orcid.org.example.org/0000-0002-1694-233X"}) {
        bool rejected = false;
        try {
            compile(prefix + bad + ")");
        } catch (const std::exception&) {
            rejected = true;
        }
        CHECK(rejected);
    }
}

TEST_CASE("references: explicit resolver URLs and labelled identifiers use bounded paths") {
    using namespace typiset;
    const std::string source = "@article\n# Paper\nSee [@a].\n@ref a Paper. ";
    auto doc = decode(
        encode(compile(source + "doi:10.1234/a(b); DOI: 10.2345/b. https://doi.org/10.3456/c. "
                                "https://arxiv.org/abs/1234.56789v2")));
    const auto& links = doc.blocks.back().links;
    CHECK(links.size() == 4);
    CHECK(links.at(0).target == "https://doi.org/10.1234/a(b)");
    CHECK(links.at(1).target == "https://doi.org/10.2345/b");
    CHECK(links.at(2).target == "https://doi.org/10.3456/c");
    CHECK(links.at(3).target == "https://arxiv.org/abs/1234.56789v2");
    for (auto bad : {"http://github.com/a/b",
                     "https://github.com.evil.test/a/b",
                     "https://github.com/a/../b",
                     "https://github.com/a/b?q=1",
                     "https://gitlab.com/a/b#frag",
                     "https://arxiv.org/other/test",
                     "https://zenodo.org/records/%00",
                     "https://github.com@elsewhere.org/x"}) {
        CHECK(compile(source + bad).blocks.back().links.empty());
    }
}

TEST_CASE("BibTeX: software, data and preprints preserve artifact identifiers") {
    using namespace typiset;
    PackageSource bib{"artifacts.bib",
                      R"(@software{tool,organization={Tools and Data},title={Engine},
        version={2.0},date={2024-02-01},doi={https://doi.org/10.1234/a},url={https://github.com/a/b}}
        @dataset{d,author={A. Tester},year=2023,title={Corpus},publisher={Lab},
        doi={doi:10.1234/b},url={https://doi.org/10.1234/b}}
        @misc{m,author={B. Chen},title={Notes},year=2021,archivePrefix={arXiv},
        eprint={2101.12345v2},url={https://arxiv.org/abs/2101.12345v2}})",
                      typiset::PackageKind::bibliography};
    auto doc = decode(encode(compile(
        "@article\n@cite-style author-year\n# Study\nSee [@tool; @d; @m].", {.packages = {bib}})));
    const auto& b = doc.blocks;
    CHECK(b.at(1).text == "See (Tools and Data, 2024; Tester, 2023; Chen, 2021).");
    CHECK(b.at(3).text.find("Software, version 2.0") != std::string::npos);
    CHECK(b.at(3).links.size() == 3);
    CHECK(b.at(3).links.at(1).target == "https://doi.org/10.1234/a");
    CHECK(b.at(3).links.at(2).target == "https://github.com/a/b");
    CHECK(b.at(4).links.size() == 2);
    CHECK(b.at(4).text.find("Data set, Lab") != std::string::npos);
    CHECK(b.at(5).links.size() == 2);
    CHECK(b.at(5).links.at(1).target == "https://arxiv.org/abs/2101.12345v2");
}

TEST_CASE("bibliography url commands print as plain links") {
    using namespace typiset;
    PackageSource bib{"links.bib",
                      R"(@misc{pricing,author={{OpenAI}},title={OpenAI API Pricing},year=2026,
        howpublished={\url{https://openai.com/api/pricing/}},note={Accessed: 2026-02-28}}
        @misc{tool,author={Jeremy Stribling},title={SCIgen},year=2005,
        howpublished={Online tool: \url{https://pdos.csail.mit.edu/archive/scigen/}},
        url={https://pdos.csail.mit.edu/archive/scigen/}})",
                      typiset::PackageKind::bibliography};
    auto ir = compile_ir("@article\n# Test\nSee [@pricing; @tool].", {.packages = {bib}});
    int found = 0;
    for (const auto& n : ir.nodes) {
        if (n.tag != "reference") {
            continue;
        }
        CHECK(n.text.find("\\url") == std::string::npos);
        if (found++ == 0) {
            CHECK(n.text.find("https://openai.com/api/pricing/") != std::string::npos);
        } else {
            CHECK(n.text.find("Online tool: https://pdos.csail.mit.edu/archive/scigen/") !=
                  std::string::npos);
            CHECK(n.text.find("https://pdos.csail.mit.edu/archive/scigen/") ==
                  n.text.rfind("https://pdos.csail.mit.edu/archive/scigen/"));
        }
    }
    CHECK(found == 2);
}

TEST_CASE("bibliography fields follow manuscript language without rewriting source data") {
    using namespace typiset;
    PackageSource bib{"records.bib",
                      R"(@software{sample,organization={研究小组},title={Software version 3?},
        year=2025,version={2.1},urldate={2025-12-31},url={https://github.com/a/b}}
        @dataset{corpus,author={{数据中心}},title={样本。},year=2023})",
                      typiset::PackageKind::bibliography};
    for (bool zh : {false, true}) {
        auto ir = compile_ir(std::string(zh ? "@article zh-CN" : "@article") +
                                 "\n# Test\nSee [@sample; @corpus].",
                             {.packages = {bib}});
        int found = 0;
        for (const auto& n : ir.nodes) {
            if (n.tag != "reference") {
                continue;
            }
            if (found++ == 0) {
                CHECK(n.text.find("Software version 3?") != std::string::npos);
                CHECK(n.text.find(zh ? "软件，版本 2.1" : "Software, version 2.1") !=
                      std::string::npos);
                CHECK(n.text.find(zh ? "（访问日期 2025-12-31）" : "(accessed 2025-12-31)") !=
                      std::string::npos);
                CHECK(n.text.find("https://github.com/a/b") != std::string::npos);
            } else {
                CHECK(n.text.find(zh ? "样本。 数据集。" : "样本。 Data set.") !=
                      std::string::npos);
            }
        }
        CHECK(found == 2);
    }
}

TEST_CASE("author-year disambiguation uses visible labels and first citation order") {
    using namespace typiset;
    PackageSource bib{"same.bib",
                      R"(@book{unused,author={D. Lee},title={Unused},year=2024}
        @book{b,author={A. Lee},title={Second},year=2024}
        @book{a,author={A. Lee},title={First 2024},year=2024}
        @book{c,author={A. Lee},title={Third},year=2023})",
                      typiset::PackageKind::bibliography};
    auto doc = decode(encode(compile("@article\n@cite-style author-year\n# Title\n[+@a, p. 2024] "
                                     "and [@b; @a, pp. 7-9] then [@c] and [@b].",
                                     {.packages = {bib}})));
    const auto& b = doc.blocks;
    CHECK(b.at(1).text == "Lee (2024a, p. 2024) and (Lee, 2024b; Lee, 2024a, pp. 7-9) then (Lee, "
                          "2023) and (Lee, 2024b).");
    CHECK(b.at(1).links.size() == 5);
    CHECK(b.at(1).links.at(1).target == "bib:b");
    CHECK(b.at(3).text == "A. Lee (2024a). First 2024.");
    CHECK(b.at(4).text == "A. Lee (2024b). Second.");
    CHECK(b.at(5).text == "A. Lee (2023). Third.");
    auto single =
        compile("@article\n@cite-style author-year\n# Title\nSee [@a].", {.packages = {bib}});
    CHECK(single.blocks.at(1).text == "See (Lee, 2024).");
}

TEST_CASE("bibliography names: particles, initials, suffixes and literal organizations") {
    using namespace typiset;
    PackageSource bib{
        "team.bib",
        R"(@book{a,author={Jean-Paul de La Cruz and Smith, Jr., Anna Maria and {Research and Design, Inc.}},title={Study},year=2025}
        @book{b,author={de La Cruz, Jean-Paul and Smith, Anna and J. Jones},title={Report},year=2025})",
        typiset::PackageKind::bibliography};
    for (bool compact : {false, true}) {
        Stylesheet sheet;
        sheet.css = compact ? "reference {typiset-bib-names:initials;}"
                            : "reference {typiset-bib-names:full;}";
        auto doc =
            decode(encode(compile("@article\n@cite-style author-year\n# Title\nSee [@a; @b].",
                                  {.styles = sheet, .packages = {bib}})));
        CHECK(doc.blocks.at(1).text == "See (de La Cruz et al., 2025a; de La Cruz et al., 2025b).");
        CHECK(doc.blocks.at(3).text == (compact ? "J.-P. de La Cruz, A. M. Smith, Jr., and "
                                                  "Research and Design, Inc. (2025a). Study."
                                                : "Jean-Paul de La Cruz, Anna Maria Smith, Jr., "
                                                  "and Research and Design, Inc. (2025a). Study."));
        CHECK(doc.blocks.at(4).text.find("2025b") != std::string::npos);
    }
}

TEST_CASE("conference bibliography presets retain DOI targets and omit absent fields") {
    using namespace typiset;
    PackageSource bib{
        "papers.bib",
        R"(@article{a,author={Ada Lee},title={A test.},year=2024,journal={Reports},volume=5,number=2,pages={11--20},doi={10.1234/test}}
        @book{b,author={Ben Li},title={Models},publisher={Press},address={Paris},edition={2nd},year=2020}
        @inproceedings{c,author={Cam Yu},title={Study},booktitle={Proceedings},year=2021,pages={9}})",
        typiset::PackageKind::bibliography};
    for (bool ieee : {true, false}) {
        Stylesheet sheet;
        sheet.css =
            ieee ? "reference{typiset-bib-style:ieee;}" : "reference{typiset-bib-style:acm;}";
        auto doc = decode(encode(
            compile("@article\n# Paper\nSee [@a; @b; @c].", {.styles = sheet, .packages = {bib}})));
        const auto& b = doc.blocks;
        CHECK(b.at(3).text ==
              (ieee ? "[1] Ada Lee, \"A test,\" Reports, vol. 5, no. 2, pp. 11-20, 2024. DOI "
                      "10.1234/test"
                    : "[1] Ada Lee. 2024. A test. Reports 5, 2 (2024), 11-20. DOI 10.1234/test"));
        CHECK(b.at(3).links.at(0).target == "https://doi.org/10.1234/test");
        CHECK(b.at(4).text == (ieee ? "[2] Ben Li, Models, 2nd ed. Paris: Press, 2020."
                                    : "[2] Ben Li. 2020. Models (2nd ed.). Press, Paris."));
        CHECK(b.at(5).text == (ieee ? "[3] Cam Yu, \"Study,\" in Proceedings, 2021, p. 9."
                                    : "[3] Cam Yu. 2021. Study. In Proceedings, 9."));
    }
}

TEST_CASE("author ordering assigns dense numeric references independently of source order") {
    using namespace typiset;
    PackageSource bib{"works.bib",
                      R"(@book{z,author={A. Zhang},title={First},year=2024}
        @book{unused,author={A. Adams},title={Unused},year=2023}
        @book{l,author={Z. Lee},title={Later},year=2024}
        @book{e,author={Z. Lee},title={Earlier},year=2021})",
                      typiset::PackageKind::bibliography};
    Stylesheet sheet;
    sheet.css = "h1{typiset-bib-order:author;} p{typiset-citation-ranges:compact;}";
    for (bool year : {false, true}) {
        std::string source = year ? "@article\n@cite-style author-year\n" : "@article\n";
        source += "# Title\nSee [@z, p. 9] and [@e; @l; @z].";
        auto doc = decode(encode(compile(source, {.styles = sheet, .packages = {bib}})));
        const auto& b = doc.blocks;
        CHECK(b.size() == 6);
        CHECK(b.at(1).text ==
              (year ? "See (Zhang, 2024, p. 9) and (Lee, 2021; Lee, 2024; Zhang, 2024)."
                    : "See [3, p. 9] and [1]-[3]."));
        CHECK(b.at(1).links.at(0).target == "bib:z");
        CHECK(b.at(3).component.anchor == "bib:e");
        CHECK(b.at(4).component.anchor == "bib:l");
        CHECK(b.at(5).component.anchor == "bib:z");
    }
}

TEST_CASE("bibliography sort keys preserve the original names and citation years") {
    using namespace typiset;
    PackageSource bib{"names.bib",
                      R"(@book{zhang,author={张明},title={甲},year=2021}
        @book{shan,author={单宁},sortname={Shan Ning},title={乙},year=2022}
        @book{chen,author={陈雨},title={丙},year=2023}
        @book{li,author={李华},title={丁},year=2024})",
                      typiset::PackageKind::bibliography};
    Stylesheet sheet;
    sheet.css = "h1 {typiset-bib-order:pinyin;}";
    const std::string md = "@article zh-CN\n# Test\nSee [@zhang; @shan; @chen; @li].";
#ifdef TYPISET_TEST_PINYIN
    auto ir = compile_ir(md, {.styles = sheet, .packages = {bib}});
    std::vector<std::string> refs;
    for (const auto& row : ir.flow) {
        if (!row.prefix.starts_with("@ref ")) {
            continue;
        }
        refs.push_back(row.prefix);
        CHECK(row.content(ir.nodes).find("Shan Ning") == std::string::npos);
        if (row.prefix == "@ref shan ") {
            CHECK(row.content(ir.nodes).starts_with("单宁 (2022)"));
        }
    }
    CHECK(refs.size() == 4);
    CHECK(refs.at(0) == "@ref chen ");
    CHECK(refs.at(1) == "@ref li ");
    CHECK(refs.at(2) == "@ref shan ");
    CHECK(refs.at(3) == "@ref zhang ");
#else
    bool rejected = false;
    try {
        compile_ir(md, {.styles = sheet, .packages = {bib}});
    } catch (const std::exception& e) {
        rejected = std::string(e.what()).find("ICU") != std::string::npos;
    }
    CHECK(rejected);
#endif
}

TEST_CASE("environment keeps cover sibling paragraphs only on matching targets") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = R"(proof{break-inside:avoid;} @media(max-width:240pt){proof{break-inside:auto;}})";
    const std::string proof =
        "\n\n@proof\n  First argument.\n\n  Second argument.\n\n  Final argument.\n\nAfter";
    auto doc = decode(encode(compile("@article\n# Title\nIntro" + proof, {.styles = sheet})));
    CHECK(doc.blocks.at(2).appearance.resolved({320, 240}).group.keep == 2);
    CHECK(doc.blocks.at(4).appearance.resolved({320, 240}).group.keep == 2);
    CHECK(doc.blocks.at(5).appearance.resolved({320, 240}).group.keep == 1);
    CHECK(doc.blocks.at(5).appearance.resolved({220, 240}).group.keep == 0);
    CHECK(doc.blocks.at(6).appearance.group.keep == 0);
    auto pages = [](const Layout& layout) {
        std::vector<size_t> locations;
        for (size_t n = 0; n < layout.pages.size(); ++n) {
            for (const auto& row : layout.pages[n]) {
                if (row.text.find("First argument") != row.text.npos ||
                    row.text.find("Second argument") != row.text.npos) {
                    locations.push_back(n);
                }
            }
        }
        return locations;
    };
    bool moved = false;
    for (int height = 160; height <= 320; height += 5) {
        auto original = doc;
        for (auto& block : original.blocks) {
            block.appearance.group.keep = 0;
        }
        const auto before = pages(layout(original, {320, height}));
        const auto after = pages(layout(doc, {320, height}));
        if (before.size() == 2 && after.size() == 2 && before[0] != before[1] &&
            after[0] == after[1]) {
            moved = true;
            break;
        }
    }
    CHECK(moved);
}

TEST_CASE("explicit page breaks override environment keeps and long proofs still terminate") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = "proof{break-inside:avoid;} proof > p:nth-of-type(2){break-before:page;}";
    std::string md =
        "@article\n@page 320 260 25 2 10\n# Test\nIntro\n\n@proof\n  Opening.\n\n  Restart.";
    for (int i = 0; i < 80; ++i) {
        md += "\n\n  Repeated argument.";
    }
    md += "\n\n  End.\n\nConclusion.";
    auto doc = decode(encode(compile(md, {.styles = sheet})));
    auto proof = layout(doc, {320, 260});
    size_t first = proof.pages.size();
    size_t second = first;
    int count = 0;
    for (size_t n = 0; n < proof.pages.size(); ++n) {
        for (const auto& line : proof.pages[n]) {
            if (line.text == "Opening.") {
                first = n;
            }
            if (line.text == "Restart.") {
                second = n;
            }
            if (line.text == "Repeated argument.") {
                ++count;
            }
        }
    }
    CHECK(first == 0);
    CHECK(second == 1);
    CHECK(count == 80);
    CHECK(proof.pages.size() < 12);
}

TEST_CASE("environment boundaries apply once, respect child page breaks and ignore a final break") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = R"(theorem {break-before:column;break-after:avoid;}
                  proof {break-after:page;}
                  @media (max-width: 300pt) {theorem {break-before:auto;} proof {break-after:auto;}})";
    const std::string md =
        "@article\n@page 612 792 45 2 10\n@page 280 540 20 1 11\n# Title\nIntro\n\n"
        "@theorem #one Bound\n  Claim.\n\n  Detail.\n\n@proof\n  Justification.\n\nAfter";
    auto doc = decode(encode(compile(md, {.styles = sheet})));
    CHECK(doc.blocks.at(2).appearance.resolved({612, 792}).group.before == 1);
    CHECK(doc.blocks.at(3).appearance.group.before == 0);
    CHECK(doc.blocks.at(3).appearance.group.after == 0);
    CHECK(doc.blocks.at(4).appearance.group.after == 1);
    CHECK(doc.blocks.at(5).appearance.group.after == 0);
    CHECK(doc.blocks.at(6).appearance.resolved({612, 792}).group.after == 3);
    auto paper = layout(doc, {612, 792});
    CHECK(paper.pages.size() == 2);
    CHECK(paper.pages.front().at(2).x > 306);
    CHECK(paper.pages.back().front().text == "After");
    CHECK(layout(doc, {280, 540}).pages.size() == 1);
    auto last = compile(md.substr(0, md.find("\n\nAfter")), {.styles = sheet});
    CHECK(layout(last, {612, 792}).pages.size() == 1);
    sheet.css += "theorem > heading {break-before:page;}";
    auto forced = layout(compile(md, {.styles = sheet}), {612, 792});
    CHECK(forced.pages.size() == 3);
    CHECK(forced.pages.at(1).front().x < 306);
}

TEST_CASE("theorem end can stay with the opening of the next proof") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = "theorem{break-after:avoid;}";
    std::string md = "@article\n# Title\nIntro\n\nMore text.\n\n@theorem #one Bound\n  "
                     "Claim.\n\n@proof\n  Reason.\n\nEnd.";
    auto doc = decode(encode(compile(md, {.styles = sheet})));
    auto plain = compile(md);
    auto positions = [](const Layout& layout) {
        std::vector<size_t> pages;
        for (size_t i = 0; i < layout.pages.size(); ++i) {
            for (const auto& line : layout.pages[i]) {
                if (line.text == "Claim." || line.text.starts_with("Proof")) {
                    pages.push_back(i);
                }
            }
        }
        return pages;
    };
    bool joined = false;
    for (int h = 180; h <= 360; h += 4) {
        auto before = positions(layout(plain, {320, h}));
        auto after = positions(layout(doc, {320, h}));
        if (before.size() == 2 && after.size() == 2 && before[0] != before[1] &&
            after[0] == after[1]) {
            joined = true;
            break;
        }
    }
    CHECK(joined);
}

TEST_CASE("package column spans reach direct rows only and allow narrower child overrides") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = R"(@media (min-width: 540pt) { theorem#wide {column-span:all;} }
                  @media (min-width: 700pt) { theorem > p {column-span:none;} }
                  section {column-span:all;})";
    const auto doc = decode(encode(compile(
        "@article\n# Title\n## Section\nBefore\n\n"
        "@theorem #wide Example\n  One paragraph.\n\n  $$x+y=z$$\n\n  Another paragraph.\n\nAfter",
        {.styles = sheet})));
    CHECK(doc.blocks.size() == 8);
    for (size_t i = 0; i < doc.blocks.size(); ++i) {
        const auto& b = doc.blocks[i];
        const bool inside = i >= 3 && i <= 6;
        CHECK(b.appearance.resolved({280, 540}).column_span == 0);
        CHECK(b.appearance.resolved({612, 792}).column_span == (inside ? 2 : 0));
        CHECK(b.appearance.resolved({720, 920}).column_span == ((i == 4 || i == 6) ? 1
                                                                : inside           ? 2
                                                                                   : 0));
    }
}

TEST_CASE("conference: contributions form selectable list items with stable numbering") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = R"(ol > li {text-indent:16pt hanging;}
        ol > li:nth-of-type(2) {font-size:13pt;}
        ul > li {text-indent:10pt hanging;})";
    const std::string source =
        "@article\n# Paper\nContributions:\n9. First step\n"
        "   continued here\n1. Second step compares accuracy across repeated trials with "
        "independent samples.\n- Baseline\n- Results\n\nConclusion.";
    const auto ir = compile_ir(source, {.styles = sheet});
    int items = 0;
    for (const auto& n : ir.nodes) {
        items += n.tag == "li";
    }
    CHECK(items == 4);
    const auto doc = decode(encode(compile(source, {.styles = sheet})));
    REQUIRE(doc.blocks.size() == 7);
    CHECK(doc.blocks[2].text == "9. First step continued here");
    CHECK(doc.blocks[3].text.starts_with("10. Second step"));
    CHECK(doc.blocks[3].appearance.paragraph.hanging_indent == 16);
    CHECK(doc.blocks[4].appearance.paragraph.hanging_indent == 10);
    CHECK(doc.blocks[6].appearance.paragraph.hanging_indent == -1);
    const auto result = layout(doc, {280, 540});
    int start = -1;
    bool wrapped = false;
    for (const auto& line : result.pages.front()) {
        if (line.size == 13 && line.text.starts_with("10. Second")) {
            start = line.x;
        } else if (start >= 0 && line.size == 13) {
            CHECK(line.x == start + 16);
            wrapped = true;
        }
    }
    CHECK(wrapped);
}

TEST_CASE("conference: unordered markers cascade without changing ordered numbering") {
    using namespace typiset;
    const std::string source =
        "@article\n# Notes\n- First item\n- Second item\n- Third item\n\n3. Ordered";
    Stylesheet sheet;
    sheet.css = "ul {list-style-type:disc;} ul > li:nth-of-type(2) {list-style-type:circle;}"
                "ul > li:nth-of-type(3) {list-style-type:square;}";
    auto doc = decode(encode(compile(source, {.styles = sheet})));
    REQUIRE(doc.blocks.size() == 5);
    CHECK(doc.blocks[1].text == "• First item");
    CHECK(doc.blocks[2].text == "◦ Second item");
    CHECK(doc.blocks[3].text == "▪ Third item");
    CHECK(doc.blocks[4].text == "3. Ordered");
    CHECK(compile(source).blocks.at(1).text == "- First item");
}

TEST_CASE("conference: mixed nested lists resume counters and resolve target margins") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = R"(ol > li > ul > li {margin-left:20pt;}
        @media (max-width:300pt) {ol > li > ul > li {margin-left:12pt;}})";
    const auto doc = decode(
        encode(compile("@article\n# Test\n3. Prepare\n   - Train\n     7) Run\n     1) Score\n"
                       "   - Evaluate\n1. Publish\n\n1. Restart",
                       {.styles = sheet})));
    REQUIRE(doc.blocks.size() == 8);
    CHECK(doc.blocks[3].text == "7) Run");
    CHECK(doc.blocks[4].text == "8) Score");
    CHECK(doc.blocks[6].text == "4. Publish");
    CHECK(doc.blocks[7].text == "1. Restart");
    for (Target target : {Target{280, 540}, Target{420, 600}}) {
        const auto result = layout(doc, target);
        int origin = -1;
        int matched = 0;
        for (const auto& line : result.pages.front()) {
            if (line.text == "3. Prepare") {
                origin = line.x;
            }
            if (line.text == "- Train" || line.text == "- Evaluate") {
                CHECK(line.x == origin + (target.width <= 300 ? 12 : 20));
                ++matched;
            }
            if (line.text == "7) Run" || line.text == "8) Score") {
                CHECK(line.x == origin + 32);
                ++matched;
            }
            if (line.text == "4. Publish") {
                CHECK(line.x == origin);
                ++matched;
            }
        }
        CHECK(origin >= 0);
        CHECK(matched == 5);
    }
    for (const auto& bad :
         {"- a\n    - b\n  - c",
          "- a\n - b\n  - c\n   - d\n    - e\n     - f\n      - g\n       - h\n        - i"}) {
        bool rejected = false;
        try {
            (void)compile(bad, {.styles = sheet});
        } catch (const std::exception& e) {
            rejected = std::string(e.what()).find("list ") != std::string::npos;
        }
        CHECK(rejected);
    }
}

TEST_CASE("conference: step references follow insertion, nested counters and PDF destinations") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = "li#measure {margin-left:19pt;}";
    for (bool insert : {false, true}) {
        std::string source = "@article\n# Test\nRepeat [#measure] after [#prepare].\n\n";
        if (insert) {
            source += "1. Inspect\n";
        }
        source += "1. Prepare {#prepare}\n   3) Measure {#measure}\n1. Report {#report}\n\nSee "
                  "[#prepare, #report].";
        const auto doc = decode(encode(compile(source, {.styles = sheet})));
        const auto& intro = doc.blocks.at(1);
        CHECK(intro.text ==
              (insert ? "Repeat Step 2.3 after Step 2." : "Repeat Step 1.3 after Step 1."));
        REQUIRE(intro.links.size() == 2);
        CHECK(intro.links.front().target == "measure");
        const auto& item = doc.blocks.at(insert ? 4 : 3);
        CHECK(item.component.anchor == "measure");
        CHECK(item.text == "3) Measure");
        CHECK(item.appearance.inset == 19);
        CHECK(doc.blocks.back().text == (insert ? "See Steps 2 and 3." : "See Steps 1 and 2."));
        const auto out = layout(doc, {420, 600});
        bool found = false;
        for (const auto& line : out.pages.front()) {
            found |= line.anchor == "measure" && line.text == "3) Measure";
        }
        CHECK(found);
        CHECK(pdf(out).find("/Dest ") != std::string::npos);
    }
    const auto zh = compile_ir("@article zh-CN\n# Test\n4. Setup {#setup}\n\nSee [#setup].");
    bool localized = false;
    for (const auto& node : zh.nodes) {
        localized |= node.tag == "ref" && node.text == "\xe6\xad\xa5\xe9\xaa\xa4 4";
    }
    CHECK(localized);
}

TEST_CASE("conference: a parent list item stays with its first child at column boundaries") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{500, 320}, 32, 2, 10});
    std::string md = "@article\n# Trial\n";
    for (int i = 0; i < 25; ++i) {
        md += "1. Lead\n";
    }
    md += "1. Prepare\n   - Sample\n   - Record\n1. Repeat\n   1) Check\n1. End";
    const auto plain = compile(md, {.styles = sheet});
    sheet.css = "li:has(> ol, > ul){break-after:avoid;} li {break-after:auto;}";
    const auto doc = decode(encode(compile(md, {.styles = sheet})));
    CHECK(doc.blocks.at(26).appearance.breaks.after == 1);
    CHECK(doc.blocks.at(27).appearance.breaks.after == 0);
    CHECK(doc.blocks.at(29).appearance.breaks.after == 1);
    auto split = [&](const Layout& out) {
        int parent_column = -1;
        int child_column = -1;
        int page = 0;
        for (const auto& lines : out.pages) {
            for (const auto& line : lines) {
                const int column = page * 2 + (line.x >= 250);
                if (line.text == "26. Prepare") {
                    parent_column = column;
                }
                if (line.text == "- Sample") {
                    child_column = column;
                }
            }
            ++page;
        }
        CHECK(parent_column >= 0);
        CHECK(child_column >= 0);
        return parent_column != child_column;
    };
    bool moved = false;
    for (int height = 230; height <= 420; height += 10) {
        auto a = plain;
        auto b = doc;
        a.profiles.front().target.height = height;
        b.profiles.front().target.height = height;
        moved |= split(layout(a, {500, height}));
        CHECK(!split(layout(b, {500, height})));
    }
    CHECK(moved);
}

TEST_CASE("conference: bibliography heading has independent CSS even without sections") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = R"(h2 {typiset-numbering:upper-roman; font-size:10pt;}
        section#intro > h2 {break-before:page; font-size:18pt;}
        h2.bibliography {margin-top:5pt;}
        @media (max-width:300pt){h2.bibliography {font-size:12pt;}})";
    for (const auto& section : {"", "## Intro {#intro}\n"}) {
        auto source = std::string("@article\n# Paper\n") + section + "See [@a].\n@ref a Example.";
        auto doc = decode(encode(compile(source, {.styles = sheet})));
        const auto& title = doc.blocks.at(doc.blocks.size() - 2);
        CHECK(title.text == "REFERENCES");
        CHECK(title.appearance.size == 10);
        CHECK(title.appearance.paragraph.margin_top == 5);
        CHECK(title.appearance.breaks.before == 0);
        CHECK(title.appearance.resolved({280, 540}).size == 12);
    }
    auto unused = compile("@article\n# Paper\nText.\n@ref a Unused.", {.styles = sheet});
    CHECK(unused.blocks.back().text == "Text.");
}

TEST_CASE("conference: user XML cannot replace the generated reference title") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = R"(h2.bibliography {font-size:12pt;}
        h2.bibliography:first-of-type {font-size:19pt;}
        document:has(> h2) > h1 {margin-top:15pt;})";
    auto doc = decode(encode(compile("@article\n# Test\n<h2 class=\"bibliography\">Overview</h2>\n"
                                     "See [@a].\n@ref a Book.",
                                     {.styles = sheet})));
    REQUIRE(doc.blocks.size() == 5);
    CHECK(doc.blocks.at(1).appearance.size == 19);
    CHECK(doc.blocks.at(3).text == "References");
    CHECK(doc.blocks.at(3).appearance.size == 12);
    auto unused = compile_ir("@article\n# Test\nText.\n@ref a Unused.", {.styles = sheet});
    for (const auto& node : unused.nodes) {
        CHECK(node.tag != "h2");
        if (node.tag == "h1") {
            CHECK(node.css.paragraph.margin_top != 15);
        }
    }
}

TEST_CASE("conference: numbered section links follow heading styles and forward targets") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = "h2{typiset-numbering:upper-roman;}h3{typiset-numbering:upper-alpha;}"
                "section#app > h2{typiset-numbering:appendix;}ref{font-weight:bold;}";
    const auto doc =
        decode(encode(compile("@article\n# Test\nSee [\xc2\xa7method], [\xc2\xa7part], [\xc2\xa7"
                              "app] and [#method].\n\n"
                              "## Start\n## Method {#method}\n### Part {#part}\n## Extra {#app}\n",
                              {.styles = sheet})));
    CHECK(doc.blocks.at(1).text == "See Section II, Section II-A, Appendix A and Method.");
    REQUIRE(doc.blocks.at(1).links.size() == 4);
    CHECK(doc.blocks.at(1).links[1].target == "part");
    CHECK(doc.blocks.at(1).links[2].target == "app");
    for (bool extra : {false, true}) {
        std::string source = "@article\n# Test\n";
        if (extra) {
            source += "## Intro\n";
        }
        source += "## Method {#method}\n### Detail {#part}\nSee [§part].";
        auto decimal = compile(source);
        CHECK(decimal.blocks.back().text == (extra ? "See Section 2.1." : "See Section 1.1."));
    }
    sheet.css = "h2{typiset-numbering:none;}";
    bool rejected = false;
    try {
        (void)compile("@article\n# Test\n## Thanks {#thanks}\nSee [§thanks].", {.styles = sheet});
    } catch (const std::exception& e) {
        rejected = std::string(e.what()).find("numbered section") != std::string::npos;
    }
    CHECK(rejected);
}

TEST_CASE("conference: grouped section links preserve order, labels and individual ranges") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = "h2{typiset-numbering:upper-roman;}section[id^=app] > "
                "h2{typiset-numbering:appendix;}ref{font-weight:bold;}";
    const auto doc = decode(encode(compile(
        "@article\n# Test\nSee [§two, §one, §two] and [§app1, §app2]. Also [§one, §app1].\n\n"
        "## First {#one}\n## Second {#two}\n## Data {#app1}\n## Proof {#app2}",
        {.styles = sheet})));
    const auto& line = doc.blocks.at(1);
    CHECK(line.text ==
          "See Sections II and I and Appendices A and B. Also Section I and Appendix A.");
    REQUIRE(line.links.size() == 6);
    CHECK(line.links.at(0).target == "two");
    CHECK(line.links.at(1).target == "one");
    CHECK(line.links.at(3).target == "app2");
    const auto& second = line.links.at(1);
    CHECK(line.text.substr(second.start, second.end - second.start) == "I");
    for (const auto& bad : {"[§one,]", "[§one, two]", "[§one, §missing]", "[§one,,§two]"}) {
        bool failed = false;
        try {
            (void)compile(std::string("@article\n# Test\n## First {#one}\n## Second {#two}\n") +
                          bad);
        } catch (const std::exception&) {
            failed = true;
        }
        CHECK(failed);
    }
    CHECK(pdf(layout(doc, {280, 540})).find("/Dest ") != std::string::npos);
}

TEST_CASE("conference: Markdown links retain labels, style and validated destinations") {
    using namespace typiset;
    Stylesheet style;
    style.css = "a[href^='https://github.com/']{font-weight:bold;}";
    auto url = "https://github.com/elite-lang/Lex/tree/" + std::string(110, 'a');
    auto source =
        "@article\n# Links\nRead [the full source of the lexical analyzer and its examples](" +
        url + ") and [paper](https://doi.org/10.1234/test(1)). See [@a].\n@ref a Example.";
    const auto doc = decode(encode(compile(source, {.styles = style})));
    const auto& block = doc.blocks.at(1);
    REQUIRE(block.links.size() == 3);
    CHECK(block.links[0].target == url);
    CHECK(block.links[1].target == "https://doi.org/10.1234/test(1)");
    CHECK(block.links[2].target == "bib:a");
    CHECK(block.appearance.spans.size() == 1);
    CHECK(block.text ==
          "Read the full source of the lexical analyzer and its examples and paper. See [1].");
    const auto out = layout(doc, {180, 420});
    int fragments = 0;
    for (const auto& page : out.pages) {
        for (const auto& line : page) {
            for (const auto& area : line.links) {
                fragments += area.target == url;
            }
        }
    }
    CHECK(fragments >= 2);
    CHECK(pdf(out).find("/S /URI") != std::string::npos);
    auto xml =
        compile(R"(<a href="https://github.com/elite-lang/Lex">Lexer</a>)", {.styles = style});
    REQUIRE(xml.blocks.front().links.size() == 1);
    CHECK(xml.blocks.front().links.front().target == "https://github.com/elite-lang/Lex");
    CHECK(xml.blocks.front().text == "Lexer");
    CHECK(xml.blocks.front().appearance.spans.size() == 1);
    for (auto bad : {"https://github.com.evil.test/a",
                     "https://github.com/a/../b",
                     "https://github.com/a?bad"}) {
        bool rejected = false;
        try {
            (void)compile(std::string("See [item](") + bad + ").");
        } catch (const std::exception&) {
            rejected = true;
        }
        CHECK(rejected);
    }
}

TEST_CASE("conference: custom internal link labels resolve to sections, tables and steps") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = "a[href^='#']{font-style:italic;}";
    auto doc = decode(encode(compile(
        "@import tables\n@article\n# Paper\nSee [our method](#method), [counts](#t) and "
        "[measurements](#step).\n\n"
        "## Method {#method}\n1. Measure {#step}\n\n@table #t Counts\n  Name|Rank\n  A|1\n\n"
        "<a href=\"#method\">Back to the method</a>",
        {.styles = sheet})));
    const auto& intro = doc.blocks.at(1);
    CHECK(intro.text == "See our method, counts and measurements.");
    REQUIRE(intro.links.size() == 3);
    CHECK(intro.links[0].target == "method");
    CHECK(intro.links[1].target == "t");
    CHECK(intro.links[2].target == "step");
    CHECK(intro.appearance.spans.size() == 3);
    REQUIRE(doc.blocks.back().links.size() == 1);
    CHECK(doc.blocks.back().links.front().target == "method");
    CHECK(doc.blocks.back().text == "Back to the method");
    CHECK(pdf(layout(doc, {280, 540})).find("/Dest ") != std::string::npos);
    for (auto bad :
         {"[see](#missing)", "[see](#)", "[see](#bad id)", "<a href=\"#missing\">see</a>"}) {
        bool rejected = false;
        try {
            (void)compile(std::string("@article\n# Test\n") + bad);
        } catch (const std::exception& e) {
            rejected = std::string(e.what()).find("unknown internal link") != std::string::npos;
        }
        CHECK(rejected);
    }
}

TEST_CASE("conference: custom byline grid spans a single body column") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{612, 792}, 72, 1, 10});
    sheet.css = "h1{margin-top:24pt;font-size:17pt;}author{typiset-author-columns:2;}";
    auto doc =
        decode(encode(compile("@article\n# Paper\n@author Alice\n@affiliation East\n"
                              "@author Bob\n@affiliation West\n@abstract Summary\n## Start\nText",
                              {.styles = sheet})));
    auto page = layout(doc, {612, 792}).pages.front();
    int alice = 0;
    int bob = 0;
    int baseline = 0;
    for (const auto& line : page) {
        if (line.text == "Paper") {
            baseline = line.y;
        }
        if (line.text == "Alice" && line.x < 306) {
            alice = line.y;
        }
        if (line.text == "Bob" && line.x > 306) {
            bob = line.y;
        }
    }
    CHECK(baseline == 113);
    CHECK(alice > baseline);
    CHECK(alice == bob);
}

TEST_CASE("conference: print abstract keeps opening space above its caption") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{612, 792}, 72, 1, 10});
    sheet.css = "abstract{typiset-label-display:block;margin-top:0;} abstract > "
                "field-label{margin-top:24pt;}";
    auto doc = decode(
        encode(compile("@article\n# Paper\n@abstract Summary\n## Start\nText", {.styles = sheet})));
    CHECK(doc.blocks.at(1).text == "Abstract");
    CHECK(doc.blocks.at(1).appearance.paragraph.margin_top == 24);
    CHECK(doc.blocks.at(2).text == "Summary");
    CHECK(doc.blocks.at(2).appearance.paragraph.margin_top == 0);
}

TEST_CASE("conference: inline math fits the requested baseline until it exceeds the strut") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{612, 792}, 72, 1, 10});
    sheet.css = "p{line-height:12pt;margin-top:0;margin-bottom:0;}";
    auto doc = compile("@article\n# Title\nFirst $x$\n\nSecond", {.styles = sheet});
    auto& formula = doc.blocks.at(1).formulas.at(0);
    formula.ascent = 1000;
    formula.descent = 200;
    auto page = layout(doc, {612, 792}).pages.front();
    CHECK(page.at(2).y - page.at(1).y == 12);
    formula.descent = 500;
    page = layout(doc, {612, 792}).pages.front();
    CHECK(page.at(2).y - page.at(1).y == 16);
}

TEST_CASE("conference: arbitrary labels, author grid and title rules compose without a preset") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{612, 792}, 72, 1, 10});
    sheet.css = R"(h1 { typiset-rule-above: 2pt; typiset-rule-above-gap: 8pt; }
        abstract { typiset-label: "Overview"; typiset-label-display: block; }
        abstract > field-label { font-size: 13pt; margin-bottom: 3pt; }
        keywords { typiset-label: "Tags — "; }
        h2 { typiset-number-suffix: period; }
        author { typiset-author-columns: 3; typiset-author-min-width: 120pt; })";
    auto doc = decode(encode(compile("@article\n# Example\n@author A\n@author B\n@author C\n"
                                     "@abstract Summary\n@keywords Data\n## Prompts\nFigure 1",
                                     {.styles = sheet})));
    CHECK(doc.blocks.at(4).text == "Overview");
    CHECK(doc.blocks.at(4).appearance.size == 13);
    CHECK(doc.blocks.at(5).text == "Summary");
    CHECK(doc.blocks.at(6).text == "Tags — Data");
    CHECK(doc.blocks.at(7).text == "1. Prompts");
    CHECK(doc.blocks.at(7).appearance.column_span == 0);
    CHECK(doc.blocks.at(8).text == "Figure 1");
    auto page = layout(doc, {612, 792}).pages.front();
    CHECK(page.front().y == 64);
    CHECK(page.at(2).y == page.at(4).y);
    CHECK(page.at(2).x < page.at(4).x);
}

TEST_CASE("conference: tagged appendix follows references and respects aligned leading") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = R"(h1{typiset-appendix-position:after-references;}
                   section.appendix > h2{typiset-numbering:appendix;}
                   aligned{line-height:24pt;})";
    auto doc = decode(encode(compile(R"(@import align
@article
# Study
See [@a].

## Proof {.appendix} {#proof}

@align
  x &= x
  x &= x

@ref a Example
)",
                                     {.styles = sheet})));
    int refs = -1;
    int proof = -1;
    std::vector<int> equations;
    auto result = layout(doc, {595, 842});
    for (const auto& line : result.pages.front()) {
        if (line.text == "References") {
            refs = line.y;
        }
        if (line.text.starts_with("Appendix A") && line.text.ends_with("Proof")) {
            proof = line.y;
        }
        if (!line.runs.empty() && line.runs.front().scale > 0) {
            equations.push_back(line.y);
        }
    }
    CHECK(refs > 0);
    CHECK(proof > refs);
    CHECK(equations.size() == 2);
    CHECK(equations.at(1) - equations.at(0) == 24);
}

TEST_CASE("conference: top panels retain separation below the final caption") {
    using namespace typiset;
    auto baseline = [](int gap) {
        Stylesheet sheet;
        sheet.pages.push_back({{612, 792}, 45, 1, 10});
        sheet.css = "panels {float:top;panel-columns:2;} panels > heading {margin-bottom:" +
                    std::to_string(gap) + "pt;}";
        auto doc = compile("@import figures\n@panels #pair Pair\n"
                           "  profile.png | #left Left\n  profile.png | #right Right\n\n"
                           "Following paragraph.",
                           {.styles = sheet, .root = TYPISET_EXAMPLES});
        const auto pages = layout(decode(encode(doc)), {612, 792});
        for (const auto& line : pages.pages.front()) {
            if (line.text == "Following paragraph.") {
                return line.y;
            }
        }
        return -1;
    };
    const auto first = baseline(16);
    CHECK(first > 0);
    CHECK(baseline(24) == first + 8);
}

TEST_CASE("conference: column-fill auto keeps short final text in the first column") {
    using namespace typiset;
    auto last_x = [](const std::string& css) {
        Stylesheet sheet;
        sheet.pages.push_back({{612, 792}, 45, 2, 10});
        sheet.css = css;
        auto doc =
            compile("@article\n# Study\n\nFirst.\n\nSecond.\n\nThird.\n\nLast.", {.styles = sheet});
        const auto pages = layout(decode(encode(doc)), {612, 792});
        for (const auto& line : pages.pages.front()) {
            if (line.text == "Last.") {
                return line.x;
            }
        }
        return -1;
    };
    const auto balanced = last_x("");
    CHECK(balanced > 306);
    CHECK(last_x("h1 {column-fill:balance;}") == balanced);
    const auto sequential = last_x("h1 {column-fill:auto;}");
    CHECK(sequential > 0);
    CHECK(sequential < 306);
}

TEST_CASE("conference: compact math leading shares clearance across successive baselines") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{612, 792}, 72, 1, 10});
    sheet.css =
        "p { line-height:12pt; margin-top:0; margin-bottom:0; typiset-math-leading:compact; }";
    auto doc =
        decode(encode(compile("@article\n# Title\nFirst $x$\n\nSecond $y$", {.styles = sheet})));
    auto& first = doc.blocks.at(1).formulas.at(0);
    auto& second = doc.blocks.at(2).formulas.at(0);
    first.descent = 400;
    second.ascent = 800;
    auto page = layout(doc, {612, 792}).pages.front();
    CHECK(page.at(2).y - page.at(1).y == 12);
    first.descent = 600;
    second.ascent = 1100;
    page = layout(doc, {612, 792}).pages.front();
    CHECK(page.at(2).y - page.at(1).y >= 17);
}
