#include "../src/grapheme.hpp"
#include <typiset/typiset.hpp>
#include <zeroerr/assert.h>
#include <zeroerr/unittest.h>
using namespace typiset;

TEST_CASE("reject malformed UTF-8 before invoking scripts") {
    for (auto invalid : {"\xc0\x80", "\xed\xa0\x80", "\xf4\x90\x80\x80", "\xe4\xb8"}) {
        bool failed = false;
        try {
            compile(invalid, {.script = "'ok'"});
        } catch (const std::runtime_error&) {
            failed = true;
        }
        CHECK(failed);
    }
}

#ifdef TYPISET_TEST_FONT
TEST_CASE("portable Han text, punctuation and short last lines") {
    auto make = [](const std::string& text) {
        return compile("@page 120 200 20 1 10\n\n" + text,
                       {.fonts = {.regular = {TYPISET_TEST_FONT}}});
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
    for (auto& line : punct.pages.at(0)) {
        CHECK(!line.text.ends_with("《"));
        CHECK(!line.text.starts_with("》"));
        CHECK(!line.text.starts_with("。"));
    }
}
#endif

#ifdef TYPISET_SCRIPT_FONTS
TEST_CASE("preserve logical clusters and read visual order per line") {
    const std::filesystem::path dir(TYPISET_SCRIPT_FONTS);
    auto make = [&](const std::string& text) {
        return decode(encode(compile("@page 260 400 20 1 14\n\n" + text,
                                     {.fonts = {.regular = {dir / "NotoSerif.ttf",
                                                            dir / "NotoSansArabic.ttf",
                                                            dir / "NotoSansHebrew.ttf",
                                                            dir / "NotoSansDevanagari.ttf"},
                                                .bold = {dir / "NotoSerif.ttf"}}})));
    };
    auto mixed = make("\u05e9\u05dc\u05d5\u05dd $x^2$ \u05d5 $y+1$\n\n"
                      "\u0645\u0631\u062d\u0628\u0627 $a+b$ \u0648 $c-d$");
    auto math = layout(mixed, {260, 400});
    CHECK(math.pages.at(0).at(0).text == "\u05e9\u05dc\u05d5\u05dd x^2 \u05d5 y+1");
    CHECK(math.pages.at(0).at(1).text == "\u0645\u0631\u062d\u0628\u0627 a+b \u0648 c-d");
    CHECK(pdf(math).find("0078005E0032002005D500200079002B0031") != std::string::npos);
    CHECK(pdf(math).find("0061002B00620020064800200063002D0064") != std::string::npos);
    auto doc = make("# Title\n\noffice\n\nשלום 123\n\nلَا\n\nकि\n\nA \u2067אב\u2069 B");
    auto result = layout(doc, {260, 400});
    auto& lines = result.pages.at(0);
    CHECK(result.fonts.at(lines.at(0).runs.at(0).font).style == 2);
    CHECK(lines.at(1).runs.size() < 6);
    CHECK(lines.at(2).text == "שלום 123");
    CHECK(lines.at(2).runs.at(0).content == "1");
    CHECK(lines.at(2).runs.back().content == "ש");
    CHECK(lines.at(3).runs.at(0).gid != 0);
    CHECK(lines.at(4).runs.at(0).content == "कि");
    CHECK(lines.at(5).bidi);
    auto bytes = pdf(result);
    CHECK(bytes.find("/ActualText <FEFF05E905DC05D5") != std::string::npos);
    CHECK(bytes == pdf(layout(decode(encode(doc)), {260, 400})));
}
#endif

#ifdef TYPISET_CFF_FONTS
TEST_CASE("CFF and complete grapheme fallback survive portable serialization") {
    const std::filesystem::path dir(TYPISET_CFF_FONTS);
    const auto cn = dir / "SourceHanSansCN-Regular.otf";
    const auto latin = dir / "SourceSerif4-Regular.otf";
    auto doc =
        compile("@page 240 400 20 1 14\n\ne e\u0323 永", {.fonts = {.regular = {cn, latin}}});
    auto bytes = encode(doc);
    CHECK(bytes.at(4) == 13);
    CHECK(encode(decode(bytes)) == bytes);
    CHECK(doc.fonts.size() == 2);
    auto result = layout(decode(bytes), {240, 400});
    const auto& row = result.pages.at(0).at(0);
    CHECK(row.runs.front().font == 0);
    CHECK(row.runs.back().font == 0);
    CHECK(row.runs.at(2).content == "e\u0323");
    CHECK(row.runs.at(2).font == 1);
    for (auto& g : row.runs) {
        CHECK(g.gid != 0);
        if (g.content.empty()) {
            CHECK(g.font == 1);
        }
    }
    CHECK(pdf(result).find("/FontFile2") != std::string::npos);
    auto title = compile("# e\u0323", {.fonts = {.regular = {cn, latin}, .bold = {cn}}});
    auto bold = layout(title, {240, 400});
    CHECK(bold.pages.at(0).at(0).runs.at(0).font == 1);
}
#endif

#ifdef TYPISET_CFF_FONTS
TEST_CASE("CFF2 variable weights produce distinct static subsets") {
    auto path = std::filesystem::path(TYPISET_CFF_FONTS) / "SourceSerif4Variable-Roman.otf";
    auto doc = compile("# Book\n\nBook", {.fonts = {.regular = {path}, .bold = {path}}});
    CHECK(doc.fonts.size() == 2);
    CHECK(doc.fonts.at(0).data != doc.fonts.at(1).data);
    auto result = layout(decode(encode(doc)), {320, 480});
    CHECK(result.pages.at(0).at(0).runs.front().font == 1);
    CHECK(result.pages.at(0).at(1).runs.front().font == 0);
    CHECK(pdf(result).find("/FontFile2") != std::string::npos);
}
#endif

TEST_CASE("fallback ranges preserve multi-codepoint graphemes and byte offsets") {
    for (std::string group :
         {"e\u0323\u0301", "क्\u200dष", "각", "👩🏽‍💻", "🇨🇳", "☀️", "葛\U000E0100"}) {
        auto ranges = grapheme_ranges("A" + group + "B");
        CHECK(ranges.size() == 3);
        CHECK(ranges.at(1).first == 1);
        CHECK(ranges.at(1).second == 1 + group.size());
    }
    CHECK(grapheme_ranges("🇨🇳🇯🇵").size() == 2);
}
