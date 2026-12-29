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
