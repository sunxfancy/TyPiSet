#include "incremental.hpp"
#include <typiset/book.hpp>
#include <typiset/article_session.hpp>
#include <zeroerr/assert.h>
#include <zeroerr/unittest.h>
#include <stdexcept>

TEST_CASE("article previews reuse untouched paragraphs while recomputing final destinations") {
    using namespace typiset;
    auto doc = compile("@article\n# Paper\n## Intro\nAlpha\n\nBeta\n\nGamma");
    ArticleSession preview(doc);
    Target t{260, 240};
    CHECK(pdf(preview.reflow(t)) == pdf(layout(doc, t)));
    CHECK(preview.reused_paragraphs() == 0);
    auto changed = doc.blocks.at(3);
    for (int i = 0; i < 240; ++i) {
        changed.text += " more";
    }
    changed.appearance.size = 14;
    preview.replace_paragraph(3, changed);
    doc.blocks[3] = changed;
    auto result = preview.reflow(t);
    CHECK(result.pages.size() > 1);
    CHECK(preview.reused_paragraphs() == 2);
    CHECK(pdf(result) == pdf(layout(doc, t)));
    changed.appearance.size = 1000;
    bool failed = false;
    try {
        preview.replace_paragraph(3, changed);
    } catch (const std::runtime_error&) {
        failed = true;
    }
    CHECK(failed);
    CHECK(pdf(preview.reflow(t)) == pdf(result));
    CHECK(preview.reused_paragraphs() == 3);
    t = {612, 792};
    CHECK(pdf(preview.reflow(t)) == pdf(layout(doc, t)));
    CHECK(preview.reused_paragraphs() == 0);
    ArticleSession off(doc, 0);
    off.reflow(t);
    off.reflow(t);
    CHECK(off.reused_paragraphs() == 0);
}

TEST_CASE("incremental plans: changed text, inserted lines and convergence at a page break") {
    using namespace typiset;
    std::string source = "@article\n# Results\n## Trial\n";
    for (int i = 0; i < 150; ++i) {
        source +=
            "\nParagraph " + std::to_string(i) +
            " gives several observations about the experiment and checks the number of samples.\n";
    }
    auto doc = compile(source);
    doc.blocks.at(92).appearance.breaks.before = 2;
    ArticleSession session(doc);
    const Target target{360, 280};
    auto first = session.reflow(target);
    CHECK(first.pages.size() > 8);
    CHECK(session.reused_page_plans() == 0);
    const auto plans = session.computed_page_plans();
    auto same = doc.blocks.at(48);
    same.appearance.color = 0x104581;
    session.replace_paragraph(48, same);
    CHECK(pdf(session.reflow(target)) == pdf(layout(session.document(), target)));
    CHECK(session.reused_page_plans() == plans);
    CHECK(session.computed_page_plans() == 0);
    for (int i = 0; i < 40; ++i) {
        same.text += " Extra content.";
    }
    session.replace_paragraph(48, same);
    CHECK(pdf(session.reflow(target)) == pdf(layout(session.document(), target)));
    CHECK(session.reused_page_plans() > plans / 3);
    CHECK(session.computed_page_plans() > 0);
    session.reflow({320, 480});
    CHECK(session.reused_page_plans() == 0);
}

TEST_CASE("incremental plans: mixed page constraints and edits match clean PDF output") {
    using namespace typiset;
    std::string source = "@article\n@page 420 280 22 2 10\n# Test\n## Section\nFirst[^x].\n";
    for (int i = 0; i < 60; ++i) {
        source += "\nReflow should not change the location of any anchor by accident.\n";
    }
    source += "\n[^x]: Supporting observation.";
    ArticleSession session(compile(source));
    unsigned seed = 73;
    for (int i = 0; i < 65; ++i) {
        seed = seed * 1664525u + 1013904223u;
        auto index = 3 + seed % 60;
        auto b = session.document().blocks.at(index);
        b.text = std::string(1 + seed % 160, 'a');
        b.appearance.size = 8 + int(seed % 6);
        b.appearance.breaks.before = (seed >> 8) % 8 < 2 ? 1 + int(seed % 2) : 0;
        b.appearance.breaks.inside = int((seed >> 10) % 2);
        b.appearance.column_span = (seed >> 15) % 9 == 0 ? 2 : 0;
        session.replace_paragraph(index, b);
        const Target t{420, 280};
        const auto fresh = pdf(layout(session.document(), t));
        const auto reused = pdf(session.reflow(t));
        CHECK(bool(fresh == reused));
    }
}

TEST_CASE("article updates retain shifted measurements and invalidate changed inputs") {
    using namespace typiset;
    const Target target{360, 280};
    auto doc =
        compile("@article\n@page 360 280 20 1 10\n# Paper\n## Intro\nAlpha\n\nBeta\n\nGamma");
    ArticleSession session(doc);
    auto check = [&](size_t expected) {
        CHECK(pdf(session.reflow(target)) == pdf(layout(doc, target)));
        CHECK(session.reused_paragraphs() == expected);
    };
    check(0);
    auto added = doc.blocks.at(3);
    added.text = "Inserted";
    doc.blocks.insert(doc.blocks.begin() + 3, added);
    session.update_document(doc);
    check(3);
    doc.blocks.erase(doc.blocks.begin() + 3);
    session.update_document(doc);
    check(3);
    doc.blocks[2].text = "Updated";
    doc.blocks[4].appearance.color = 0x103040;
    session.update_document(doc);
    check(1);
    session.replace_paragraph(3, doc.blocks[3]);
    check(3);
    auto invalid = doc;
    invalid.blocks[3].appearance.size = 1000;
    bool rejected = false;
    try {
        session.update_document(invalid);
    } catch (const std::runtime_error&) {
        rejected = true;
    }
    CHECK(rejected);
    check(3);
    doc.profiles.at(0).margin += 10;
    session.update_document(doc);
    check(0);
    session.clear_cache();
    check(0);
    CHECK(session.reused_page_plans() == 0);
    check(3);
}

TEST_CASE("watch compilation reuses inline parsing and formula rendering across revisions") {
    using namespace typiset;
    CompileCache cache;
    const std::string prefix = "@article\n# Paper\n## Intro\n";
    auto build = [&](const std::string& body) {
        auto ir = compile_ir(prefix + body);
        auto doc = lower_incremental(ir, cache);
        CHECK(encode(doc) == encode(lower_ir(ir)));
    };
    build("Alpha $x+1$\n\nBeta");
    CHECK(cache.reused_paragraphs == 0);
    CHECK(cache.reused_formulas == 0);
    build("Inserted\n\nAlpha $x+1$\n\nChanged");
    CHECK(cache.reused_paragraphs > 0);
    CHECK(cache.reused_formulas == 1);
    build("Inserted\n\nAlpha $x+2$\n\nChanged");
    CHECK(cache.reused_formulas == 0);
}

TEST_CASE("watch patches only independent prose and preserves clean book bytes") {
    using namespace typiset;
    CompileCache cache;
    const std::string prefix = "@article\n# Paper\n## Intro\nSame\n\n";
    Stylesheet sheet;
    auto build = [&](const std::string& body, bool reuse) {
        auto ir = incremental_ir(prefix + body, cache.source, {}, sheet);
        CHECK(cache.source.reused == reuse);
        auto doc = lower_incremental(ir, cache);
        auto bytes = incremental_book(ir, doc, {}, {}, {}, cache.book);
        auto fresh = compile_ir(prefix + body, {.styles = sheet});
        CHECK(bytes == encode_book(fresh, lower_ir(fresh)));
        if (reuse) {
            CHECK(cache.book.frames.reused > 0);
        }
    };
    build("Same\n\nLast", false);
    build("Changed\n\nLast", true);
    build("Changed again.\n\nEdited", true);
    build("Changed again.\n\nEdited\n", false);
    build("Changed again.\n\nEdited $a+b$\n", false);
    build("New text\n\nEdited $a+b$\n", true);
    sheet.css = "p { color: #123456; }";
    build("New text\n\nEdited $a+b$\n", false);
    build("Next text\n\nEdited $a+b$\n", true);
    build("## New heading\n\nNext text\n\nEdited $a+b$\n", false);
    build("First line\nSecond line", false);
    build("Modified\nSecond line", false);
}

TEST_CASE("cached outlines still reject bad metrics and modified path data") {
    using namespace typiset;
    auto doc = compile("@article\n# Test\n## Intro\nAlpha $x+1$");
    OutlineCache outlines;
    OutlineScope scope(&outlines);
    validate(doc);
    auto& formula = doc.blocks.back().formulas.at(0);
    CHECK(outlines.contains(formula.paths));
    const auto width = formula.width;
    auto rejected = [&] {
        try {
            validate(doc);
        } catch (const std::runtime_error&) {
            return true;
        }
        return false;
    };
    formula.width = 0;
    CHECK(rejected());
    formula.width = width;
    formula.paths += " m";
    CHECK(rejected());
    CHECK(!outlines.contains(formula.paths));
}

TEST_CASE("watch book indexes reuse independent layouts across sizes and revisions") {
    using namespace typiset;
    const Target small{320, 260};
    const Target large{595, 842};
    const std::string prefix = "@article\n@page 320 260 22 1 11\n@page 595 842 52 1 12\n"
                               "# Paper\n## Intro\n";
    std::string text;
    for (int i = 0; i < 60; ++i) {
        text += "Paragraph " + std::to_string(i) + " with supporting details.\n\n";
    }
    BookCache cache;
    auto check = [&](const std::string& source, const std::vector<Target>& targets, size_t reused) {
        auto ir = compile_ir(source);
        auto doc = lower_ir(ir);
        const auto fresh = encode_book(ir, doc, {.targets = targets});
        const auto updated = incremental_book(ir, std::move(doc), targets, {}, {}, cache);
        CHECK(updated == fresh);
        CHECK(cache.reused_measurements == reused);
    };
    check(prefix + text, {}, 0);
    check(prefix + text, {large, small}, 120);
    CHECK(cache.reused_plans > 0);
    check(prefix + "Extra paragraph\n\n" + text, {}, 120);
    check(prefix + text, {}, 120);
    auto changed = prefix;
    changed.replace(changed.find("22"), 2, "30");
    check(changed + text, {}, 60);
    check(changed + text, {large}, 0);
    check(changed + text, {large}, 60);
    check("Plain document", {large}, 0);
    CHECK(!cache.session);
    check(prefix + text, {}, 0);
}

TEST_CASE("article session invalidates edits in all retained sizes and evicts the oldest") {
    using namespace typiset;
    ArticleSession session(compile("@article\n# Test\n## Intro\nOne\n\nTwo"), 1024 * 1024, 2);
    auto check = [&](Target target, size_t expected) {
        const auto result = session.reflow(target);
        CHECK(pdf(result) == pdf(layout(session.document(), target)));
        CHECK(session.reused_paragraphs() == expected);
    };
    const Target a{360, 400};
    const Target b{400, 500};
    check(a, 0);
    check(b, 0);
    auto edit = session.document().blocks.at(2);
    edit.text = "Changed";
    session.replace_paragraph(2, edit);
    check(b, 1);
    check(a, 1);
    check({595, 842}, 0);
    check(a, 2);
    check(b, 0);
    session.clear_cache();
    check(a, 0);
    check(b, 0);
}
