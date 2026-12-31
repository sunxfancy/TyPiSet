#include <fstream>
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
    CHECK(encode(compile("  :::  theorem\n  Fine.\n  :::")) ==
          encode(compile(":::theorem\nFine.\n:::")));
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
                       {.packages = pkg});
    CHECK(raw.blocks.at(0).text == "@article bogus|  <not markup>");
    auto nested = compile("@import demo\n  @raw\n    first\n  :::raw\n  ::::\n    :::\n  :::",
                          {.packages = pkg});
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

TEST_CASE("grammar: host headers stay generic and package syntax stays in packages") {
    using namespace typiset;
    CHECK(fails("@article bogus\n# T", "expected @article"));
    CHECK(fails("@page 595 842 10 1\nTitle", "line 1"));
    CHECK(fails("@article\n@cite-style chicago\n# T", "numeric or author-year"));
    CHECK(fails("@article\n# T\n@cite-style author-year\nSee [@a]", "immediately after @article"));
    CHECK(fails("@article\n# T\n@ref onlykey", "expected @ref key text"));
    CHECK(fails("See [#missing]", "unknown anchor"));
    CHECK(fails("[#a, #b]\n@lemma #a\n  Text", "unknown anchor"));

    auto refs = compile("## Bound {#bound}\nSee [#bound] and [#bound, #bound].");
    CHECK(refs.blocks.back().text.find("Bound") != std::string::npos);
    const std::string math = "Keep $[#missing]$ and $[@key]$.";
    CHECK(compile_ir(math).nodes.back().text == math);
    CHECK(compile("Keep $[#missing]$ and $x$.").blocks.at(0).formulas.size() == 2);

    auto article = compile("@article\n# Title\nSee [@work].\n@ref  work   A paper.");
    CHECK(article.blocks.at(1).text == "See [1].");
    CHECK(article.blocks.back().text.find("A paper.") != std::string::npos);

    const std::vector<PackageSource> pkg = {{"demo.mjs", R"(export default {raw:{
      parse:({body},n)=>[n.text(body)]
    }})"}};
    auto raw = compile("@import demo\n:::raw\nSee [#missing] and [@key].\n:::", {.packages = pkg});
    CHECK(raw.blocks.at(0).text == "See [#missing] and [@key].");

    auto chart = compile("@import tables\n@import charts\n@table #t Values\n  "
                         "Size|Score\n  A|1\n  ^|2\n@bars Data\n  from #t: Size -> Score");
    CHECK(chart.blocks.at(chart.blocks.size() - 2).text.find("Chart") != std::string::npos);
}

TEST_CASE("grammar: package modules parse their own directives and inline forms") {
    using namespace typiset;
    const std::vector<PackageSource> pkg = {{"probe.mjs", R"js(
import {readBib, readRef} from 'typiset:/packages/bibliography.mjs';
import * as citations from 'typiset:/packages/citations.mjs';
import * as refs from 'typiset:/packages/refs.mjs';
import {expandSpans} from 'typiset:/packages/tables.mjs';
import figures from 'typiset:/packages/figures.mjs';

const same = (actual, expected) => {
  if (actual !== expected) throw Error('expected ' + expected + ', got ' + actual);
};
const rejects = (fn, reason) => {
  try { fn(); } catch (e) {
    if (e.message.includes(reason)) return;
    throw e;
  }
  throw Error('expected rejection: ' + reason);
};
const render = (id, value) => '<' + id + '=' + value + '>';

export default {probe: {parse(_, node) {
  const ref = readRef('  work \t A  paper. ');
  same(ref.key, 'work');
  same(ref.entry, 'A  paper.');
  same(ref.text, '@ref work A  paper.');
  rejects(() => readRef('work'), 'expected @ref key text');
  rejects(() => readRef(''), 'expected @ref key text');

  same(citations.readCiteStyle(' numeric '), 'numeric');
  same(citations.readCiteStyle('author-year'), 'author-year');
  rejects(() => citations.readCiteStyle('chicago'), 'numeric or author-year');
  const record = readBib('@book{k,author={Knuth, Donald},title={Notes},year=1984}')[0];
  const cite = (source, citationStyle) => citations.expandInline(source, {
    citationStyle, bibliography: new Map([['k', record]]), locale: 'en', render,
    check(ok, msg) { if (!ok) throw Error(msg); }
  });
  same(cite('See [@k].', 'numeric'), 'See <k=[@k]>.');
  same(cite('[@k] [+@k]', 'author-year'), '<k=[@k](Knuth, 1984)> <k=[@k]Knuth (1984)>');
  same(cite('[k] [@ k]', 'numeric'), '[k] [@ k]');
  rejects(() => cite('[+@k]', 'numeric'), 'require @cite-style author-year');
  rejects(() => cite('[@x]', 'author-year'), 'missing BibTeX record x');

  const labels = new Map([['a', 'Theorem 1'], ['b', 'Theorem 2'], ['c', 'Theorem 3']]);
  const expand = source => refs.expandInline(source, {labels, render, locale: 'en'});
  same(expand('See [#a].'), 'See <a=theorem 1>.');
  same(expand('[#c, #a, #b]'), 'Theorems <a=1>-<c=3>');
  same(expand('[a] [# a]'), '[a] [# a]');
  rejects(() => expand('[#x]'), 'unknown anchor x');
  rejects(() => expand('[#a, #x]'), 'unknown anchor x');

  const rows = expandSpans([['Size', 'Score'], ['A', '1'], ['^', '2'], ['^', '^']]);
  same(rows.map(row => row.join(',')).join(';'), 'Size,Score;A,1;A,2;A,2');
  same(Object.isFrozen(rows) && rows.every(Object.isFrozen), true);

  const panels = figures.panels.parse({title: 'Halves', anchor: 'g', locale: 'en',
    reference: 'Figure 1', body: 'a.png | #l Left\nb.png | #r Right'}, node);
  same(panels.map(p => p.type).join(','), 'heading,image,image');
  same(panels[0].text, 'Figure 1. Halves');
  same(panels[2].panel.reference, 'Figure 1b');
  return [node.text('ok')];
}}};
)js"}};
    CHECK(compile("@import probe\n@probe", {.packages = pkg}).blocks.at(0).text == "ok");

    // Math spans stay opaque while references on either side still expand.
    const auto ir = compile_ir("## Bound {#bound}\n[#bound] $[#missing]$ [#bound] \\([#gone]\\)");
    const auto& prose = ir.nodes.at(ir.flow.back().node);
    CHECK(prose.children.size() == 2);
    CHECK(ir.nodes.at(prose.children.at(0)).text == "Bound");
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

TEST_CASE("cascade: a serialized document reflows at inclusive media boundaries") {
    using namespace typiset;
    const auto file = std::filesystem::path("test-cascade.scss");
    std::ofstream(file) << R"(
        $limit: 360pt;
        section { color: navy; }
        p { font-size: 12pt; }
        @media (max-width: $limit) {
          #intro > p:nth-of-type(2) { font-size: 10pt; color: red; }
          p { font-size: 11pt; }
        }
        @media (min-height: 600pt) and (max-width: 360pt) {
          p { text-indent: 8pt; }
        }
    )";
    auto sheet = compile_styles(file);
    std::filesystem::remove(file);
    auto bytes = encode(compile("## Introduction {#intro}\nFirst.\n\nSecond.", {.styles = sheet}));
    CHECK(bytes[4] == 14);
    const auto doc = decode(bytes);
    const auto wide = layout(doc, {361, 600});
    const auto exact = layout(doc, {360, 600});
    const auto small = layout(doc, {320, 599});
    CHECK(wide.pages.at(0).at(2).size == 12);
    CHECK(wide.pages.at(0).at(2).color == 128);
    CHECK(exact.pages.at(0).at(1).size == 11);
    CHECK(exact.pages.at(0).at(2).size == 10);
    CHECK(exact.pages.at(0).at(2).color == 0xff0000);
    CHECK(exact.pages.at(0).at(2).x == resolve(doc, {360, 600}).margin + 8);
    CHECK(small.pages.at(0).at(2).x == resolve(doc, {320, 599}).margin);
    CHECK(layout(doc, {361, 600}).pages.at(0).at(2).size == 12);
    CHECK(encode(doc) == bytes);
    auto bad = doc;
    bad.blocks.at(1).appearance.rules.at(0).condition.min_width = 20001;
    bool failed = false;
    try {
        encode(bad);
    } catch (const std::runtime_error&) {
        failed = true;
    }
    CHECK(failed);
}

TEST_CASE("cascade: inheritance, quoted attributes, importance and source order") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = R"(
        [label="A, B > C"] { color: blue; }
        @media (max-width: 360pt) { #outer {color:red !important;} }
        p {font-size:11pt; font-size:14pt;}
        p:nth-of-type(2) { color:green; }
        @media (width: 360pt) {p {font-size:16pt !important;} }
        #outer > p {font-size:13pt;}
    )";
    const auto doc = decode(
        encode(compile("<note id='outer' label='A, B > C'>\nA\n\nB\n</note>", {.styles = sheet})));
    auto a = layout(doc, {360, 600});
    CHECK(a.pages.at(0).at(0).color == 0xff0000);
    CHECK(a.pages.at(0).at(1).color == 0x008000);
    CHECK(a.pages.at(0).at(0).size == 16);
    auto b = layout(doc, {361, 600});
    CHECK(b.pages.at(0).at(0).color == 255);
    CHECK(b.pages.at(0).at(0).size == 13);
    for (const auto& invalid : {"@media (width: 42) {p {color:red;}}",
                                "@media (max-width:200pt) and (min-width:300pt){p{color:red;}}",
                                "@media (height:500pt){p{typiset-js:paint;}}",
                                "p, {color:red;}"}) {
        sheet.css = invalid;
        bool failed = false;
        try {
            compile("Hello", {.styles = sheet});
        } catch (const std::runtime_error&) {
            failed = true;
        }
        CHECK(failed);
    }
}

TEST_CASE("cascade: XML validation precedes style hooks and malformed records fail closed") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = "document {typiset-js: missing;}";
    for (const auto& bad :
         {"Text <term>x</bad>", "<box>\nText\n</wrong>", "A <x id='n'>x</x> <x id='n'>y</x>"}) {
        bool structural = false;
        try {
            compile(bad, {.styles = sheet});
        } catch (const std::runtime_error& e) {
            structural =
                std::string_view(e.what()).find("Missing style hook") == std::string_view::npos;
        }
        CHECK(structural);
    }
    sheet.css =
        "p { font-size:10pt; font-size:12pt; } @media (max-width: 300pt){p{font-size:24pt;}}";
    auto bytes =
        encode(compile("One two three four five six seven eight nine ten.", {.styles = sheet}));
    const auto original = decode(bytes);
    CHECK(original.blocks.at(0).appearance.size == 12);
    const auto enlarged = layout(original, {300, 600});
    auto plain = original;
    plain.blocks.at(0).appearance.rules.clear();
    CHECK(enlarged.pages.at(0).size() > layout(plain, {300, 600}).pages.at(0).size());
    // One final rule without a raster or formula payload.
    for (const size_t offset : {1, 12, 27, 31}) {
        auto damaged = bytes;
        damaged.at(bytes.size() - offset) = static_cast<char>(255);
        bool rejected = false;
        try {
            decode(damaged);
        } catch (const std::runtime_error&) {
            rejected = true;
        }
        CHECK(rejected);
    }
}

TEST_CASE("IR: ordered XML nodes, typed CSS and reusable compilation") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = R"(section {color:navy;}
        #intro > note > p {font-size:14pt;}
        @media (max-width:360pt){note p {color:red;}}
        term {font-style:italic;})";
    const std::string input =
        "## Intro {#intro}\n<note class='box'>\nFirst.\n\nA <term>word</term>.\n</note>";
    auto ir = compile_ir(input, {.styles = sheet});
    const auto section = ir.nodes.at(0).children.at(0);
    CHECK(ir.nodes.at(section).tag == "section");
    const auto note = ir.nodes.at(section).children.at(1);
    CHECK(ir.nodes.at(note).attributes.at(0).first == "class");
    CHECK(ir.nodes.at(note).attributes.at(0).second == "box");
    const auto first = ir.nodes.at(note).children.at(0);
    const auto second = ir.nodes.at(note).children.at(1);
    const auto term = ir.nodes.at(second).children.at(0);
    CHECK(ir.nodes.at(term).inline_element);
    CHECK(ir.nodes.at(term).text == "word");
    CHECK(ir.nodes.at(term).css.face == 3);
    auto& p = ir.nodes.at(first);
    CHECK(p.parent == note);
    CHECK(p.css.size == 14);
    CHECK(p.css.resolved({360, 600}).color == 0xff0000);
    CHECK(p.css.resolved({361, 600}).color == 128);
    CHECK(encode(lower_ir(ir)) == encode(compile(input, {.styles = sheet})));
    p.text = "Revised.";
    p.css.rules.at(0).condition.max_width = 320;
    auto doc = decode(encode(lower_ir(ir)));
    CHECK(doc.blocks.at(1).text == "Revised.");
    CHECK(doc.blocks.at(1).appearance.resolved({360, 600}).color == 128);
    CHECK(doc.blocks.at(1).appearance.resolved({320, 600}).color == 0xff0000);
    CHECK(doc.blocks.at(2).appearance.spans.at(0).face == 3);
}

TEST_CASE("IR: invalid ownership, tree edges and style data are rejected") {
    using namespace typiset;
    const auto ir = compile_ir("Plain text.");
    CHECK(ir.nodes.at(1).tag == "p");
    CHECK(ir.flow.at(0).node == 1);
    CHECK(!ir.flow.at(0).payload.has_value());
    auto rejected = [](const DocumentIR& candidate) {
        try {
            lower_ir(candidate);
        } catch (const std::runtime_error&) {
            return true;
        }
        return false;
    };
    auto bad = ir;
    bad.nodes.at(0).children.push_back(1);
    CHECK(rejected(bad));
    bad = ir;
    bad.nodes.at(1).parent = 1;
    CHECK(rejected(bad));
    bad = ir;
    bad.flow.at(0).node = 999;
    CHECK(rejected(bad));
    bad = ir;
    bad.nodes.at(0).css.rules.push_back({{400, 300, 0, 20000}, {CssDeclaration::size, 8}});
    CHECK(rejected(bad));
    bad = ir;
    bad.nodes.at(1).text = "extra\nline";
    CHECK(rejected(bad));
}

TEST_CASE("manuscript access belongs to the current compilation") {
    using namespace typiset;
    const std::string probe = "typeof typisetRead === 'function' ? 'enabled' : 'disabled'";
    const auto rooted = compile("Input", {.script = probe, .root = TYPISET_EXAMPLES});
    CHECK(rooted.blocks.front().text == "enabled");
    CHECK(compile_ir("Input", {.script = probe}).nodes.back().text == "disabled");
    CHECK(compile_ir("Input", {.script = probe, .root = TYPISET_EXAMPLES}).nodes.back().text ==
          "enabled");
    CHECK(compile_ir("Input", {.script = probe}).nodes.back().text == "disabled");
}

TEST_CASE("diagnostics: source coordinates, error domains and native script failures") {
    using namespace typiset;
    auto failure = [&](auto operation) -> Diagnostic {
        try {
            operation();
        } catch (const typiset::Error& error) {
            CHECK(format_diagnostic(error.diagnostic()) == error.what());
            return error.diagnostic();
        }
        throw std::runtime_error("expected a structured error");
    };
    const auto source = failure([] { compile("one\r\n中\x01"); });
    CHECK(source.code == ErrorCode::source);
    CHECK(source.location.line.value_or(0) == 2);
    CHECK(source.location.column.value_or(0) == 2);
    CHECK(source.location.byte_offset.value_or(0) == 8);
    CHECK(source.message == "reserved input character");
    const auto invalid = failure([] { compile("x\r\xff"); });
    CHECK(invalid.code == ErrorCode::encoding);
    CHECK(invalid.location.line.value_or(0) == 2);
    CHECK(invalid.location.column.value_or(0) == 1);
    CHECK(invalid.location.byte_offset.value_or(0) == 2);
    CHECK(failure([] { lower_ir({}); }).code == ErrorCode::ir);
    CHECK(failure([] { decode("bad"); }).code == ErrorCode::document);
    CHECK(failure([] { render_math("{"); }).code == ErrorCode::math);
    const auto native = failure([] { compile("x", {.script = "typiset.math.render('{')"}); });
    CHECK(native.code == ErrorCode::math);
    const auto script = failure([] {
        compile(
            "x",
            {.script = "try { typiset.math.render('{') } catch (e) {} throw new Error('other')"});
    });
    CHECK(script.code == ErrorCode::script);
    CHECK(script.location.source == "build.js");
    CHECK(script.message.find("other") != std::string::npos);
}

TEST_CASE("diagnostics: recover independent errors and keep warning-only snapshots") {
    using namespace typiset;
    const auto invalid =
        compile_report("a\x01\r\n中\xff\n\x02", {.script = "throw Error('must not run')"});
    CHECK(!invalid.result.has_value());
    REQUIRE(invalid.diagnostics.size() == 3);
    CHECK(invalid.diagnostics.at(1).code == ErrorCode::encoding);
    CHECK(invalid.diagnostics.at(1).location.column.value_or(0) == 2);
    CHECK(invalid.diagnostics.back().location.line.value_or(0) == 3);
    CHECK(!invalid.diagnostics.front().suggestion.empty());

    const auto notes =
        compile_report("@article\n# Title\n\nText [^one] [^two].\n\n[^three]: Unused.");
    CHECK(!notes.result.has_value());
    REQUIRE(notes.diagnostics.size() == 3);
    CHECK(notes.diagnostics.front().code == ErrorCode::link);
    CHECK(notes.diagnostics.back().message == "unreferenced footnote three");
    const auto equations = compile_report(R"(See \eqref{one} and \eqref{two}.)");
    CHECK(!equations.result.has_value());
    REQUIRE(equations.diagnostics.size() == 2);
    CHECK(equations.diagnostics.front().code == ErrorCode::math);
    const std::string input = "# Title\n\n### Section\n\nText.";
    const auto warning = compile_report(input);
    REQUIRE(warning.result.has_value());
    REQUIRE(warning.diagnostics.size() == 1);
    CHECK(warning.diagnostics.front().severity == Severity::warning);
    CHECK(encode(warning.result->document) == encode(compile(input)));
    const auto bounded = compile_report(std::string(150, '\x01'));
    CHECK(!bounded.result.has_value());
    REQUIRE(bounded.diagnostics.size() == 101);
    CHECK(bounded.diagnostics.back().code == ErrorCode::limit);
}
