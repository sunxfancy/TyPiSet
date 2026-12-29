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
