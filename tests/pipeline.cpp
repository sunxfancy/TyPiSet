#include <fstream>
#include <filesystem>
#include <stdexcept>
#include <typiset/book.hpp>
#include <typiset/typiset.hpp>
#include <zeroerr/assert.h>
#include <zeroerr/unittest.h>
using namespace typiset;

static bool rejects(auto f) {
    try {
        f();
    } catch (const std::runtime_error&) {
        return true;
    }
    return false;
}

TEST_CASE("compile time script and binary round trip") {
    auto bytes = encode(compile("# NAME\r\nA\nB", {.script = "markdown.replace('NAME','Study')"}));
    auto doc = decode(bytes);
    CHECK(doc.blocks.size() == 2);
    CHECK(doc.blocks.at(0).text == "Study");
    CHECK(doc.blocks.at(1).text == "A B");
    CHECK(bytes.find("replace") == std::string::npos);
    CHECK(encode(doc) == bytes);
    CHECK(rejects([] { compile("text", {.script = "throw Error('stop')"}); }));
}

TEST_CASE("target overrides and fallback") {
    auto d = decode(encode(compile("@page 595 842 42 2 10\n# Title\n" + std::string(6000, 'x'))));
    auto a = layout(d, {595, 842});
    auto b = layout(d, {320, 600});
    CHECK(a.pages.at(0).at(0).x == 42);
    CHECK(b.pages.at(0).at(0).x == 26);
    CHECK(resolve(d, {595, 841}).columns == 1);
    bool right = false;
    for (auto& l : a.pages.front()) {
        if (l.x > 290) {
            right = true;
        }
    }
    CHECK(right);
    CHECK(b.pages.size() > a.pages.size());
    CHECK(pdf(a) == pdf(layout(d, {595, 842})));
}

TEST_CASE("reject malformed constraints and wire data") {
    CHECK(rejects([] { compile("@page 595 842 30 0 10\nbody"); }));
    CHECK(rejects([] { compile("@page 595 842 30 1 10\n@page 595 842 30 1 10\nbody"); }));
    auto data = encode(compile("hello"));
    bool ok = true;
    for (size_t i = 0; i < data.size(); i++) {
        if (!rejects([&] { decode(data.substr(0, i)); })) {
            ok = false;
        }
    }
    CHECK(ok);
    CHECK(rejects([&] { decode(data + "x"); }));
}

TEST_CASE("article references follow citation order and survive round trip") {
    auto a = compile("@article\n# Paper\n@author A\n@abstract Summary\n## "
                     "Results\nSee [@z], [@a], [@z].\n@ref a First\n@ref z Second");
    auto bytes = encode(a);
    CHECK(bytes.at(4) == 8);
    auto b = decode(bytes);
    CHECK(b.article);
    CHECK(b.blocks.at(3).text == "1   Results");
    CHECK(b.blocks.at(4).text == "See [1], [2], [1].");
    CHECK(b.blocks.at(6).text == "[1] Second");
    CHECK(b.blocks.at(7).text == "[2] First");
    CHECK(encode(b) == bytes);
    auto legacy = encode(compile("# Old"));
    CHECK(legacy.at(4) == 1);
    CHECK(!decode(legacy).article);
    CHECK(rejects([] { compile("@article\n# T\nSee [@unknown]"); }));
    CHECK(rejects([] { compile("@article\n# T\n@ref a X\n@ref a Y"); }));
    CHECK(rejects([] { compile("@article\n# T\n### Skip"); }));
}

TEST_CASE("article keeps a heading with its first paragraph") {
    auto doc = compile("@article\n@page 220 140 12 1 10\n# A\n@author B\n@abstract "
                       "C\n@keywords D\n## Method\nThe first sentence goes here and "
                       "should be in this column together with its heading.");
    auto l = layout(doc, {220, 140});
    CHECK(l.pages.size() == 2);
    CHECK(l.pages.at(1).front().text == "1   Method");
    CHECK(l.pages.at(1).at(1).text.starts_with("The first"));
    CHECK(l.pages.at(1).back().text == "2");
    CHECK(pdf(l).find("/Times-Bold") != std::string::npos);
}

TEST_CASE("math v3 stores geometry and rejects invalid commands") {
    Document doc;
    Block block{0, "a\x01."};
    block.formulas.push_back({0, 0, 1000, 800, 200, "x", "0 0 m 300 500 l 500 0 l h f"});
    doc.blocks.push_back(block);
    auto bytes = encode(doc);
    CHECK(bytes.at(4) == 3);
    CHECK(encode(decode(bytes)) == bytes);
    CHECK(rejects([&] { decode(bytes.substr(0, bytes.size() - 1)); }));
    bytes.back() = 'q';
    CHECK(rejects([&] { decode(bytes); }));
    auto page = layout(doc, {320, 600});
    CHECK(page.pages.at(0).at(0).runs.size() == 3);
}

TEST_CASE("native equation metrics, vector output and QuickJS API") {
    auto result = render_math(R"(\frac{1}{\sqrt{x^2+1}})", {.display = true});
    CHECK(result.formula.width > 0);
    CHECK(result.formula.ascent > 1000);
    CHECK(result.formula.descent > 0);
    CHECK(result.svg.starts_with("<svg"));
    CHECK(result.formula.paths.ends_with("f"));
    auto d = compile("See \\eqref{test}.", {.script = R"JS(
 const {render, display, inline} = typiset.math;
 const x=render("x^2");
 if(!x.svg.includes("<path") || x.width<=0)throw Error("preview");
 markdown+" "+inline("x^2")+display("x^2",{label:"test"})
 )JS"});
    CHECK(d.blocks.front().text.starts_with("See (1)."));
    auto both = compile("Eq \\eqref{tag} and \\ref{tag}.", {.script = R"JS(
 const {display} = typiset.math;
 markdown + display("x",{label:"tag"})
 )JS"});
    CHECK(both.blocks.front().text == "Eq (1) and 1.");
    auto tagged = compile(R"(Sub \ref{parta} and \eqref{parta}.

$$u=1 \tag{13a} \label{parta}$$
)")
                      .blocks.front()
                      .text;
    CHECK(tagged == "Sub 13a and (13a).");
    CHECK(d.blocks.back().formulas.at(0).number == 1);
    CHECK(encode(decode(encode(d))) == encode(d));
    CHECK(rejects([] { compile("See \\eqref{missing}"); }));
    CHECK(rejects([] { compile("$$x\\label{a}$$\n$$y\\label{a}$$"); }));
    CHECK(rejects([] { compile("$$x"); }));
    CHECK(rejects([] { compile("$\\unknownCmd$"); }));
}

TEST_CASE("native stylesheet parameter overrides and validation") {
    const auto file = std::filesystem::path("test-profile.scss");
    auto make = [&](const std::string& input) {
        std::ofstream(file) << input;
        return compile_styles(file);
    };
    auto styles = make("$u: 3pt; @page pocket {size: 320pt 600pt; margin: 9*$u; "
                       "column-count: 1; font-size: 7*$u;}");
    auto doc = decode(encode(compile("@page 320 600 10 1 10\nTest", {.styles = styles})));
    CHECK(resolve(doc, {320, 600}).margin == 27);
    CHECK(resolve(doc, {320, 600}).size == 21);
    CHECK(resolve(doc, {360, 640}).size == 12);
    CHECK(rejects([&] {
        make("@page {size: 1px 3px; margin: 2pt; font-size: 10pt; column-count: "
             "1;}");
    }));
    CHECK(rejects([&] { make("body { outline: none; }"); }));
    auto ink = make("$ink: #123; document { color: $ink; } "
                    "p { text-indent: 2 * 9pt; } p:nth-child(2) { color: black; }");
    auto colored = decode(encode(compile("First.\n\nSecond.", {.styles = ink})));
    CHECK(colored.blocks.at(0).appearance.color == 0x112233);
    CHECK(colored.blocks.at(1).appearance.color == 0);
    CHECK(colored.blocks.at(0).appearance.paragraph.first_indent == 18);
    auto page = layout(colored, {320, 600});
    CHECK(page.pages.at(0).at(0).color == 0x112233);
    CHECK(page.pages.at(0).at(0).x == resolve(colored, {320, 600}).margin + 18);
    CHECK(rejects([&] { compile("Bad", {.styles = make("p { text-indent: 101pt; }")}); }));
    CHECK(rejects([&] { make("@page {"); }));
    std::filesystem::remove(file);
}

TEST_CASE("display math splits only at complete top-level atoms") {
    auto doc = compile(R"(@page 595 842 42 1 12
@page 180 540 20 1 12
$$ P(x)=x^2+x^3+x^4+x^5+x^6+x^7+x^8+x^9+x^{10}+\frac{1+x}{2+x}\label{p} $$)");
    auto bytes = encode(doc);
    CHECK(bytes[4] == 4);
    auto decoded = decode(bytes);
    CHECK(encode(decoded) == bytes);
    auto& f = decoded.blocks.front().formulas.front();
    CHECK(f.breaks.size() == 10);
    CHECK(f.breaks.front().penalty == 0);
    CHECK(render_math("-x", {.display = true}).formula.breaks.empty());
    CHECK(render_math(R"(\frac{a+b}{c+d})", {.display = true}).formula.breaks.empty());
    CHECK(render_math(R"(\begin{pmatrix}a+b&c\\d&e\end{pmatrix})", {.display = true})
              .formula.breaks.empty());
    auto lines = [&](const Layout& layout) {
        int count = 0;
        int labels = 0;
        std::string paths;
        for (auto& page : layout.pages) {
            for (auto& l : page) {
                for (auto& run : l.runs) {
                    if (run.scale > 0) {
                        CHECK(run.scale == 0.012);
                        paths += run.content;
                        ++count;
                    } else if (run.content == "(1)") {
                        ++labels;
                    }
                }
            }
        }
        CHECK(labels == 1);
        return std::make_pair(count, paths);
    };
    auto wide = lines(layout(decoded, {595, 842}));
    auto narrow = lines(layout(decoded, {180, 540}));
    CHECK(wide.first == 1);
    CHECK(narrow.first > 1);
    CHECK(narrow.second == f.paths);
    f.breaks.front().offset = 1;
    CHECK(rejects([&] { encode(decoded); }));
    CHECK(rejects([&] { decode(bytes.substr(0, bytes.size() - 1)); }));
}

TEST_CASE("tables and captioned images stay self-contained") {
    auto doc = compile("| Variable | Value |\n| --- | --- |\n| $x$ | 7 |\n");
    CHECK(doc.blocks.at(1).formulas.size() == 1);
    Block fig{0, "Figure 1. Sample", Role::figure};
    fig.image = {2, 1, std::string(6, 'a')};
    doc.blocks.push_back(fig);
    auto bytes = encode(doc);
    CHECK(bytes.at(4) == 4);
    CHECK(encode(decode(bytes)) == bytes);
    auto result = layout(decode(bytes), {240, 180});
    bool image = false;
    for (auto& page : result.pages) {
        for (size_t i = 0; i < page.size(); ++i) {
            auto& line = page[i];
            if (!line.draw_width) {
                continue;
            }
            image = true;
            CHECK(line.draw_width == 2 * line.draw_height);
            CHECK(page.at(i + 1).text.starts_with("Figure"));
        }
    }
    CHECK(image);
    CHECK(pdf(result).find("/Subtype /Image") != std::string::npos);
    CHECK(rejects([&] { decode(bytes.substr(0, bytes.size() - 2)); }));
    CHECK(rejects([] { compile("| A | B |\n|---|---|\n|1|2|3|"); }));
    CHECK(rejects([] { compile("![image](missing.png)"); }));
}

TEST_CASE("section indices, XML, reference targets and styled inline runs") {
    Stylesheet st;
    st.css = R"(section:nth-of-type(1) > p:nth-of-type(2) { font-size: 16pt; }
 #key > heading {font-size: 18pt;}
 ref[target="key"] { font-weight: bold; }
 term {font-style:italic;}
 note[ref="unit"] > p {typiset-js: gap;}
 reference[ref="paper"] {font-size:9pt;}
 ref[target="paper"] {font-style:italic;}
 section:nth-of-type(2) > p:nth-child(2){font-size:13pt;})";
    auto bytes = encode(compile(
        R"(@article
# Title
## One {#first}
See [#key] and <term>here</term>.
@lemma #key Bound
  Text.
Second paragraph.
<note ref="unit">
Units.
</note>
## Two
See [@paper].
@ref paper A book.)",
        {.script =
             R"(typiset.style('gap', n=>({'margin-left':n.tag==='p'?'12pt':'0pt'}));markdown)",
         .styles = st}));
    auto doc = decode(bytes);
    auto& b = doc.blocks;
    CHECK(bytes[4] == 8);
    CHECK(encode(doc) == bytes);
    CHECK(b.at(2).text == "See lemma 1.1 and here.");
    CHECK(b.at(2).appearance.spans.at(0).face == 2);
    CHECK(b.at(2).appearance.spans.at(1).face == 3);
    CHECK(b.at(3).component.anchor == "key");
    CHECK(b.at(3).appearance.size == 18);
    CHECK(b.at(5).appearance.size == 16);
    CHECK(b.at(6).appearance.inset == 12);
    CHECK(b.at(8).appearance.size == 13);
    CHECK(b.at(8).appearance.spans.at(0).face == 3);
    CHECK(b.back().appearance.size == 9);
    CHECK(bytes.find("typiset.style") == std::string::npos);
    auto pages = layout(doc, {180, 540});
    std::string bold;
    for (auto& page : pages.pages) {
        for (auto& line : page) {
            for (auto& run : line.runs) {
                if (run.face == 2) {
                    bold += run.content;
                }
            }
        }
    }
    CHECK(bold.find("lemma") != std::string::npos);
    CHECK(rejects([&] { decode(bytes.substr(0, bytes.size() - 2)); }));
    b[2].appearance.spans.front().end = 999;
    CHECK(rejects([&] { encode(doc); }));
}

TEST_CASE("inline styling survives narrow line breaks and native Sass") {
    const std::filesystem::path path = "indexed.sass";
    std::ofstream(path) << "section:nth-of-type(1)\n  > p:nth-of-type(1)\n    font-size: "
                           "16pt\nref[target=long]\n  font-weight: bold\n";
    auto sheet = compile_styles(path);
    std::filesystem::remove(path);
    auto doc = decode(encode(compile("## One\nSee <ref target=\"long\"/>.\n<note ref=\"long\" "
                                     "label=\"ABCDEFGHIJKLMNOPQRSTUVWXYZ\">End</note>",
                                     {.styles = sheet})));
    CHECK(doc.blocks.size() == 3);
    CHECK(doc.blocks.at(1).appearance.size == 16);
    auto pages = layout(doc, {150, 540});
    std::string found;
    int fragments = 0;
    for (auto& page : pages.pages) {
        for (auto& line : page) {
            for (auto& run : line.runs) {
                if (run.face == 2) {
                    ++fragments;
                    found += run.content;
                }
            }
        }
    }
    CHECK(fragments > 1);
    CHECK(found == "ABCDEFGHIJKLMNOPQRSTUVWXYZ");
}

TEST_CASE("package scoping, numbering, errors") {
    auto d = compile("@set theorem label=Result\n## One\n@theorem #a\n  "
                     "A\n@lemma\n  B\n## Two\n@lemma\n  C\n@proof\n  D");
    CHECK(d.blocks.at(1).text == "Result 1.1.");
    CHECK(d.blocks.at(3).text == "Lemma 1.2.");
    CHECK(d.blocks.at(6).text == "Lemma 2.1.");
    CHECK(d.blocks.at(8).text == "Proof.");
    std::vector<PackageSource> pkg = {
        {"other.mjs", R"(export default {lemma:{parse:({body},n)=>[n.text(body)]}})"}};
    CHECK(compile("@import other\n@other.lemma\n  Yes", {.packages = pkg}).blocks.at(0).text ==
          "Yes");
    CHECK(compile("@lemma\n  No", {.packages = pkg}).blocks.at(0).text == "Lemma 1.");
    CHECK(rejects([&] { compile("@import other\n@lemma\n  No", {.packages = pkg}); }));
    CHECK(rejects([&] {
        compile("@other.lemma\n  Yes",
                {.packages = {
                     {"other.js", "export default {lemma:{parse:({body},n)=>[n.text(body)]}}"}}});
    }));
    CHECK(rejects([] { compile("@lemma #x\n  A\n@proof #x\n  B"); }));
    CHECK(rejects([] { compile("See [#missing]"); }));
    CHECK(rejects([] { compile("<note>\nA\n</other>"); }));
    CHECK(rejects([] { compile("@algorithm\n  in: samples"); }));
    CHECK(encode(compile("@algorithm\n  return x")) == encode(compile("@algorithm\n  - return x")));
    CHECK(rejects([] { compile("@set theorem unknown=x\nText"); }));
    CHECK(rejects([] {
        compile("@bad", {.script = R"(typiset.package('x',{bad:{parse:()=>['text']}});markdown)"});
    }));
}

TEST_CASE("module imports are explicit, local and alias aware") {
    auto d = compile("@import statistics as s\n@s.summary #a 2,4,6\nNext paragraph.");
    CHECK(d.blocks.at(0).component.command == "s.summary");
    CHECK(d.blocks.at(1).text == "n = 3    Mean = 4    Sample SD = 2");
    CHECK(d.blocks.at(2).text == "Median = 4    Range = 2 to 6");
    CHECK(d.blocks.at(3).text == "Next paragraph.");
    CHECK(rejects([] { compile("@s.summary 1 2"); }));
    CHECK(rejects([] { compile("@import statistics as s\n@summary 1 2"); }));
    CHECK(rejects([] { compile("@import missing\nText"); }));
    CHECK(rejects([] { compile("Text\n@import statistics"); }));
    CHECK(rejects([] { compile("@import units as s\n@import statistics as s\nText"); }));
    CHECK(rejects([] { compile("@import units\n@import units\nText"); }));
    CHECK(rejects([] { compile("@import statistics\n@summary 1,,3"); }));
    CHECK(rejects([] { compile("@import statistics\n@summary 1"); }));
}

#ifdef TYPISET_TEST_FONT
TEST_CASE("package strings follow the document locale") {
    auto d = compile("@import statistics\n@import algorithms\n@article zh-CN\n# 标题\n"
                     "@summary #a 2,4,6\n@algorithm Scan\n  in: items\n  #visit inspect(item)\n"
                     "See [#visit].",
                     {.fonts = {.regular = {TYPISET_TEST_FONT}}});
    CHECK(d.blocks.at(1).text == "样本 1");
    CHECK(d.blocks.at(2).text == "n = 3    均值 = 4    样本标准差 = 2");
    CHECK(d.blocks.at(3).text == "中位数 = 4    范围 = 2 至 6");
    CHECK(d.blocks.at(4).text == "算法 1  Scan");
    CHECK(d.blocks.at(5).text == "输入：items");
    CHECK(d.blocks.at(7).text.find("算法 1 第 1 行") != std::string::npos);
}
#endif

TEST_CASE("translation packages are scoped to imports and inherit missing strings") {
    std::vector<PackageSource> packs = {{"locale-pack.mjs", R"(export const locales = {
          ko: {Theorem: "Base", Lemma: "Inherited"},
          "ko-KR": {Theorem: "Regional"}
        })"}};
    auto doc = compile("@import locale-pack\n@locale ko-KR\n@theorem #a\n  Body\n"
                       "@lemma\n  Body\nSee [#a].",
                       {.packages = packs});
    CHECK(doc.blocks.at(0).text.find("Regional") != std::string::npos);
    CHECK(doc.blocks.at(2).text.find("Inherited") != std::string::npos);
    CHECK(doc.blocks.back().text.find("See regional 1.") != std::string::npos);
    CHECK(rejects([&] { compile("@locale ko-KR\nText", {.packages = packs}); }));
    packs = {{"bad.mjs", "export const locales = {ko: {Lemma: 1}}"}};
    CHECK(rejects([&] { compile("@import bad\nText", {.packages = packs}); }));
}

TEST_CASE("regional packs inherit built-in strings and override formatting") {
    std::vector<PackageSource> packs = {
        {"regional.mjs", R"(export const locales = {'de-AT': {Lemma: 'Regional'}};
export const localeOptions = {'de-AT': {
  aliases: ['austrian'],
  academicHeading: ref => '[' + ref + ']'
}};)"}};
    auto doc = compile("@import regional\n@article austrian\n# Title\n"
                       "@theorem\n  Body\n@lemma\n  Body",
                       {.packages = packs});
    CHECK(doc.blocks.at(1).text == "[Satz 1]");
    CHECK(doc.blocks.at(3).text == "[Regional 2]");
}

TEST_CASE("packages load on import") {
    std::vector<PackageSource> broken = {{"broken.mjs", "throw Error('unused')"}};
    CHECK(compile("Text", {.packages = broken}).blocks.at(0).text == "Text");
    CHECK(rejects([&] { compile("@import broken\nText", {.packages = broken}); }));
    std::vector<PackageSource> styled = {
        {"hooky.mjs",
         R"(export const styles = {paint(){return {'margin-left':'12pt'};}};
export default {note:{parse:({title},n)=>[n.text(title)]}})"}};
    Stylesheet sheet;
    sheet.css = "p { typiset-js: paint; }";
    CHECK(rejects([&] { compile("Plain.", {.styles = sheet, .packages = styled}); }));
    auto painted = compile("@import hooky\nPlain.", {.styles = sheet, .packages = styled});
    CHECK(painted.blocks.at(0).appearance.inset == 12);
}

TEST_CASE("custom module boundaries are explicit") {
    std::vector<PackageSource> pkg = {{"demo.mjs", R"(export default {raw:{
 document:true,parse:({form,body},n)=>[n.text(form+' '+body.trim().replaceAll('\n','|'))]
 }})"}};
    auto read = [&](const std::string& source) {
        return compile("@import demo\n" + source, {.packages = pkg});
    };
    auto d = read(":::raw\n@import statistics\n## Data\n:::\nTail");
    CHECK(d.blocks.at(0).text == "fence @import statistics|## Data");
    CHECK(d.blocks.at(1).text == "Tail");
    CHECK(read("@raw\n  first\n  second\nDone").blocks.at(0).text == "indent first|second");
    CHECK(read("@document raw\n# Title\n@unknown").blocks.at(0).text ==
          "document # Title|@unknown");
    CHECK(rejects([&] { read(":::raw\nmissing"); }));
    CHECK(rejects([&] { read("Text\n@document raw\nbad"); }));
    CHECK(rejects([] { compile("@document theorem\nNo"); }));
}

TEST_CASE("chemistry and unit DSLs validate and typeset") {
    auto d = compile("@import chemistry\n@import units\n@reaction Ca(OH)2 + 2HCl "
                     "-> CaCl2 + 2H2O\n@convert 72 km/h -> m/s");
    CHECK(d.blocks.at(1).formulas.at(0).tex.find("_{2}") != std::string::npos);
    CHECK(d.blocks.at(3).formulas.at(0).tex.find("=20") != std::string::npos);
    CHECK(rejects([] { compile("@import chemistry\n@reaction H2 + O2 -> H2O"); }));
    CHECK(rejects([] { compile("@import chemistry\n@reaction Xz -> Xz"); }));
    CHECK(rejects([] { compile("@import units\n@convert 1 m -> s"); }));
    CHECK(rejects([] { compile("@import units\n@convert 2 bad -> m"); }));
    CHECK(rejects([] { compile("@import units\n@convert 1 m//s -> m/s"); }));
}

TEST_CASE("tables feed vector charts and survive portable decoding") {
    auto doc = compile("@import tables\n@import charts as plot\n@table #t Values\n  "
                       "Size\tScore\n  A\t-2\n  B\t6\n@plot.bars Data\n  from #t: Size "
                       "-> Score\n@plot.line Trend\n  A: -2\n  B: 6\nSee [#t].");
    auto bytes = encode(doc);
    CHECK(bytes[4] == 8);
    auto d = decode(bytes);
    CHECK(encode(d) == bytes);
    CHECK(d.blocks.at(1).role == Role::table_head);
    CHECK(d.blocks.at(3).role == Role::table_row);
    CHECK(d.blocks.at(5).component.style == NodeStyle::drawing);
    CHECK(d.blocks.at(5).text.find("fill ") != std::string::npos);
    CHECK(d.blocks.at(6).text == "Chart 2. Trend");
    CHECK(d.blocks.at(8).text == "See Table 1.");
    auto rendered = pdf(layout(d, {280, 540}));
    CHECK(rendered.find("(-2)") != std::string::npos);
    CHECK(rendered.find(" re f") != std::string::npos);
    CHECK(rendered.find("/Subtype /Image") == std::string::npos);
    bytes[4] = 5;
    CHECK(rejects([&] { decode(bytes); }));
    d.blocks.at(5).text = "10 10|bad 1 2 3 4";
    CHECK(rejects([&] { encode(d); }));
    CHECK(rejects([] { compile("@import tables\n@table\n  x,y\n  1,2,3"); }));
    CHECK(rejects([] { compile("@import charts\n@bars\n  from #unknown: x -> y"); }));
    CHECK(rejects([] { compile("@import charts\n@bars\n  x: NaN"); }));
    CHECK(rejects([] { compile("@import charts\n@line\n  x: 1"); }));
}

TEST_CASE("algorithm indentation and branching flow") {
    auto doc = compile("@import algorithms\n@import flow\n@algorithm Pick\n  in: "
                       "x\n  if x\n    // valid\n    return x\n@flow Route\n  A "
                       "-> B?\n  B? -> Yes: C -> End\n  B? -> No: D -> End");
    CHECK(doc.blocks.at(3).component.style == NodeStyle::emphasis);
    CHECK(doc.blocks.at(4).text == "2.  return x");
    CHECK(doc.blocks.at(4).component.indent == 2);
    CHECK(doc.blocks.back().text.find("diamond ") != std::string::npos);
    CHECK(pdf(layout(decode(encode(doc)), {280, 540})).find("(Yes)") != std::string::npos);
    CHECK(rejects([] { compile("@algorithm\n  a\n      b"); }));
    CHECK(rejects([] { compile("@import flow\n@flow\n  A -> B -> A"); }));
    CHECK(rejects([] { compile("@import flow\n@flow\n  A -> "); }));
}

TEST_CASE("merged data cells form rectangles and feed charts") {
    auto table = [](const std::string& rows) {
        return compile("@import tables\n@import charts\n@table #t Results\n"
                       "  widths: auto,*,*\n  Name|A|B\n  " +
                       rows);
    };
    auto d = table("Shared|>|10\n  ---\n  ^|^|20\n  Last|3|>\n@bars\n  from #t: Name -> B");
    CHECK(d.blocks.at(2).component.grid == "span");
    auto bytes = encode(d);
    CHECK(encode(decode(bytes)) == bytes);
    auto pages = layout(decode(bytes), {280, 540});
    int names = 0;
    for (const auto& page : pages.pages) {
        for (const auto& line : page) {
            names += line.text == "Shared";
            CHECK(line.text != ">");
        }
    }
    CHECK(names >= 1);
    CHECK(rejects([&] { table(">|A|B"); }));
    CHECK(rejects([&] { table("A|>|B\n  ^|X|2"); }));
    CHECK(rejects([&] { table("A|>|B\n  ^|^|2\n  X|^|3"); }));
    CHECK(rejects([&] { table("A|B|C\n  ^|>|2"); }));
    CHECK(rejects([&] { table("A||>"); }));
}

TEST_CASE("custom continuation labels survive grouped table pagination") {
    std::string src = "@import tables\n@table #runs Runs\n  continued: More trials\n"
                      "  widths: auto,*\n  groups: Results|>\n  Run|Score\n";
    for (int i = 0; i < 60; ++i) {
        src += "  R" + std::to_string(i) + "|10\n";
    }
    auto bytes = encode(compile(src));
    auto doc = decode(bytes);
    CHECK(encode(doc) == bytes);
    auto pages = layout(doc, {280, 260});
    CHECK(pages.pages.size() > 2);
    for (size_t i = 0; i < pages.pages.size(); ++i) {
        int labels = 0;
        for (const auto& line : pages.pages[i]) {
            labels += line.text == "More trials";
            CHECK(line.text != "(continued)");
        }
        CHECK(labels == int(i > 0));
    }
    CHECK(rejects([] { compile("@import tables\n@table\n  continued:\n  A|B\n  a|b"); }));
    CHECK(rejects([] { compile("@import tables\n@table\n  continued: [#x]\n  A|B\n  a|b"); }));
}

TEST_CASE("directed circuit components use node order and unique junction marks") {
    auto circuit = [](const std::string& rows) {
        return compile("@import circuit\n@circuit\n  " + rows);
    };
    auto d = circuit("A -- D1 Si -- B\n  A -- V1 5V -- GND\n  B -- reverse D2 Si -- GND");
    const auto& ops = d.blocks.at(1).text;
    CHECK(ops.find("line 220 36 220 56") != std::string::npos);
    CHECK(ops.find("line 58 78 58 86") != std::string::npos);
    CHECK(ops.find("line 354 79 374 79") != std::string::npos);
    CHECK(ops.find("fill 56 44 60 48") == ops.rfind("fill 56 44 60 48"));
    CHECK(ops.find("fill 56 44 60 48") != std::string::npos);
    auto bytes = encode(d);
    CHECK(encode(decode(bytes)) == bytes);
    auto rev = circuit("A -- reverse V1 5V -- B\n  A -- D1 Si -- GND");
    CHECK(rev.blocks.at(1).text.find("line 217 42 217 50") != std::string::npos);
    CHECK(rev.blocks.at(1).text.find("line 48 97 68 97") != std::string::npos);
    CHECK(circuit("A -- reverse D1 Si -- B").blocks.at(1).text.find("line 202 36 202 56") !=
          std::string::npos);
    CHECK(rejects([&] { circuit("A -- reverse R1 10 -- B"); }));
    CHECK(rejects([&] { circuit("A -- D1 Si -- B\n  B -- reverse D1 Ge -- GND"); }));
    CHECK(circuit("A -- V1 -- GND").blocks.at(1).text.find("V1") != std::string::npos);
}

TEST_CASE("circuit rail, shunts and component diagnostics") {
    auto d = compile("@import circuit\n@circuit #filter Low pass\n  A -- L1 1mH "
                     "-- B -- R1 1k -- C\n  C -- C1 1nF -- GND");
    CHECK(d.blocks.at(0).component.anchor == "filter");
    auto& drawing = d.blocks.at(1);
    CHECK(drawing.component.style == NodeStyle::drawing);
    CHECK(drawing.text.find("C1 1nF") != std::string::npos);
    CHECK(compile("@import circuit\n@circuit A -- R 1k -- GND").blocks.size() == 2);
    CHECK(rejects([] { compile("@import circuit\n@circuit A -- X1 5 -- B"); }));
    CHECK(rejects([] { compile("@import circuit\n@circuit A -- R1 1 -- B -- R1 2 -- C"); }));
    CHECK(rejects(
        [] { compile("@import circuit\n@circuit\n  A -- R 10 -- B\n  Z -- C 12 -- GND"); }));
}

TEST_CASE("four-state timing transitions and dense portable drawings") {
    auto trace = [](const std::string& rows) {
        return compile("@import sequence\n@timing\n  " + rows);
    };
    auto d = trace("Bus: 0x z1");
    const auto& ops = d.blocks.at(1).text;
    CHECK(ops.find("line 154 28 234 45|line 154 45 234 28") != std::string::npos);
    CHECK(ops.find("line 234 37 314 37") != std::string::npos);
    CHECK(ops.find("line 314 37 314 28") != std::string::npos);
    CHECK(ops == trace("Bus: 0XZ1").blocks.at(1).text);
    std::string rows;
    for (int i = 0; i < 14; ++i) {
        rows += "D" + std::to_string(i) + ": ZXZXZXZXZXZXZXZX\n  ";
    }
    auto bytes = encode(trace(rows));
    CHECK(encode(decode(bytes)) == bytes);
    CHECK(rejects([&] { trace("A: 01Y0"); }));
    CHECK(rejects([&] { trace("A: XZ\n  B: Z"); }));
    CHECK(rejects([&] { trace("A: XZ\n  A: 10"); }));
    CHECK(rejects([&] { trace("A: XZXZXZXZXZXZXZXZX"); }));
}

TEST_CASE("messages, replies and equal length waveforms") {
    auto d = compile("@import sequence as s\n@s.sequence API\n  User -> App: read\n  "
                     "App --> User: ok\n@s.timing Bus\n  A: 01 10\n  B: 0011");
    CHECK(d.blocks.at(1).text.find("read") != std::string::npos);
    CHECK(d.blocks.at(3).text.find("line 154 45 154 28") != std::string::npos);
    CHECK(rejects([] { compile("@import sequence\n@timing\n  A: 10\n  B: 0"); }));
    auto sequence = [](const std::string& body) {
        return compile("@import sequence\n@sequence\n  " + body);
    };
    auto loop = sequence("A -> A: retry");
    CHECK(loop.blocks.at(1).text.find("line 200 61 260 61") != std::string::npos);
    auto calls = sequence("A => B: read\n  B => B: parse\n  return: key\n  "
                          "B => C: find\n  return: value\n  return: done");
    const auto& ink = calls.blocks.at(1).text;
    CHECK(ink.find("box 195 61 205 267") != std::string::npos);
    CHECK(ink.find("box 200 113 210 147") != std::string::npos);
    CHECK(ink.find("box 353 199 363 233") != std::string::npos);
    CHECK(ink.find("line 353 233 346 233") != std::string::npos);
    auto bytes = encode(calls);
    CHECK(encode(decode(bytes)) == bytes);
    CHECK(rejects([&] { sequence("return: none"); }));
    CHECK(rejects([&] { sequence("A => B: open"); }));
    CHECK(rejects([&] { sequence("A => B: read\n  A => C: parallel\n  return: x\n  return: y"); }));
    CHECK(rejects([&] { sequence("A => B: read\n  return:"); }));
}

TEST_CASE("gantt milestones and explicit joins across New Year") {
    auto plan = [](const std::string& rows) {
        return compile("@import gantt\n@gantt\n  start 2025-12-30\n  " + rows);
    };
    auto doc = plan("A: 2d\n  B: 1d at 2025-12-30\n  Gate: milestone after A, B\n  "
                    "C: 2d after Gate");
    const auto& ops = doc.blocks.at(1).text;
    CHECK(ops.find("text 244 10 42 2026") != std::string::npos);
    CHECK(ops.find("text 244 26 42 01-01") != std::string::npos);
    CHECK(ops.find("diamond 237 100 251 114") != std::string::npos);
    CHECK(ops.find("line 177 93 244 93") != std::string::npos);
    CHECK(ops.find("arrow 244 93 244 100") != std::string::npos);
    CHECK(ops.find("fill 244 127 378 141") != std::string::npos);
    auto bytes = encode(doc);
    CHECK(encode(decode(bytes)) == bytes);
    CHECK(plan("Launch: milestone").blocks.at(1).text.find("diamond 103") != std::string::npos);
    CHECK(rejects([&] { plan("A: 1d\n  B: milestone after A, A"); }));
    CHECK(rejects([&] { plan("A: milestone after Missing"); }));
    CHECK(rejects([&] { plan("A: milestone at 2025-12-29"); }));
}

TEST_CASE("gantt dependencies and calendar boundaries") {
    auto d = compile("@import gantt\n@gantt Plan\n  start 2024-02-28\n  A: 1d\n  "
                     "B: 3d\n  C: 1d after A\n  D: 2d after B, C");
    auto& s = d.blocks.at(1).text;
    CHECK(s.find("02-29") != std::string::npos);
    CHECK(s.find("fill 289 111 378 125") != std::string::npos);
    CHECK(rejects([] { compile("@import gantt\n@gantt\n  start 2025-02-29\n  A: 1d"); }));
    CHECK(rejects([] { compile("@import gantt\n@gantt\n  A: 1d after B"); }));
    CHECK(rejects([] { compile("@import gantt\n@gantt\n  A: 0d"); }));
}

TEST_CASE("plot breaks isolate jumps, holes and tangent poles") {
    auto graph = [](const std::string& body) {
        return compile("@import plot\n@plot\n  x: -1..1\n  " + body).blocks.at(1).text;
    };
    auto jump = graph("y: -10..10\n  (x-0.003)/abs(x-0.003)");
    CHECK(jump.find(" 115 ") != std::string::npos);
    CHECK(jump.find(" 101 ") != std::string::npos);
    CHECK(jump.find(" 115 216 101") == std::string::npos);
    auto hole = graph("y: -1..1\n  0.5\n  exclude: 0");
    CHECK(hole.find(" 212 71|") != std::string::npos);
    CHECK(hole.find("|line 216 71 ") != std::string::npos);
    auto tangent = graph("tan(pi*x)");
    CHECK(tangent.find("e+16") == std::string::npos);
    CHECK(rejects([&] { graph("exclude: 0\n  x"); }));
    CHECK(rejects([&] { graph("x\n  exclude: 0, 0"); }));
    CHECK(rejects([&] { graph("x\n  exclude: 2"); }));
    CHECK(rejects([&] { graph("x\n  exclude: 0,"); }));
    CHECK(rejects([&] { graph("x\n  exclude: x"); }));
}

TEST_CASE("function grammar, precedence, poles and portable rendering") {
    auto d = compile("@import plot\n@plot Response\n  x: -pi..pi\n  y: -1..1\n  "
                     "sin(x)\n  cos(x)");
    auto bytes = encode(d);
    CHECK(encode(decode(bytes)) == bytes);
    CHECK(pdf(layout(decode(bytes), {280, 540})).find("cos") != std::string::npos);
    CHECK(compile("@import plot\n@plot -x^2").blocks.at(1).text.find("-25") != std::string::npos);
    auto pole = compile("@import plot\n@plot\n  x: -1..1\n  y: -5..5\n  1/x");
    CHECK(pole.blocks.at(1).text.find("1/x") != std::string::npos);
    CHECK(rejects([] { compile("@import plot\n@plot globalThis.eval(1)"); }));
    CHECK(rejects([] { compile("@import plot\n@plot\n  x: 2..1\n  x"); }));
    CHECK(rejects([] { compile("@import plot\n@plot sqrt(-1)"); }));
    CHECK(rejects([] { compile("@import plot\n@plot 2x"); }));
}

TEST_CASE("only occupied namespaces conflict with aliases") {
    CHECK(rejects([] { compile("@import charts as plot\n@import plot\nText"); }));
    CHECK(rejects([] { compile("@import plot\n@import charts as plot\nText"); }));
    CHECK(compile("@import charts as plot\n@import plot as "
                  "functions\n@functions.plot x")
              .blocks.size() == 2);
}

TEST_CASE("code listings keep source literal through article and math passes") {
    auto d = compile(R"(@import listings
@article
# Literal
:::code #example Program
@import fake
  <a>$x [#missing] [@missing] \eqref{missing}</a>

end
:::
See [#example].)");
    auto bytes = encode(d);
    CHECK(bytes[4] == 8);
    CHECK(d.blocks.at(3).text == R"(2    <a>$x [#missing] [@missing] \eqref{missing}</a>)");
    CHECK(d.blocks.at(4).text == "3  ");
    CHECK(d.blocks.back().text == "See Listing 1.");
    auto pages = layout(decode(bytes), {180, 540});
    int count = 0;
    for (auto& page : pages.pages) {
        for (auto& line : page) {
            if (line.face == Face::mono) {
                count++;
            }
        }
    }
    CHECK(count > 4);
    bytes[4] = 6;
    CHECK(rejects([&] { decode(bytes); }));
}

TEST_CASE("boldkeywords listings mark loop and halt for bold export") {
    auto d = compile(R"(@import listings
@article
# T
@language Tiny keywords=loop,halt
:::code [language=Tiny style=boldkeywords]
loop halt start
:::)");
    const Block* row = nullptr;
    for (const auto& b : d.blocks) {
        if (b.component.style == NodeStyle::code && b.text.find("loop") != std::string::npos &&
            b.text.find("halt") != std::string::npos) {
            row = &b;
        }
    }
    REQUIRE(row);
    bool loop_bold = false;
    bool halt_bold = false;
    bool start_plain = true;
    for (const auto& span : row->appearance.spans) {
        const auto word = row->text.substr(span.start, span.end - span.start);
        if (word == "loop" && span.face == 2) {
            loop_bold = true;
        }
        if (word == "halt" && span.face == 2) {
            halt_bold = true;
        }
        if (word == "start" && span.start < row->text.size()) {
            start_plain = false;
        }
    }
    CHECK(loop_bold);
    CHECK(halt_bold);
    CHECK(start_plain);
    auto pages = layout(decode(encode(d)), {595, 842});
    bool layout_bold = false;
    bool styled_mono = true;
    for (const auto& page : pages.pages) {
        for (const auto& line : page) {
            for (const auto& run : line.runs) {
                if (run.content == "loop" || run.content == "halt") {
                    if (run.face == int(Face::bold)) {
                        layout_bold = true;
                    }
                    if (run.font >= 0) {
                        styled_mono = false;
                    }
                }
            }
        }
    }
    CHECK(layout_bold);
    CHECK(styled_mono);
}

TEST_CASE("framed listings with showspaces use shaped mono lines") {
    auto d = compile(R"(@import listings
@article
# T
:::code [language=python style=boxed frame=single showspaces=true emph=add]
def add(a, b):
    return a + b
:::)");
    const auto pages = layout(decode(encode(d)), {700, 900});
    bool framed = false;
    for (const auto& page : pages.pages) {
        for (const auto& line : page) {
            if (line.text.size() >= 4 && line.text.front() == '|' &&
                line.text.find("def") != std::string::npos) {
                framed = true;
                CHECK(line.runs.size() > 1);
                for (const auto& run : line.runs) {
                    if (run.content.find("add") != std::string::npos) {
                        CHECK(run.face == int(Face::bold));
                    }
                }
            }
        }
    }
    CHECK(framed);
}

TEST_CASE("framed listing lines align their right bars") {
    auto d = compile(R"(@import listings
@article
# T
:::code #frame [language=python style=boxed frame=single xleftmargin=18 escape=@@ emph=add showspaces=true]
def add(a, b):
    @@Shown as surrounding text.@@
    return a + b
:::)");
    const auto pages = layout(decode(encode(d)), {700, 900});
    auto line_end = [](const Line& line) {
        double end = 0;
        for (const auto& run : line.runs) {
            if (run.scale != 0 || run.advance <= 0) {
                continue;
            }
            end = std::max(end, run.offset + run.advance * line.size / 1000.0);
        }
        return line.x + end;
    };
    std::vector<double> rights;
    for (const auto& page : pages.pages) {
        for (const auto& line : page) {
            if (line.draw_width || line.text.size() < 4 || line.text.front() != '|' ||
                line.text[1] != ' ') {
                continue;
            }
            rights.push_back(line_end(line));
        }
    }
    std::vector<std::vector<double>> groups;
    std::vector<double> group;
    auto flush = [&] {
        if (group.size() >= 2) {
            groups.push_back(std::move(group));
        }
        group.clear();
    };
    auto is_framed = [](const Line& line) {
        if (line.draw_width) {
            return false;
        }
        if (line.text.size() >= 2 && line.text[0] == '|' && line.text[1] == ' ') {
            return true;
        }
        return !line.runs.empty() && line.runs.front().content.size() >= 2 &&
               line.runs.front().content[0] == '|' && line.runs.front().content[1] == ' ';
    };
    for (const auto& page : pages.pages) {
        for (const auto& line : page) {
            if (!is_framed(line)) {
                flush();
                continue;
            }
            group.push_back(line_end(line));
        }
        flush();
    }
    REQUIRE(!groups.empty());
    for (const auto& page : pages.pages) {
        for (const auto& line : page) {
            if (!is_framed(line) || line.runs.empty()) {
                continue;
            }
            const auto& tail = line.runs.back().content;
            CHECK((tail == " |" || tail == "|"));
        }
    }
    for (const auto& bars : groups) {
        for (double right : bars) {
            CHECK(std::abs(right - bars.front()) < 1.0);
        }
    }
}

TEST_CASE("listing emph identifiers stay bold in framed listings") {
    auto d = compile(R"(@import listings
@article
# T
:::code [language=python emph=add style=boxed frame=single]
def add(a, b):
    return a + b
:::)");
    const Block* row = nullptr;
    for (const auto& b : d.blocks) {
        if (b.component.style == NodeStyle::code && b.text.find("add") != std::string::npos) {
            row = &b;
        }
    }
    REQUIRE(row);
    bool add_bold = false;
    for (const auto& span : row->appearance.spans) {
        if (row->text.substr(span.start, span.end - span.start) == "add" && span.face == 2) {
            add_bold = true;
        }
    }
    CHECK(add_bold);
    auto pages = layout(decode(encode(d)), {700, 900});
    bool layout_bold = false;
    for (const auto& page : pages.pages) {
        for (const auto& line : page) {
            for (const auto& run : line.runs) {
                if (run.content == "add" && run.face == int(Face::bold)) {
                    layout_bold = true;
                }
            }
        }
    }
    CHECK(layout_bold);
}

TEST_CASE("forward and backward links include styled spans and bibliography "
          "anchors") {
    auto doc = compile("@article\n# Links\n## First {#sec}\nSee [#later] and "
                       "[@work].\n@theorem #later\n  See [#sec].\n@ref work Paper.");
    auto d = decode(encode(doc));
    CHECK(d.blocks.at(1).component.anchor == "sec");
    CHECK(d.blocks.at(2).links.at(0).target == "later");
    CHECK(d.blocks.at(2).links.at(1).target == "bib:work");
    CHECK(d.blocks.at(4).links.at(0).target == "sec");
    CHECK(d.blocks.back().component.anchor == "bib:work");
    auto bytes = pdf(layout(d, {200, 250}));
    CHECK(bytes.find("/Link") != std::string::npos);
}

TEST_CASE("grouped title references preserve numeric suffixes and author order") {
    auto d = compile("See [#c, #a, #b, #c].\n## Trial 1 {#a}\nA\n## Trial 2 {#b}\nB\n"
                     "## Trial 3 {#c}\nC");
    const auto& ref = d.blocks.at(0);
    CHECK(ref.text == "See Trial 3, Trial 1, and Trial 2.");
    CHECK(ref.links.size() == 3);
    CHECK(ref.links.at(0).target == "c");
    CHECK(ref.links.at(1).target == "a");
    CHECK(ref.links.at(2).target == "b");
    auto xml = compile("See [#a, #b].\n<note id=\"a\">Version 1</note>\n"
                       "<note id=\"b\">Version 2</note>");
    CHECK(xml.blocks.at(0).text == "See Version 1 and Version 2.");
#ifdef TYPISET_TEST_FONT
    auto zh = compile("@article zh-CN\n# Study\nSee [#b, #a].\n## Trial 1 {#a}\nA\n"
                      "## Trial 2 {#b}\nB",
                      {.fonts = {.regular = {TYPISET_TEST_FONT}}});
    CHECK(zh.blocks.at(1).text == "See Trial 2\u3001Trial 1.");
    CHECK(zh.blocks.at(1).links.size() == 2);
#endif
    auto bytes = encode(d);
    CHECK(encode(decode(bytes)) == bytes);
}

TEST_CASE("grouped references retain visible link endpoints") {
    auto d = compile("## Test\nSee [#c, #b, #a, #d, #b].\n@theorem #a\n  "
                     "A\n@theorem #b\n  B\n@theorem #c\n  C\n@lemma #d\n  D");
    auto& b = d.blocks.at(1);
    CHECK(b.text == "See Theorems 1.1-1.3 and Lemma 1.4.");
    CHECK(b.links.size() == 3);
    CHECK(b.links.at(0).target == "a");
    CHECK(b.links.at(1).target == "c");
    CHECK(b.links.at(2).target == "d");
    CHECK(rejects([] { compile("[#a, #b]\n@lemma #a\n  Text"); }));
}

TEST_CASE("BibTeX inputs are data and only cited records appear") {
    PackageSource bib{"paper.bib",
                      R"(@book{a,author={Doe, Jane},title={A {Nested} Title},year=1984}
 @article{b,author="R. Roe",title="Unused",year="1999"})",
                      typiset::PackageKind::bibliography};
    auto d = compile("@article\n# Test\nSee [@a] twice [@a].", {.packages = {bib}});
    CHECK(d.blocks.at(1).text == "See [1] twice [1].");
    CHECK(d.blocks.at(1).links.at(1).target == "bib:a");
    CHECK(d.blocks.back().text.find("A Nested Title") != std::string::npos);
    CHECK(encode(d).find("Unused") == std::string::npos);
    CHECK(rejects([&] { compile("@article\n# Test", {.packages = {bib, bib}}); }));
    auto incomplete = compile(
        "@article\n# T\nSee [@bad].",
        {.packages = {{"bad.bib", "@book{bad,title={No year}}", PackageKind::bibliography}}});
    CHECK(incomplete.blocks.back().text.find("n.d.") != std::string::npos);
}

TEST_CASE("author-year narrative and parenthetical forms") {
    PackageSource bib{"work.bib",
                      "@book{a,author={Knuth, Donald E.},title={A test},year=1984}",
                      typiset::PackageKind::bibliography};
    auto d = compile("@article\n@cite-style author-year\n# Title\n[+@a] wrote a test [@a].",
                     {.packages = {bib}});
    CHECK(d.blocks.at(1).text == "Knuth (1984) wrote a test (Knuth, 1984).");
    CHECK(d.blocks.at(1).links.size() == 2);
    CHECK(!d.blocks.back().text.starts_with("[1]"));
    CHECK(rejects([&] { compile("@article\n# Title\n[+@a]", {.packages = {bib}}); }));
    CHECK(rejects([] { compile("@article\n@cite-style author-year\n# T\nSee [@unknown]"); }));
}

TEST_CASE("relative figures, shared counters, cropped panels and reflow") {
    const std::filesystem::path root = TYPISET_EXAMPLES;
    auto d = compile(R"(@import figures
@page 595 842 50 1 12
@page 280 540 20 1 11
![Full](profile.png)
@figure #peak Peak
  profile.png | width=50% | crop=210,0,420,248 | caption=top
@panels #pair Halves
  profile.png | #left Left | crop=0,0,420,248
  profile.png | #right Right | crop=420,0,420,248
Compare [#left] to [#right].)",
                     {.root = root});
    auto bytes = encode(d);
    CHECK(bytes.at(4) == 9);
    CHECK(encode(decode(bytes)) == bytes);
    CHECK(d.blocks.at(1).text == "Figure 2. Peak");
    CHECK(d.blocks.at(1).image.width == 420);
    CHECK(d.blocks.at(1).component.caption_top == 1);
    CHECK(d.blocks.at(3).image.rgb != d.blocks.at(4).image.rgb);
    CHECK(d.blocks.back().text == "Compare Figure 3a to Figure 3b.");
    for (auto target : {Target{595, 842}, Target{280, 540}}) {
        int left = -1;
        int right = -1;
        int images = 0;
        auto pages = layout(d, target);
        for (auto& page : pages.pages) {
            for (auto& line : page) {
                if (line.anchor == "left") {
                    left = line.x;
                }
                if (line.anchor == "right") {
                    right = line.x;
                }
                if (line.draw_width && ++images == 2) {
                    CHECK(line.draw_width == (target.width == 595 ? 247 : 120));
                }
            }
        }
        CHECK(images == 4);
        CHECK(left >= 0);
        CHECK(right >= 0);
        if (target.width == 595) {
            CHECK(left < right);
        } else {
            CHECK(left == right);
        }
        CHECK(pdf(pages).find("/Subtype /Link") != std::string::npos);
    }
    CHECK(rejects([&] {
        compile("@import figures\n@figure\n  profile.png | crop=800,0,100,100", {.root = root});
    }));
    CHECK(rejects(
        [&] { compile("@import figures\n@figure\n  profile.png | width=101%", {.root = root}); }));
    d.blocks.at(4).component.panel_index = 1;
    CHECK(rejects([&] { encode(d); }));
}

TEST_CASE("weighted grids and block-spanning rows repeat headers without "
          "losing data") {
    std::string text = "@import tables\n@page 280 260 20 1 11\n@table Grid\n  "
                       "widths: 70,*,2*\n  Worker|Size|Result\n";
    for (int i = 0; i < 24; i++) {
        text += "  W" + std::to_string(i) + "|1|3\n  ---\n  ^|2|4\n";
    }
    auto d = compile(text);
    CHECK(d.blocks.at(1).component.grid == "70,*,2*");
    CHECK(d.blocks.at(3).component.grid == "rule");
    auto pages = layout(decode(encode(d)), {280, 260});
    CHECK(pages.pages.size() >= 3);
    int workers = 0;
    for (size_t i = 0; i < pages.pages.size(); ++i) {
        int headers = 0;
        int labels = 0;
        int first = 0;
        int second = 0;
        for (auto& line : pages.pages[i]) {
            headers += line.text == "Worker";
            labels += line.text == "(continued)";
            first += line.text == "1" && line.face == Face::roman && line.size == 10;
            second += line.text == "2" && line.face == Face::roman && line.size == 10;
            workers += line.text.starts_with("W") && line.text != "Worker";
        }
        CHECK(headers == 1);
        CHECK(labels == int(i > 0));
        CHECK(first == second);
    }
    CHECK(workers == 24);
    CHECK(rejects([] { compile("@import tables\n@table\n  widths: 40,*\n  a|b|c\n  1|2|3"); }));
    CHECK(rejects([] { compile("@import tables\n@table\n  a|b\n  ^|2"); }));
    CHECK(rejects([] {
        layout(compile("@import tables\n@table\n  widths: 900,*\n  a|b\n  1|2"), {280, 540});
    }));
}

TEST_CASE("aligned numbers move below a full-width formula without detaching") {
    auto doc = compile("@import align\n@align\n  #wide x &= a+b+c+d+e+f+g+h+i+j+k+l+m+n");
    const auto& operands = doc.blocks.back().formulas;
    const int size = 12;
    const int natural = (operands.at(0).width + operands.at(1).width + 320) * size / 1000;
    for (int extra : {6, 60, -60}) {
        const Target target{natural + extra + 40, 540};
        doc.profiles = {{target, 20, 1, size}};
        auto pages = layout(doc, target);
        int formula = -1;
        int tag = -1;
        int rows = 0;
        int labels = 0;
        for (const auto& line : pages.pages.at(0)) {
            if (line.anchor == "wide") {
                formula = line.y;
            }
            if (!line.runs.empty() && line.runs.front().scale > 0) {
                ++rows;
            }
            for (const auto& run : line.runs) {
                if (run.scale == 0 && run.content == "(1)") {
                    ++labels;
                    tag = line.y;
                }
            }
        }
        CHECK(formula > 0);
        CHECK(labels == 1);
        if (extra < 0) {
            CHECK(rows > 1);
        } else {
            CHECK(rows == 1);
            if (extra == 6) {
                CHECK(tag >= formula + size);
            } else {
                CHECK(tag == formula);
            }
        }
    }
}

TEST_CASE("leading alignment points share the left edge without an empty formula") {
    auto doc = compile("@import align\nSee [#u] and [#v].\n@align\n"
                       "  #u &u = 1\n  #v &v = 2 + 3 + 4");
    auto restored = decode(encode(doc));
    CHECK(restored.blocks.at(0).links.size() == 2);
    for (int i = 1; i <= 2; ++i) {
        const auto& row = restored.blocks.at(i);
        CHECK(row.component.indent == (i == 1));
        CHECK(row.formulas.size() == 1);
        CHECK(row.formulas.front().number == i);
    }
    auto pages = layout(restored, {595, 540});
    std::vector<double> starts;
    for (const auto& page : pages.pages) {
        for (const auto& line : page) {
            if (line.anchor == "u" || line.anchor == "v") {
                starts.push_back(line.runs.at(0).offset);
            }
        }
    }
    REQUIRE(starts.size() == 2);
    CHECK(starts[0] == starts[1]);
}

TEST_CASE("aligned rows share an axis and reflow with a single linked number") {
    auto d = compile("@import align\nSee [#a].\n@align #system Model\n  #a z = "
                     "1+2+3+4+5+6+7+8+9+10+11+12+13+14+15+16+17+18+19\n  #b f(x) &= x^2");
    auto bytes = encode(d);
    CHECK(bytes.at(4) == 10);
    CHECK(encode(decode(bytes)) == bytes);
    CHECK(d.blocks.at(0).links.at(0).target == "a");
    CHECK(d.blocks.at(3).formulas.at(1).number == 2);
    int counts[2] = {};
    for (int i = 0; i < 2; i++) {
        auto pages = layout(d, {i ? 180 : 595, 540});
        int labels = 0;
        double axis = -1;
        for (auto& page : pages.pages) {
            for (auto& l : page) {
                if (!l.runs.empty() && l.runs.front().scale > 0) {
                    counts[i]++;
                }
                if (l.anchor == "a" || l.anchor == "b") {
                    if (axis < 0) {
                        axis = l.runs.at(1).offset;
                    }
                    CHECK(axis == l.runs.at(1).offset);
                }
                for (auto& run : l.runs) {
                    if (run.scale == 0.0 && run.content == "(1)") {
                        ++labels;
                    }
                }
            }
        }
        CHECK(labels == 1);
    }
    CHECK(counts[1] > counts[0]);
    bytes[4] = 9;
    CHECK(rejects([&] { decode(bytes); }));
    CHECK(rejects([] { compile("@import align\n@align\n  a & = & b"); }));
    CHECK(rejects([] { compile("@import align\n@align\n  #a a=b\n  #a b=c"); }));
}

TEST_CASE("proof endings remain in the last content node") {
    auto d = compile("@proof\n  Follows.\n@proof Substitution\n  Since\n  $$ x=x $$");
    CHECK(d.blocks.at(1).formulas.at(0).tex.find("\\square") != std::string::npos);
    CHECK(d.blocks.back().formulas.size() == 1);
    CHECK(d.blocks.back().formulas.front().display == 1);
    CHECK(d.blocks.back().formulas.front().tex.find("\\square") != std::string::npos);
    CHECK(rejects([] { compile("@proof\n  $$ unfinished"); }));
}

TEST_CASE("pseudocode targets survive pagination and comments do not count") {
    std::string source = "See [#done].\n@algorithm #scan Scan\n  repeat\n    // comment\n";
    for (int i = 0; i < 30; ++i) {
        source += "    next\n";
    }
    auto d = compile(source + "    #done stop");
    CHECK(d.blocks.front().text == "See Algorithm 1, line 32.");
    auto pages = layout(decode(encode(d)), {220, 220});
    CHECK(pages.pages.size() > 1);
    int targets = 0;
    for (auto& l : pages.pages.back()) {
        if (l.anchor == "done") {
            targets++;
        }
    }
    CHECK(targets == 1);
    CHECK(pdf(pages).find("/Subtype /Link") != std::string::npos);
    CHECK(rejects([] { compile("@algorithm\n  #x first\n  #x again"); }));
}

TEST_CASE("measurement precision and numeric column alignment") {
    auto d = compile("@import units\n@measure Voltage\n  12.340(15) V\n  12.340 "
                     "+/- 0.015 V\n  1.234(5)e-3 A");
    CHECK(d.blocks.at(1).formulas.at(0).tex == d.blocks.at(2).formulas.at(0).tex);
    CHECK(d.blocks.at(1).formulas.at(0).tex.find("12.340") != std::string::npos);
    CHECK(d.blocks.at(3).formulas.at(0).tex.find("10^{-3}") != std::string::npos);
    CHECK(rejects([] { compile("@import units\n@measure 1(2) +/- 3 V"); }));
    auto t = compile("@import tables\n@page 280 540 20 1 11\n@table Data\n  "
                     "ID|Value\n  A|1.234\n  B|123.4\n  C|12");
    auto pages = layout(t, {280, 540});
    int a = -1;
    int b = -1;
    int c = -1;
    for (auto& line : pages.pages.front()) {
        if (line.text == "1.234") {
            a = line.x + 5;
        }
        if (line.text == "123.4") {
            b = line.x + 15;
        }
        if (line.text == "12") {
            c = line.x + 10;
        }
    }
    CHECK(a > 0);
    CHECK(a == b);
    CHECK(b == c);
}

TEST_CASE("ionic equations conserve charge and accept conditions") {
    auto d = compile("@import chemistry\n@reaction Fe^3+ + e^- -> "
                     "Fe^2+\n@reaction Cu^2+(aq) + 2e^- ->[cathode] Cu(s)");
    CHECK(d.blocks.back().formulas.front().tex.find("cathode") != std::string::npos);
    CHECK(rejects([] { compile("@import chemistry\n@reaction Fe^3+ -> Fe^2+"); }));
    CHECK(rejects([] { compile("@import chemistry\n@reaction Cu^2+ + e^- -> Cu"); }));
}

TEST_CASE("mapped package features: isotopes, hydrates and compound uncertainty") {
    auto isotope = compile("@import chemistry\n@reaction ^14CH4 + 2O2 -> ^14CO2 + 2H2O");
    CHECK(isotope.blocks.back().formulas.front().tex.find("^{14}") != std::string::npos);
    auto hydrate = compile("@import chemistry\n@reaction CuSO4*5H2O -> CuSO4 + 5H2O");
    CHECK(hydrate.blocks.back().formulas.front().tex.find("\\cdot 5") != std::string::npos);
    CHECK(rejects([] { compile("@import chemistry\n@reaction CuSO4*5H2O -> CuSO4 + 4H2O"); }));
    CHECK(rejects([] { compile("@import chemistry\n@reaction ^14CH4 + O2 -> ^14CO2"); }));
    auto measure = compile("@import units\n@measure 1.2(3)(4) V");
    CHECK(measure.blocks.at(1).formulas.at(0).tex.find("\\pm 0.3\\pm 0.4") != std::string::npos);
    CHECK(rejects([] { compile("@import units\n@measure 1.2(3) +/- 0.1 V"); }));
}

TEST_CASE("mapped package features: fragments, buses, groups and sources") {
    auto seq = compile("@import sequence\n@sequence\n  opt hit\n  Client -> Cache: get\n  "
                       "Cache --> Client: value\n  end");
    CHECK(seq.blocks.at(1).text.find("opt hit") != std::string::npos);
    CHECK(rejects([] { compile("@import sequence\n@sequence\n  opt hit\n  A -> B: x"); }));
    auto bus = compile("@import sequence\n@timing\n  CLK: CCCC\n  DATA: =A0= =A1= =ZZ= =FF=");
    CHECK(bus.blocks.at(1).text.find("A0") != std::string::npos);
    CHECK(rejects([] { compile("@import sequence\n@timing\n  CLK: C\n  DATA: =A= =B="); }));
    auto plan = compile("@import gantt\n@gantt\n  group Review\n  Draft: 3d progress 40\n  "
                        "Edit: 2d after Draft");
    CHECK(plan.blocks.at(1).text.find("Review") != std::string::npos);
    CHECK(rejects([] { compile("@import gantt\n@gantt\n  group Empty"); }));
    auto circuit = compile("@import circuit\n@circuit\n  Vin -- I1 2A -- Vout\n  "
                           "Vout -- S1 closed -- GND");
    CHECK(circuit.blocks.at(1).text.find("I1 2A") != std::string::npos);
    CHECK(rejects([] { compile("@import circuit\n@circuit\n  A -- S1 shut -- B"); }));
    auto plot = compile("@import plot\n@plot\n  xlabel: time\n  ylabel: gain\n  x");
    CHECK(plot.blocks.at(1).text.find("time") != std::string::npos);
    auto algo =
        compile("@algorithm Scan\n  procedure scan(items)\n  for item in items\n    visit(item)");
    std::string steps;
    for (auto& block : algo.blocks) {
        steps += block.text;
    }
    CHECK(steps.find("Procedure scan(items)") != std::string::npos);
}

TEST_CASE("mapped citations and sentence references") {
    auto refs =
        compile("# Title\n## Method {#method}\n\n[##method] starts a sentence. See [#method].");
    std::string text;
    for (auto& block : refs.blocks) {
        text += block.text;
    }
    CHECK(text.find("Method") != std::string::npos);
}

TEST_CASE("matrix plot emits rgbfill heat cells") {
    const char* md = R"(@import plot
@article
# Title
@plot #matrix M
  matrix: 1 2 3; 2 4 1; 3 1 2
  colorbar)";
    const auto doc = compile(md, {.root = TYPISET_EXAMPLES});
    bool found = false;
    for (const auto& block : doc.blocks) {
        if (block.component.style == NodeStyle::drawing) {
            if (block.text.find("rgbfill") != std::string::npos) {
                found = true;
            }
        }
    }
    CHECK(found);
}

TEST_CASE("chart bars keep separate y tick labels") {
    const char* md = R"(@import charts
@article
# Title
@bars Category
  xlabel: batch
  ylabel: ms
  style: scientific
  A: 1
  B: 3
  C: 2)";
    const auto doc = compile(md, {.root = TYPISET_EXAMPLES});
    bool found = false;
    for (const auto& block : doc.blocks) {
        if (block.component.style == NodeStyle::drawing) {
            found = true;
            CHECK(block.text.find("0123") == std::string::npos);
            auto first = block.text.find("text 21");
            CHECK(first != std::string::npos);
            CHECK(block.text.find("text 21", first + 1) != std::string::npos);
        }
    }
    CHECK(found);
}

TEST_CASE("plot colour key emits rgbline strokes") {
    const char* md = R"(@import plot
@article
# Title
@plot #crimson C
  color: crimson
  coordinates: (0,0.2) (1,0.8))";
    const auto doc = compile(md, {.root = TYPISET_EXAMPLES});
    bool found = false;
    for (const auto& block : doc.blocks) {
        if (block.component.style == NodeStyle::drawing &&
            block.text.find("rgbline") != std::string::npos &&
            block.text.find("185,28,28") != std::string::npos) {
            found = true;
        }
    }
    CHECK(found);
}

TEST_CASE("plot graphic backdrop survives TYPS round trip") {
    const char* md = R"(@import plot
@article
# Test
@plot Graphic
  graphic: profile.png
  xlabel: sample
  ylabel: profile)";
    const auto doc = compile(md, {.root = TYPISET_EXAMPLES});
    const Raster* saved = nullptr;
    for (const auto& block : doc.blocks) {
        if (block.component.style == NodeStyle::drawing && !block.image.rgb.empty()) {
            saved = &block.image;
            break;
        }
    }
    CHECK(saved);
    CHECK(saved->width > 0);
    CHECK(saved->height > 0);
    const auto restored = decode(encode(doc));
    const Raster* round = nullptr;
    for (const auto& block : restored.blocks) {
        if (block.component.style == NodeStyle::drawing && !block.image.rgb.empty()) {
            round = &block.image;
            break;
        }
    }
    CHECK(round);
    CHECK(round->width == saved->width);
    CHECK(round->height == saved->height);
    CHECK(round->rgb == saved->rgb);

    const auto ir = compile_ir(md, {.root = TYPISET_EXAMPLES});
    const auto book =
        encode_book(ir, lower_ir(ir, {.root = TYPISET_EXAMPLES}), {.targets = {{700, 900}}});
    const auto indexed = decode(book);
    round = nullptr;
    for (const auto& block : indexed.blocks) {
        if (block.component.style == NodeStyle::drawing && !block.image.rgb.empty()) {
            round = &block.image;
            break;
        }
    }
    CHECK(round);
    CHECK(round->rgb == saved->rgb);
    bool raster_line = false;
    for (const auto& page : layout(indexed, {700, 900}).pages) {
        for (const auto& line : page) {
            if (line.draw_width && !line.image.rgb.empty()) {
                raster_line = true;
            }
        }
    }
    CHECK(raster_line);
    CHECK(pdf(layout(indexed, {700, 900})).find("/Subtype /Image") != std::string::npos);
}

TEST_CASE("plot coverage graphic keeps backdrop through book export") {
    const std::filesystem::path root = TYPISET_EXAMPLES;
    std::ifstream in(root / "plot-coverage.md");
    const std::string md(std::istreambuf_iterator<char>(in), {});
    const auto sheet = compile_styles(root / "plot-coverage.scss");
    const auto doc = compile(md, {.styles = sheet, .root = root});
    auto backdrop = [](const Document& d) -> const Raster* {
        for (const auto& block : d.blocks) {
            if (block.component.style == NodeStyle::drawing && block.image.width == 420 &&
                block.image.height == 248 && !block.image.rgb.empty()) {
                return &block.image;
            }
        }
        return nullptr;
    };
    const Raster* saved = backdrop(doc);
    REQUIRE(saved);
    const auto direct_doc = decode(encode(doc));
    const Raster* direct = backdrop(direct_doc);
    REQUIRE(direct);
    CHECK(direct->width == saved->width);
    CHECK(direct->height == saved->height);
    CHECK(direct->rgb.size() == saved->rgb.size());
    const auto ir = compile_ir(md, {.styles = sheet, .root = root});
    const auto book = encode_book(ir, doc, {.targets = {{700, 900}}});
    const auto restored = decode(book);
    const Raster* round = backdrop(restored);
    REQUIRE(round);
    CHECK(round->width == saved->width);
    CHECK(round->height == saved->height);
    CHECK(!round->rgb.empty());
    CHECK(pdf(layout(restored, {700, 900})).find("/Subtype /Image") != std::string::npos);
}

TEST_CASE("bracket listing line uses code environment") {
    auto doc = compile(R"(@import listings
@article
# T
[language=python] print(add)
)");
    bool found = false;
    for (const auto& block : doc.blocks) {
        if (block.text.find("print") != std::string::npos) {
            CHECK(block.component.style == NodeStyle::code);
            CHECK(block.text.find("print(add)") != std::string::npos);
            found = true;
        }
    }
    CHECK(found);
}

TEST_CASE("prose bracket listings highlight inline") {
    auto doc = compile(R"(@import listings
@article
# T
See [language=python] print(add) in text.
)");
    const Block* body = nullptr;
    for (const auto& block : doc.blocks) {
        if (block.text.find("print(add)") != std::string::npos) {
            body = &block;
            break;
        }
    }
    REQUIRE(body != nullptr);
    CHECK(body->text.find("print(add)") != std::string::npos);
    bool keyword = false;
    for (const auto& span : body->appearance.spans) {
        if (span.face == 4) {
            keyword = true;
        }
    }
    CHECK(keyword);
}

TEST_CASE("graphicx width in points") {
    const std::filesystem::path root = std::filesystem::path(TYPISET_EXAMPLES) / "coverage-pages";
    auto pages = layout(compile(R"(@import figures
@article
# T
@figure S
  profile.png | width=120pt
)",
                                {.root = root}),
                        {700, 900});
    for (const auto& page : pages.pages) {
        for (const auto& line : page) {
            if (line.draw_width) {
                CHECK(std::abs(line.draw_width - 120) < 3);
                return;
            }
        }
    }
    CHECK(false);
}

TEST_CASE("cleveref French page label") {
    const std::string src = R"(@article
@locale fr
# T
@theorem #t Un résultat
  Corps.

Voir [#t page].
)";
    auto doc = compile(src);
    std::string text;
    for (const auto& block : doc.blocks) {
        text += block.text;
    }
    CHECK(text.find("p.") != std::string::npos);
}

TEST_CASE("named reference prefers section title") {
    auto doc = compile("@article\n# T\n## Links and names {#links}\nReturn [#links name].");
    std::string text;
    for (const auto& block : doc.blocks) {
        text += block.text;
    }
    CHECK(text.find("Links and names") != std::string::npos);
    CHECK(text.find("section Links") == std::string::npos);
}

TEST_CASE("caption-align justified from stylesheet") {
    const std::filesystem::path root = std::filesystem::path(TYPISET_EXAMPLES) / "coverage-pages";
    Stylesheet sheet;
    sheet.css = "figure { caption-align: justified; }";
    auto doc = compile(R"(@import figures
@article
# T
@figure W Long justified caption text for stylesheet probe
  profile.png | width=50%
)",
                       {.styles = sheet, .root = root});
    const Block* figure = nullptr;
    for (const auto& block : doc.blocks) {
        if (block.role == Role::figure) {
            figure = &block;
            break;
        }
    }
    REQUIRE(figure != nullptr);
    int align = 0;
    for (const auto& rule : figure->appearance.rules) {
        if (int(rule.declaration.property) == 72) {
            align = rule.declaration.value;
        }
    }
    CHECK(align == 4);
}

TEST_CASE("graphicx scale and width percent differ") {
    const std::filesystem::path root = std::filesystem::path(TYPISET_EXAMPLES) / "coverage-pages";
    auto measure = [&](std::string_view option) {
        std::string src =
            std::string("@import figures\n@article\n# T\n@figure S\n  profile.png | ") +
            std::string(option) + "\n";
        auto pages = layout(compile(src, {.root = root}), {700, 900});
        for (const auto& page : pages.pages) {
            for (const auto& line : page) {
                if (line.draw_width) {
                    return line.draw_width;
                }
            }
        }
        return 0;
    };
    const int by_scale = measure("scale=0.4");
    const int by_width = measure("width=40%");
    REQUIRE(by_scale > 0);
    REQUIRE(by_width > 0);
    CHECK(by_scale > by_width + 10);
}

TEST_CASE("listing file input and flexible columns") {
    const std::filesystem::path root = std::filesystem::path(TYPISET_EXAMPLES) / "coverage-pages";
    auto input = compile(R"(@import listings
@article
# T
@input [language=python] sample.py
@lstindex
)",
                         {.root = root});
    auto find_listing = [&](std::string_view needle) {
        for (const auto& block : input.blocks) {
            if (block.component.style == NodeStyle::code &&
                block.text.find(needle) != std::string::npos) {
                return block.text;
            }
        }
        return std::string{};
    };
    CHECK(find_listing("loop_once").find("def loop_once") != std::string::npos);
    auto listing_body = [](const Document& doc) {
        for (const auto& block : doc.blocks) {
            if (block.component.style == NodeStyle::code &&
                block.text.find("def") != std::string::npos) {
                return block.text;
            }
        }
        return std::string{};
    };
    const auto flex_text = listing_body(compile(R"(@import listings
@article
# T
:::code [language=python columns=flexible]
def	loop():
:::)",
                                                {.root = root}));
    const auto fixed_text = listing_body(compile(R"(@import listings
@article
# T
:::code [language=python columns=fixed]
def	loop():
:::)",
                                                 {.root = root}));
    REQUIRE(!flex_text.empty());
    CHECK(flex_text != fixed_text);
    CHECK(flex_text.size() > fixed_text.size());
}

TEST_CASE("figure caption accepts justified alignment") {
    const std::filesystem::path root = std::filesystem::path(TYPISET_EXAMPLES) / "coverage-pages";
    auto doc = compile(R"(@import figures
@article
# T
@captionsetup [justification=justified style=ruled]
@figure J [align=justified] Caption line
  profile.png | width=40%
)",
                       {.root = root});
    const Block* figure = nullptr;
    for (const auto& block : doc.blocks) {
        if (block.role == Role::figure) {
            figure = &block;
            break;
        }
    }
    REQUIRE(figure != nullptr);
    auto align = 0;
    for (const auto& rule : figure->appearance.rules) {
        if (int(rule.declaration.property) == 72) {
            align = rule.declaration.value;
        }
    }
    CHECK(align == 4);
}

TEST_CASE("graphicx height and totalheight size figures in points") {
    const std::filesystem::path root = TYPISET_EXAMPLES;
    auto measure = [&](std::string_view option) {
        std::string src =
            std::string("@import figures\n@article\n# T\n@figure S\n  profile.png | ") +
            std::string(option) + "\n";
        auto pages = layout(compile(src, {.root = root / "coverage-pages"}), {700, 900});
        for (const auto& page : pages.pages) {
            for (const auto& line : page) {
                if (line.draw_height) {
                    return std::pair(line.draw_width, line.draw_height);
                }
            }
        }
        return std::pair(0, 0);
    };
    const auto by_height = measure("height=60pt");
    const auto by_total = measure("totalheight=60pt");
    REQUIRE(by_height.second > 0);
    CHECK(std::abs(by_height.second - 60) < 2);
    CHECK(std::abs(by_total.second - 60) < 2);
    CHECK(std::abs(by_height.first - by_total.first) < 3);
}

TEST_CASE("figure rotation origin metadata survives TYPS encode") {
    const std::filesystem::path root = std::filesystem::path(TYPISET_EXAMPLES) / "coverage-pages";
    auto doc = compile(R"(@import figures
@article
# T
@figure Origin
  profile.png | width=40% | origin=bl | angle=90
)",
                       {.root = root});
    const auto again = decode(encode(doc));
    bool seen = false;
    for (const auto& b : again.blocks) {
        if (b.role != Role::figure) {
            continue;
        }
        seen = true;
        CHECK(b.image.pivot_x < 0);
        CHECK(b.image.ref_width > 0);
        CHECK(b.image.ref_height > 0);
    }
    CHECK(seen);
}
