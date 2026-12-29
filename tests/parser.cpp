#include <typiset/typiset.hpp>
#include <zeroerr/assert.h>
#include <zeroerr/unittest.h>
#include <stdexcept>
#include <string_view>

namespace {
bool fails(const std::string& source, std::string_view reason) {
    try {
        typiset::compile(source);
    } catch (const std::runtime_error& e) {
        return std::string_view(e.what()).find(reason) != std::string_view::npos;
    }
    return false;
}
} // namespace

TEST_CASE("grammar: layout syntax is insensitive to horizontal whitespace and line endings") {
    using namespace typiset;
    const auto expected =
        encode(compile("@article\n@page 595 842 40 1 12\n# Title\n@author Ada\n## Section\nText."));
    for (const std::string newline : {"\n", "\r\n", "\r"}) {
        for (const std::string space : {" ", "   ", "\t", " \t "}) {
            const auto input = " @article  " + newline + " @page" + space + "595" + space +
                               "842  40 1 12  " + newline + "  #" + space + "Title " + newline +
                               " @author" + space + "Ada  " + newline + " ##" + space + "Section " +
                               newline + "Text.";
            CHECK(encode(compile(input)) == expected);
        }
    }
    CHECK(encode(compile(" #\tTitle\rText")) == encode(compile("# Title\nText")));
    CHECK(fails("@page 595 842 10 1 12oops\nTitle", "line 1, column"));
    CHECK(fails("@page 595+842 10 1 12\nTitle", "width"));
    CHECK(fails("@page 595 842 10 1 2147483648\nTitle", "out of range"));
    CHECK(fails("Text\n@article\n# T", "line 2"));
    CHECK(fails("@article bogus\n# T", "line 1"));
}

TEST_CASE("grammar: settings, fences and package bodies are distinct scopes") {
    using namespace typiset;
    const auto doc =
        compile("@set theorem label = 'Main Result' scope = document\n@theorem #t\n  Fine.");
    CHECK(doc.blocks.at(0).text.starts_with("Main Result"));
    CHECK(fails("@set theorem label = 'x\nBody", "unterminated quoted"));
    CHECK(fails("@set theorem label=x label=y\nBody", "Duplicate option"));
    CHECK(fails("@set theorem label='x'scope=document\nBody", "whitespace"));
    CHECK(fails("::: theorem\nunclosed", "Unclosed"));
    const std::vector<PackageSource> pkg = {{"demo.mjs", R"(export default {raw:{
      parse:({body},n)=>[n.text(body.replaceAll('\n','|'))]
    }})"}};
    auto raw = compile("@import\tdemo\r\n ::: raw  \r\n@article bogus\r\n  <not markup>\r\n :::  ",
                       "",
                       {},
                       {},
                       pkg);
    CHECK(raw.blocks.at(0).text == "@article bogus|  <not markup>");
    auto nested = compile(
        "@import demo\n  @raw\n    first\n  :::raw\n  ::::\n    :::\n  :::", "", {}, {}, pkg);
    CHECK(nested.blocks.at(0).text == "first");
    CHECK(nested.blocks.at(1).text == "  ::::|    :::");
}

TEST_CASE("grammar: markup closes in order and quoted delimiters stay in attributes") {
    using namespace typiset;
    auto d =
        compile("<note title = 'a > b'>\n## Heading {#key}\nSee <ref target = 'key' />.\n</note >");
    CHECK(d.blocks.back().text == "See Heading.");
    CHECK(compile("A <term value = 'a > b'>word</term >.").blocks.at(0).text == "A word.");
    CHECK(fails("<note a='1' a='2'>\nx\n</note>", "duplicate attribute"));
    CHECK(fails("A <term>word</note>.", "mismatched XML"));
    CHECK(fails("A <term>word", "unclosed inline"));
    CHECK(fails("<note>\n</other>", "line 2"));
    CHECK(fails("<note a='bad>\ntext", "column"));
    CHECK(compile("A < B and $x<y$.").blocks.at(0).formulas.size() == 1);
}

TEST_CASE("grammar: validate every table cell, truncation and input limits") {
    using namespace typiset;
    auto d = compile("  | a | b | \r  | --- | --- |  \r | c | d | ");
    CHECK(d.blocks.size() == 2);
    CHECK(fails("|a|b|\n|-- -|---|\n|1|2|", "cell 1"));
    CHECK(fails("|a|b|\n|---|---|\n|1|", "line 3"));
    CHECK(fails("$$\nx", "unclosed display"));
    CHECK(fails("![caption](", "expected ![caption]"));
    CHECK(fails(std::string("ok\nbad\0text", 11), "line 2"));
    CHECK(fails(std::string(200000, '\n'), "too many input lines"));
    CHECK(fails(std::string(16 * 1024 * 1024 + 1, 'x'), "16 MiB"));
}

TEST_CASE("grammar: malformed nested structures fail before layout") {
    CHECK(fails("A $x^{2$", "unclosed TeX group"));
    CHECK(
        fails("$" + std::string(65, '{') + "x" + std::string(65, '}') + "$", "nested too deeply"));
    CHECK(fails("Bad\n$$\nx", "unclosed display formula"));
    CHECK(typiset::compile("<term>one</term> or <term>two</term>").blocks.at(0).text ==
          "one or two");
    std::string tags;
    for (int i = 0; i < 65; ++i) {
        tags += "<note>\n";
    }
    CHECK(fails(tags, "XML nesting too deep"));
}
