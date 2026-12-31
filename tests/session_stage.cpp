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
