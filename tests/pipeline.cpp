#include <fstream>
#include <stdexcept>
#include <typiset/typiset.hpp>
#include <zeroerr/assert.h>
#include <zeroerr/unittest.h>
using namespace typiset;
static bool rejects(auto f) {
  try {
    f();
  } catch (const std::runtime_error &) {
    return true;
  }
  return false;
}
TEST_CASE("compile time script and binary round trip") {
  auto bytes =
      encode(compile("# NAME\r\nA\nB", "markdown.replace('NAME','Study')"));
  auto doc = decode(bytes);
  CHECK(doc.blocks.size() == 2);
  CHECK(doc.blocks.at(0).text == "Study");
  CHECK(doc.blocks.at(1).text == "A B");
  CHECK(bytes.find("replace") == std::string::npos);
  CHECK(encode(doc) == bytes);
  CHECK(rejects([] { compile("text", "throw Error('stop')"); }));
}
TEST_CASE("target overrides and fallback") {
  auto d = decode(encode(
      compile("@page 595 842 42 2 10\n# Title\n" + std::string(6000, 'x'))));
  auto a = layout(d, {595, 842});
  auto b = layout(d, {320, 600});
  CHECK(a.pages.at(0).at(0).x == 42);
  CHECK(b.pages.at(0).at(0).x == 26);
  CHECK(resolve(d, {595, 841}).columns == 1);
  bool right = false;
  for (auto &l : a.pages.front())
    if (l.x > 290)
      right = true;
  CHECK(right);
  CHECK(b.pages.size() > a.pages.size());
  CHECK(pdf(a) == pdf(layout(d, {595, 842})));
}
TEST_CASE("reject malformed constraints and wire data") {
  CHECK(rejects([] { compile("@page 595 842 30 0 10\nbody"); }));
  CHECK(rejects(
      [] { compile("@page 595 842 30 1 10\n@page 595 842 30 1 10\nbody"); }));
  auto data = encode(compile("hello"));
  bool ok = true;
  for (size_t i = 0; i < data.size(); i++)
    if (!rejects([&] { decode(data.substr(0, i)); }))
      ok = false;
  CHECK(ok);
  CHECK(rejects([&] { decode(data + "x"); }));
}
TEST_CASE("article references follow citation order and survive round trip") {
  auto a =
      compile("@article\n# Paper\n@author A\n@abstract Summary\n## "
              "Results\nSee [@z], [@a], [@z].\n@ref a First\n@ref z Second");
  auto bytes = encode(a);
  CHECK(bytes.at(4) == 2);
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
  auto doc =
      compile("@article\n@page 220 140 12 1 10\n# A\n@author B\n@abstract "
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
  block.formulas.push_back(
      {0, 0, 1000, 800, 200, "x", "0 0 m 300 500 l 500 0 l h f"});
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
  auto result = render_math(R"(\frac{1}{\sqrt{x^2+1}})", true);
  CHECK(result.formula.width > 0);
  CHECK(result.formula.ascent > 1000);
  CHECK(result.formula.descent > 0);
  CHECK(result.svg.starts_with("<svg"));
  CHECK(result.formula.paths.ends_with("f"));
  auto d = compile("See \\eqref{test}.", R"JS(
 const {render, display, inline} = typiset.math;
 const x=render("x^2");
 if(!x.svg.includes("<path") || x.width<=0)throw Error("preview");
 markdown+" "+inline("x^2")+display("x^2",{label:"test"})
 )JS");
  CHECK(d.blocks.front().text.starts_with("See (1)."));
  CHECK(d.blocks.back().formulas.at(0).number == 1);
  CHECK(encode(decode(encode(d))) == encode(d));
  CHECK(rejects([] { compile("See \\eqref{missing}"); }));
  CHECK(rejects([] { compile("$$x\\label{a}$$\n$$y\\label{a}$$"); }));
  CHECK(rejects([] { compile("$$x"); }));
  CHECK(rejects([] { compile("$\\unknownCmd$"); }));
}

TEST_CASE("native stylesheet parameter overrides and validation") {
  const auto file = std::filesystem::path("test-profile.scss");
  auto make = [&](std::string input) {
    std::ofstream(file) << input;
    return compile_styles(file);
  };
  auto styles = make("$u: 3pt; @page pocket {size: 320pt 600pt; margin: 9*$u; "
                     "column-count: 1; font-size: 7*$u;}");
  auto doc = decode(encode(compile("@page 320 600 10 1 10\nTest", "", styles)));
  CHECK(resolve(doc, {320, 600}).margin == 27);
  CHECK(resolve(doc, {320, 600}).size == 21);
  CHECK(resolve(doc, {360, 640}).size == 12);
  CHECK(rejects([&] {
    make("@page {size: 1px 3px; margin: 2pt; font-size: 10pt; column-count: "
         "1;}");
  }));
  CHECK(rejects([&] { make("body { color: red; }"); }));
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
  auto &f = decoded.blocks.front().formulas.front();
  CHECK(f.breaks.size() == 10);
  CHECK(f.breaks.front().penalty == 0);
  CHECK(render_math("-x", true).formula.breaks.empty());
  CHECK(render_math(R"(\frac{a+b}{c+d})", true).formula.breaks.empty());
  CHECK(render_math(R"(\begin{pmatrix}a+b&c\\d&e\end{pmatrix})", true)
            .formula.breaks.empty());
  auto lines = [&](const Layout &layout) {
    int count = 0, labels = 0;
    std::string paths;
    for (auto &page : layout.pages)
      for (auto &l : page)
        for (auto &run : l.runs) {
          if (run.scale > 0) {
            CHECK(run.scale == 0.012);
            paths += run.content;
            ++count;
          } else if (run.content == "(1)")
            ++labels;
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
  for (auto &page : result.pages)
    for (size_t i = 0; i < page.size(); ++i) {
      auto &line = page[i];
      if (!line.drawWidth)
        continue;
      image = true;
      CHECK(line.drawWidth == 2 * line.drawHeight);
      CHECK(page.at(i + 1).text.starts_with("Figure"));
    }
  CHECK(image);
  CHECK(pdf(result).find("/Subtype /Image") != std::string::npos);
  CHECK(rejects([&] { decode(bytes.substr(0, bytes.size() - 2)); }));
  CHECK(rejects([] { compile("| A | B |\n|---|---|\n|1|2|3|"); }));
  CHECK(rejects([] { compile("![image](missing.png)"); }));
}
