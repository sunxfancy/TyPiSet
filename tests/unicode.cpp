#include <typiset/typiset.hpp>
#include <zeroerr/assert.h>
#include <zeroerr/unittest.h>
using namespace typiset;

TEST_CASE("reject malformed UTF-8 before invoking scripts") {
  for (auto invalid : {"\xc0\x80", "\xed\xa0\x80", "\xf4\x90\x80\x80", "\xe4\xb8"}) {
    bool failed = false;
    try {
      compile(invalid, "'ok'");
    } catch (const std::runtime_error &) {
      failed = true;
    }
    CHECK(failed);
  }
}

#ifdef TYPISET_TEST_FONT
TEST_CASE("portable Han text, punctuation and short last lines") {
  auto make = [](std::string text) {
    return compile("@page 120 200 20 1 10\n\n" + text, {}, {}, {}, {},
                   {TYPISET_TEST_FONT});
  };
  auto bytes = encode(make("一二三四五六七八\n九。"));
  auto doc = decode(bytes);
  CHECK(encode(doc) == bytes);
  CHECK(doc.fonts.size() == 1);
  auto out = layout(doc, {120, 200});
  CHECK(out.pages.at(0).at(0).text == "一二三四五六七");
  CHECK(out.pages.at(0).at(1).text == "八九。");
  auto data = pdf(out);
  CHECK(data.find("/ToUnicode") != std::string::npos);
  CHECK(data.find("/FontFile2") != std::string::npos);
  auto punct = layout(make("一二三四五六七《中文》排版测试文本。"), {120, 200});
  for (auto &line : punct.pages.at(0)) {
    CHECK(!line.text.ends_with("《"));
    CHECK(!line.text.starts_with("》"));
    CHECK(!line.text.starts_with("。"));
  }
}
#endif
