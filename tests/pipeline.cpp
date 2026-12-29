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
