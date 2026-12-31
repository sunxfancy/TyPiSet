#include <typiset/structure.hpp>
#include <typiset/flow.hpp>
#include <stdexcept>
#include <algorithm>
#include <zeroerr/assert.h>
#include <zeroerr/unittest.h>

TEST_CASE("layout: shared paragraph spacing collapses positive margins") {
    auto doc = typiset::compile("One\n\nTwo\n\nThree");
    doc.blocks.at(0).appearance.paragraph.line_height = 23;
    doc.blocks.at(0).appearance.paragraph.margin_bottom = 11;
    doc.blocks.at(1).appearance.paragraph.margin_top = 7;
    doc.blocks.at(1).appearance.paragraph.line_height = 17;
    doc.blocks.at(2).appearance.paragraph.margin_top = 0;
    const auto result = typiset::layout(doc, {300, 500});
    const auto& page = result.pages.at(0);
    CHECK(page.at(1).y - page.at(0).y == 34);
    CHECK(page.at(2).y - page.at(1).y == 17);
}

TEST_CASE("layout: no trailing or initial margin overflows a page") {
    auto doc = typiset::compile("One\n\nTwo");
    for (auto& block : doc.blocks) {
        block.appearance.paragraph.margin_top = 200;
        block.appearance.paragraph.margin_bottom = 200;
    }
    const auto result = typiset::layout(doc, {240, 140});
    CHECK(result.pages.size() == 2);
    CHECK(result.pages.at(0).at(0).text == "One");
    CHECK(result.pages.at(1).at(0).text == "Two");
    CHECK(result.pages.at(0).at(0).y == result.pages.at(1).at(0).y);
}

TEST_CASE("pagination: target-specific widows and orphans move actual paragraph lines") {
    using namespace typiset;
    Stylesheet sheet;
    sheet.pages.push_back({{120, 120}, 20, 1, 10});
    sheet.pages.push_back({{121, 120}, 20, 1, 10});
    sheet.css = R"(document {widows:3;orphans:3;}
                 p {font-size:10pt;line-height:16pt;margin-top:0;}
                 @media(max-width:120pt){p{widows:1;orphans:1;}})";
    // Each 12-digit word occupies 60pt of an 80pt column. Five lines fit.
    const std::string word = "123456789012";
    auto lines = [&](int count) {
        std::string text = word;
        for (int i = 1; i < count; ++i) {
            text += " " + word;
        }
        return text;
    };
    for (int first : {0, 3}) {
        auto source = (first ? lines(first) + "\n\n" : "") + lines(6);
        auto doc = decode(encode(compile(source, {.styles = sheet})));
        auto narrow = layout(doc, {120, 120});
        auto wide = layout(doc, {121, 120});
        auto count = [&](const auto& page) {
            int n = 0;
            for (const auto& line : page) {
                if (line.text == word) {
                    ++n;
                }
            }
            return n;
        };
        CHECK(count(narrow.pages.front()) == 5);
        CHECK(count(wide.pages.front()) == 3);
        CHECK(count(wide.pages.back()) == 3);
        CHECK(wide.pages.size() == size_t(first ? 3 : 2));
    }
}

TEST_CASE("pagination: impossible keeps progress and invalid line counts fail") {
    using namespace typiset;
    Stylesheet sheet;
    for (auto value : {"0", "-1", "1.5", "256", "3pt"}) {
        sheet.css = std::string("p{orphans:") + value + ";}";
        bool rejected = false;
        try {
            compile_ir("One", {.styles = sheet});
        } catch (const std::runtime_error&) {
            rejected = true;
        }
        CHECK(rejected);
    }
    sheet.pages.push_back({{120, 120}, 20, 1, 10});
    sheet.css = "p{widows:255;orphans:255;line-height:16pt;}";
    auto doc =
        compile("123456789012 123456789012 123456789012 123456789012 123456789012 123456789012",
                {.styles = sheet});
    auto result = layout(doc, {120, 120});
    CHECK(result.pages.size() == 2);
    CHECK(result.pages[0].size() == 6);
    CHECK(result.pages[1].size() == 2);
}

TEST_CASE("view: reordered and repeated blocks share a source across both layouts") {
    using namespace typiset;
    const Target target{120, 120};
    Document doc;
    doc.profiles.push_back({target, 24, 1, 12});
    doc.blocks = {{0, "First"}, {0, "Omitted"}, {0, "1234567890  abcdefghij"}};
    const LogicalView original(doc);
    const auto view = original.select({2, 0, 2});
    CHECK(original.original());
    CHECK(!view.original());
    CHECK(&view.document() == &original.document());
    CHECK(original.source_block(0) == 0);
    CHECK(pdf(paginate(original, target)) == pdf(layout(doc, target)));

    const auto pages = paginate(view, target);
    const auto scroll = continuous(view, {120, 24, 12});
    CHECK(pages.pages.size() > 1);
    CHECK(scroll.fragments.size() == 5);
    CHECK(scroll.height > target.height);
    const size_t occurrences[] = {0, 0, 1, 2, 2};
    const size_t blocks[] = {2, 2, 0, 2, 2};
    const size_t starts[] = {0, 12, 0, 0, 12};
    const size_t ends[] = {10, 22, 5, 10, 22};
    size_t i = 0;
    for (const auto& page : pages.pages) {
        for (const auto& line : page) {
            if (i >= 5) {
                throw std::runtime_error("unexpected extra line in selected view");
            }
            const auto& fragment = scroll.fragments.at(i);
            CHECK(fragment.occurrence == occurrences[i]);
            CHECK(fragment.block == blocks[i]);
            CHECK(fragment.begin == starts[i]);
            CHECK(fragment.end == ends[i]);
            CHECK(fragment.line.text ==
                  doc.blocks.at(blocks[i]).text.substr(starts[i], ends[i] - starts[i]));
            CHECK(fragment.line.text == line.text);
            CHECK(fragment.line.x == line.x);
            CHECK(fragment.line.size == line.size);
            ++i;
        }
    }
    CHECK(i == scroll.fragments.size());
    CHECK(continuous(view, {240}).fragments.size() == 3);
}

TEST_CASE("view: viewport intersects half-open line bands and skips paragraph gaps") {
    using namespace typiset;
    Document doc;
    doc.blocks = {{0, "Alpha"}, {0, "Beta"}};
    const LogicalView view(doc);
    const auto scroll = continuous(view, {240});
    for (int y = 0; y <= scroll.height; ++y) {
        const auto lines = viewport(view, {240}, y, y + 19);
        const auto expected = scroll.visible(y, y + 19);
        CHECK(lines.size() == expected.size());
        for (size_t i = 0; i < expected.size(); ++i) {
            CHECK(lines.at(i).top == expected[i].top);
            CHECK(lines.at(i).line.text == expected[i].line.text);
        }
    }
    const auto& first = scroll.fragments.at(0);
    const auto& last = scroll.fragments.at(1);
    CHECK(first.bottom < last.top);
    CHECK(scroll.visible(0, first.top).empty());
    CHECK(scroll.visible(first.bottom, last.top).empty());
    CHECK(scroll.visible(first.bottom - 1, last.top + 1).size() == 2);
    CHECK(scroll.visible(last.top, last.bottom).size() == 1);
    CHECK(scroll.visible(last.top, last.bottom).data() == &last);
    CHECK(scroll.visible(last.bottom, scroll.height).empty());
    CHECK(scroll.visible(first.top, first.top).empty());
    CHECK(scroll.visible(last.bottom, first.top).empty());
}

TEST_CASE("view: reject invalid selection and geometry without losing rich pagination") {
    using namespace typiset;
    auto rejected = [](auto operation) {
        try {
            operation();
        } catch (const typiset::Error&) {
            return true;
        }
        return false;
    };
    Document doc;
    doc.blocks = {{0, "Plain"}};
    const LogicalView view(doc);
    CHECK(rejected([&] { view.select({}); }));
    CHECK(rejected([&] { view.select({1}); }));
    CHECK(rejected([&] { view.select_occurrences({}); }));
    CHECK(rejected([&] { view.select_occurrences({1}); }));
    CHECK(rejected([&] { view.select_occurrences(std::vector<size_t>(100001)); }));
    CHECK(rejected([&] { view.source_block(1); }));
    CHECK(rejected([&] { continuous(view, {119}); }));
    CHECK(rejected([&] { continuous(view, {120, 55}); }));
    CHECK(rejected([&] { continuous(view, {120, -1}); }));
    CHECK(rejected([&] { continuous(view, {120, 12, 0}); }));

    const auto paper = compile("@article\n# Paper\n## Section\nSome text.");
    const LogicalView article(paper);
    const Target target{320, 600};
    CHECK(pdf(paginate(article, target)) == pdf(layout(paper, target)));
    CHECK(rejected([&] { LogicalView::compose({}, {{0, 0}}); }));
    CHECK(rejected([&] { LogicalView::compose({view}, {{1, 0}}); }));
    CHECK(rejected([&] { LogicalView::compose({view, view}, {{1, 1}}); }));
    CHECK(rejected([&] { LogicalView::compose({view, article}, {{1, 0}}); }));
    CHECK(rejected([&] { LogicalView::compose({view.select({0})}, {{0, 0}}); }));
    CHECK(rejected([&] { article.select({0}); }));
    CHECK(rejected([&] { continuous(article, {320}); }));
}

TEST_CASE("view: interleave snapshots and preserve origins after inputs expire") {
    using namespace typiset;
    const auto view = [] {
        Document a;
        Document b;
        a.blocks = {{0, "Alpha"}};
        b.blocks = {{0, "0123456789abcdefghij"}};
        a.profiles.push_back({{120, 120}, 24, 1, 12});
        return LogicalView::compose({LogicalView(a), LogicalView(b)}, {{1, 0}, {0, 0}, {1, 0}});
    }();
    const auto scroll = continuous(view, {120, 24, 12});
    const auto pages = paginate(view, {120, 120});
    CHECK(scroll.fragments.size() == 5);
    size_t i = 0;
    for (const auto& page : pages.pages) {
        for (const auto& line : page) {
            const auto& f = scroll.fragments.at(i);
            CHECK(f.source == (i == 2 ? 0u : 1u));
            CHECK(f.block == 0);
            CHECK(f.occurrence == (i < 2 ? 0u : i == 2 ? 1u : 2u));
            CHECK(line.text ==
                  view.document(f.source).blocks.at(f.block).text.substr(f.begin, f.end - f.begin));
            CHECK(line.text == f.line.text);
            ++i;
        }
    }
    CHECK(i == 5);
    const auto& last = scroll.fragments.back();
    const auto visible = viewport(view, {120, 24, 12}, last.top, last.bottom);
    CHECK(visible.at(0).source == 1);
    CHECK(visible.at(0).occurrence == 2);
}

TEST_CASE("structure: skipped levels, peers and root boundaries") {
    using namespace typiset;
    Document doc;
    doc.blocks = {{0, "Intro"}, {1, "A"}, {3, "B"}, {0, "Body"}, {3, "C"}, {2, "D"}, {1, "E"}};
    DocumentSnapshot book(doc, "book", "v1", {"intro", "a", "b", "body", "c", "d", "e"});
    CHECK(!book.extent(0).parent.has_value());
    CHECK(book.extent(0).end == 1);
    CHECK(book.extent(1).end == 6);
    CHECK(book.extent(2).parent.value() == 1);
    CHECK(book.extent(2).end == 4);
    CHECK(book.extent(3).parent.value() == 2);
    CHECK(book.extent(4).parent.value() == 1);
    CHECK(book.extent(4).end == 5);
    CHECK(book.extent(5).parent.value() == 1);
    CHECK(!book.extent(6).parent.has_value());
    CHECK(book.extent(6).end == 7);
    CHECK(book.resolve(book.reference(3)) == 3);
}

TEST_CASE("structure: pinned selections survive catalog lifetime and distinguish moved blocks") {
    using namespace typiset;
    const auto result = [] {
        Document a;
        Document b;
        a.blocks = {{1, "Chapter"}, {0, "Old"}, {1, "Next"}};
        b.blocks = {{0, "New"}, {1, "Chapter"}};
        DocumentCatalog catalog;
        catalog.add({a, "M", "1", {"ch", "body", "next"}});
        catalog.add({b, "M", "2", {"body", "ch"}});
        catalog.add({a, "T", "1", {"ch", "body", "next"}});
        return catalog.compose({{{"M", "1", "ch"}, Scope::subtree},
                                {{"M", "2", "body"}},
                                {{"T", "1", "ch"}},
                                {{"M", "1", "body"}}});
    }();
    const auto subset = result.select_occurrences({3, 2, 4}).select_occurrences({1, 0, 1});
    CHECK(subset.reference(0) == result.reference(2));
    CHECK(subset.reference(1) == result.reference(3));
    CHECK(subset.reference(2) == subset.reference(0));
    CHECK(&subset.view().document(0) == &result.view().document(0));
    const auto selected = continuous(subset.view(), {320});
    CHECK(selected.fragments.size() == 3);
    CHECK(selected.fragments.at(2).occurrence == 2);
    CHECK(selected.fragments.at(2).source == result.view().origin(2).source);
    CHECK(paginate(subset.view(), {320, 600}).pages.at(0).at(0).text == "New");

    const auto lines = continuous(result.view(), {320});
    CHECK(lines.fragments.size() == 5);
    CHECK(lines.fragments.at(1).line.text == "Old");
    CHECK(lines.fragments.at(2).line.text == "New");
    CHECK(result.reference(1) == result.reference(4));
    CHECK(result.reference(2).revision == "2");
    CHECK(result.reference(3).document == "T");
    CHECK(result.view().origin(4).source == 0);
    CHECK(paginate(result.view(), {320, 600}).pages.at(0).size() == 5);
}

TEST_CASE("structure: reject ambiguous keys and unresolved references") {
    using namespace typiset;
    auto fails = [](auto op) {
        try {
            op();
        } catch (const typiset::Error&) {
            return true;
        }
        return false;
    };
    Document doc;
    doc.blocks = {{1, "A"}, {0, "B"}};
    CHECK(fails([&] { DocumentSnapshot(doc, "", "1", {"a", "b"}); }));
    CHECK(fails([&] { DocumentSnapshot(doc, "M", "1", {"a", "a"}); }));
    CHECK(fails([&] { DocumentSnapshot(doc, "M", "1", {"a"}); }));
    DocumentCatalog catalog;
    catalog.add({doc, "M", "1", {"a", "b"}});
    CHECK(fails([&] { catalog.add({doc, "M", "1", {"b", "a"}}); }));
    CHECK(fails([&] { catalog.compose({{{"M", "2", "a"}}}); }));
    CHECK(fails([&] { catalog.compose({{{"M", "1", "a"}}, {{"M", "1", "gone"}}}); }));
    CHECK(fails([&] {
        catalog.compose(std::vector<Selection>(50001, Selection{{"M", "1", "a"}, Scope::subtree}));
    }));
}

TEST_CASE("structure: repeated footnote links retain source spans and math children") {
    using namespace typiset;
    auto doc = decode(encode(compile(
        "@article\n# Notes\n## Analysis\nFirst[^b] and again[^b].\n\n[^b]: Note with $x$.")));
    std::vector<std::string> keys;
    for (size_t i = 0; i < doc.blocks.size(); ++i) {
        keys.push_back(std::to_string(i));
    }
    DocumentCatalog catalog;
    catalog.add({std::move(doc), "notes", "1", keys});
    auto book = catalog.snapshot({"notes", "1", "0"});
    const auto nodes = book->semantics();
    const auto links = book->relations();
    CHECK(links.size() == 2);
    if (links.size() != 2) {
        throw std::runtime_error("expected two note links");
    }
    auto note = links[0].target.value();
    CHECK(links[1].target.value() == note);
    CHECK(links[0].kind == RelationKind::note);
    CHECK(nodes[note].kind == SemanticKind::footnote);
    CHECK(nodes[note].incoming.size() == 2);
    CHECK(nodes[note].incoming.at(1) == 1);
    CHECK(nodes[links[0].source].outgoing.at(0) == 0);
    const auto& spans = book->view().document().blocks.at(links[0].source).links;
    CHECK(spans.at(links[0].link).end <= spans.at(links[1].link).start);
    const auto& formula = nodes[nodes[note].children.at(0)];
    CHECK(formula.kind == SemanticKind::formula);
    CHECK(formula.parent.value() == note);
    CHECK(book->view().document().blocks.at(note).formulas.at(formula.slot).tex == "x");
}

TEST_CASE("structure: table extent, figure resource, cyclic and external links") {
    using namespace typiset;
    Document doc;
    doc.blocks = {{1, "Title"},
                  {0, "|a|b|", Role::table_head},
                  {0, "|c|d|", Role::table_row},
                  {0, "|e|f|", Role::table_row},
                  {0, "Image", Role::figure},
                  {0, "See website"}};
    doc.blocks[4].image = {1, 1, "rgb"};
    doc.blocks[0].component.anchor = "title";
    doc.blocks[5].component.anchor = "see";
    doc.blocks[0].links = {{0, 5, "see"}};
    doc.blocks[5].links = {{0, 3, "title"}, {4, 11, "https://github.com/example/repo"}};
    DocumentSnapshot book(doc, "M", "1", {"h", "t", "r", "s", "fig", "see"});
    auto nodes = book.semantics();
    CHECK(book.root_nodes().size() == 1);
    CHECK(nodes[1].kind == SemanticKind::table);
    CHECK(nodes[1].children.size() == 2);
    CHECK(book.extent(1).end == 4);
    CHECK(nodes[3].parent.value() == 1);
    CHECK(nodes[4].parent.value() == 0);
    CHECK(nodes[nodes[4].children.at(0)].kind == SemanticKind::raster);
    CHECK(book.relations().size() == 3);
    CHECK(book.relations()[nodes[0].incoming.at(0)].source == 5);
    CHECK(book.relations()[nodes[5].incoming.at(0)].source == 0);
    CHECK(book.relations()[2].kind == RelationKind::external);
    CHECK(!book.relations()[2].target.has_value());
}

TEST_CASE("flow: full-height exclusion union, ties, retry and gap collapse") {
    using namespace typiset::flow;
    RegionCursor area({{10, 10, 100, 100}, {{55, 22, 25, 20}, {40, 22, 20, 20}, {0, 42, 200, 10}}});
    CHECK(area.probe(12, 1)->width == 100);
    CHECK(area.probe(13, 1)->width == 30);
    CHECK(area.probe(13, 1)->x == 10);
    CHECK(area.bottom() == 10);
    CHECK(area.take(16, 30, 20)->y == 10);
    CHECK(area.bottom() == 26);
    CHECK(area.take(16, 31)->y == 52);
    CHECK(area.take(16, 10, 3)->y == 71);
    CHECK(!area.take(24, 1));
    CHECK(area.bottom() == 87);
    CHECK(area.take(23, 100)->y == 87);
    CHECK(!area.take(1, 1));
}

TEST_CASE("flow: resume across unequal, blocked and offset frames, preserve checkpoints") {
    using namespace typiset;
    Document d;
    d.blocks = {{0, "0123456789abcdefghijklmnop"}};
    LogicalView view(d);
    flow::TextFlow thread(view);
    const flow::Region wide{{10, 10, 72, 16}, {}};
    const flow::Region narrow{{150, 32, 36, 32}, {}};
    auto first = thread.fill(wide);
    CHECK(first.at(0).line.text == "0123456789");
    const auto checkpoint = thread.position();
    auto branch = thread;
    CHECK(thread.fill({{0, 0, 10, 100}, {{0, 0, 10, 100}}}).empty());
    CHECK(thread.position() == checkpoint);
    auto second = thread.fill(narrow);
    CHECK(second.at(0).line.text == "abcde");
    CHECK(second.at(1).line.text == "fghij");
    CHECK(second.at(1).line.x == 150);
    CHECK(second.at(1).top == 48);
    CHECK(branch.fill(wide).at(0).line.text == "abcdefghij");
    CHECK(thread.position() == branch.position());
    CHECK(thread.fill(wide).at(0).line.text == "klmnop");
    CHECK(thread.done());
    CHECK(thread.fill(wide).empty());
    const flow::Region frames[] = {wide, narrow};
    const auto pages = flow::paginate(view, {200, 120}, frames);
    CHECK(pages.pages.size() == 2);
    CHECK(pages.pages[0].at(2).text == "fghij");
    CHECK(pages.pages[1].at(0).text == "klmnop");
    bool failed = false;
    try {
        const flow::Region blocked[] = {{{0, 0, 20, 15}, {}}};
        flow::paginate(view, {200, 120}, blocked);
    } catch (const std::runtime_error&) {
        failed = true;
    }
    CHECK(failed);
}

TEST_CASE("flow: generated columns are editable ordered regions") {
    using namespace typiset;
    const Target target{420, 180};
    Document doc;
    doc.blocks = {{0, std::string(900, 'a')}};
    for (int count : {1, 2, 3, 4}) {
        doc.profiles = {{target, 12, count, 12}};
        LogicalView view(doc);
        auto frames = flow::columns({{12, 12, 396, 156}, {}}, count, 16);
        CHECK(frames.size() == size_t(count));
        CHECK(pdf(flow::paginate(view, target, frames)) == pdf(layout(doc, target)));
        std::reverse(frames.begin(), frames.end());
        const auto result = flow::paginate(view, target, frames);
        CHECK(result.pages.at(0).at(0).x == frames.front().bounds.x);
    }
    auto frames = flow::columns({{10, 8, 160, 80}, {{46, 8, 88, 16}}}, 2, 16);
    flow::TextFlow thread{LogicalView(doc)};
    auto left = thread.fill(frames[0]);
    auto right = thread.fill(frames[1]);
    CHECK(left.at(0).line.text.size() == 5);
    CHECK(left.at(1).line.text.size() == 10);
    CHECK(right.at(0).line.x == 134);
    CHECK(right.at(1).line.x == 98);
}

#ifdef TYPISET_TEST_FONT
TEST_CASE("flow: Han shaping and byte ranges survive variable widths and exclusion bands") {
    using namespace typiset;
    const std::string text = "\u4e00\u4e8c\u4e09\u56db\u4e94\u516d\u4e03\u516b\u4e5d\u5341\u4e00"
                             "\u4e8c\u4e09\u56db\u4e94\u516d\u4e03\u516b";
    const LogicalView view(compile(text, {.fonts = {.regular = {TYPISET_TEST_FONT}}}));
    const flow::Region frames[] = {{{10, 10, 60, 13}, {}}, {{85, 20, 50, 26}, {{85, 20, 20, 13}}}};
    flow::TextFlow thread(view, 10);
    std::string joined;
    while (!thread.done()) {
        auto before = thread.position();
        for (const auto& area : frames) {
            for (auto& f : thread.fill(area)) {
                CHECK(f.begin == joined.size());
                CHECK(f.line.text == text.substr(f.begin, f.end - f.begin));
                CHECK(!f.line.runs.empty());
                joined += f.line.text;
            }
        }
        if (thread.position() == before) {
            throw std::runtime_error("stalled Han flow");
        }
    }
    CHECK(joined == text);
    auto pages = flow::paginate(view, {160, 120}, frames, 10);
    CHECK(pages.pages.size() == 2);
    CHECK(pages.pages[0].at(1).x == 105);
    CHECK(pages.pages[0].at(1).text.size() == 9);
    CHECK(pdf(pages).find("/ToUnicode") != std::string::npos);
    auto scroll = continuous(view, {120, 10, 10});
    CHECK(scroll.fragments.size() == 2);
    CHECK(viewport(view, {120, 10, 10}, 23, 36).at(0).begin == scroll.fragments.at(1).begin);
}
#endif

TEST_CASE("flow: polygon interiors, concave exclusions, ellipse and mask share line fitting") {
    using namespace typiset::flow;
    Region triangle{{0, 0, 100, 100}, {}};
    const Point taper[] = {{0, 0}, {100, 0}, {50, 100}};
    triangle.clip_polygon(taper);
    RegionCursor inside(triangle);
    CHECK(inside.take(20, 1)->width == 80);
    CHECK(inside.take(20, 1)->x == 20);
    CHECK(inside.take(20, 1)->width == 40);
    CHECK(!inside.take(20, 21));
    CHECK(inside.bottom() == 60);
    const Point arch[] = {
        {0, 0}, {100, 0}, {100, 50}, {80, 50}, {80, 10}, {20, 10}, {20, 50}, {0, 50}};
    Region shape{{0, 0, 100, 100}, {}};
    shape.exclude_polygon(arch);
    RegionCursor outside(shape);
    auto gap = outside.take(10, 50).value();
    CHECK(gap.y == 10);
    CHECK(gap.width == 60);
    CHECK(gap.x == 20);
    Region ellipse{{0, 0, 100, 100}, {}};
    ellipse.exclude_ellipse({0, 0, 60, 60});
    RegionCursor curve(ellipse);
    CHECK(curve.take(10, 1)->x < 60);
    CHECK(curve.take(20, 1)->x == 60);
    CHECK(curve.take(30, 1)->width == 40);
    CHECK(curve.take(10, 1)->width == 100);
    Region image{{0, 0, 8, 8}, {}};
    const unsigned char mask[] = {1, 1, 0, 0, 0, 1, 1, 0};
    image.exclude_mask({0, 0, 4, 2}, mask);
    RegionCursor pixels(image);
    CHECK(pixels.take(2, 1)->x == 3);
    CHECK(pixels.take(1, 1)->width == 8);
}

TEST_CASE(
    "flow: independent anchored stories follow text across pages and preserve fragment identity") {
    using namespace typiset;
    Document body;
    Document aside;
    body.blocks = {{0, "abcdefghij"}, {0, "second"}};
    aside.blocks = {{0, "margin note"}};
    flow::Story main{LogicalView(body), {{{10, 10, 72, 32}, {}}}};
    flow::Story note{LogicalView(aside), {{{100, 0, 80, 100}, {}}}, 12, flow::Anchor{0, 1}};
    flow::Story stories[] = {main, note};
    auto result = flow::compose({200, 120}, stories);
    CHECK(result.layout.pages.size() == 2);
    CHECK(result.fragments[0].size() == 1);
    CHECK(result.fragments[1].size() == 2);
    CHECK(result.fragments[1][0].top == result.fragments[1][1].top);
    CHECK(result.fragments[1][1].story == 1);
    CHECK(result.fragments[1][1].origin.block == 0);
    CHECK(result.layout.pages[1][1].text == "margin note");
    stories[0].regions[0].bounds.height = 80;
    result = flow::compose({200, 120}, stories);
    CHECK(result.layout.pages.size() == 1);
    CHECK(result.fragments[0].at(2).top == 32);
    CHECK(result.fragments[0].at(1).top == 32);
    stories[1].start = flow::Anchor{1, 0};
    bool failed = false;
    try {
        flow::compose({200, 120}, stories);
    } catch (const typiset::Error& error) {
        CHECK(error.code() == typiset::ErrorCode::argument);
        failed = true;
    }
    CHECK(failed);
}

TEST_CASE("flow: anchored raster defers, excludes later lines and reports overset") {
    using namespace typiset;
    Document body;
    body.blocks = {{0, "0123456789abcdefghijklmno"}};
    flow::Story s{LogicalView(body), {{{10, 10, 72, 16}, {}}, {{100, 12, 72, 32}, {}}}};
    s.floats.push_back({0, {1, 1, "rgb"}, 32, 12, flow::Side::right, 2});
    auto compose = [&] {
        return flow::compose({200, 120}, std::span(&s, 1));
    };
    auto out = compose();
    const auto& lines = out.layout.pages[0];
    CHECK(lines.size() == 4);
    CHECK(lines[0].text == "0123456789");
    CHECK(lines[1].draw_width == 32);
    CHECK(lines[1].x == 138);
    CHECK(lines[1].y == 14);
    CHECK(lines[2].text == "abcde");
    CHECK(lines[3].text == "fghijklmno");
    CHECK(out.fragments[0][1].floating.value() == 0);
    CHECK(out.fragments[0][1].region == 1);
    CHECK(out.fragments[0][2].begin == 10);
    CHECK(out.fragments[0][3].end == 25);
    CHECK(pdf(out.layout).find("/Image") != std::string::npos);
    s.floats[0].height = 80;
    bool failed = false;
    try {
        compose();
    } catch (const std::runtime_error&) {
        failed = true;
    }
    CHECK(failed);
}

TEST_CASE("flow: measured table retries, repeats headers and preserves rows") {
    using namespace typiset;
    Document doc;
    doc.blocks.push_back({0, "|Item|Value|", Role::table_head});
    for (int i = 0; i < 24; ++i) {
        doc.blocks.push_back({0, "|row" + std::to_string(i) + "|value|", Role::table_row});
    }
    const LogicalView view(doc);
    flow::Region frames[] = {
        {{5, 0, 40, 95}, {}}, {{190, 24, 160, 110}, {}}, {{5, 10, 108, 130}, {}}};
    flow::MeasuredFlow measured(view, {360, 160}, frames);
    auto miss = measured.split(0, 0);
    CHECK(miss.status == flow::SplitStatus::no_fit);
    CHECK(miss.end == 0);
    CHECK(miss.lines.empty());
    auto part = measured.split(0, 1);
    CHECK(part.end > 0);
    CHECK(part.end == measured.split(0, 1).end);
    CHECK(part.status == flow::SplitStatus::next_region);
    auto out = measured.paginate();
    CHECK(out.pages.size() > 1);
    int rows = 0;
    int headers = 0;
    int narrow = 0;
    int wide = 0;
    for (auto& page : out.pages) {
        for (auto& line : page) {
            if (line.text.starts_with("row")) {
                CHECK(line.text == "row" + std::to_string(rows));
                ++rows;
            }
            headers += line.text == "Item";
            if (line.text == "Value") {
                if (line.x < 190) {
                    narrow = line.x - 5;
                } else {
                    wide = line.x - 190;
                }
            }
        }
    }
    CHECK(rows == 24);
    CHECK(headers > 2);
    CHECK(narrow > 0);
    CHECK(wide - narrow == 26);
    CHECK(pdf(out) == pdf(flow::paginate(view, {360, 160}, frames)));
    for (int i = 0; i < 2; ++i) {
        if (i == 0) {
            frames[0].bounds.width = 1;
        } else {
            frames[0].bounds.width = 40;
            frames[0].exclusions.push_back({5, 0, 0, 4});
        }
        bool rejected = false;
        try {
            flow::paginate(view, {360, 160}, frames);
        } catch (const typiset::Error& error) {
            CHECK(error.code() == typiset::ErrorCode::argument);
            rejected = true;
        }
        CHECK(rejected);
    }
}

TEST_CASE("flow: forced page skips spare frames and keeps footnote with its call") {
    using namespace typiset;
    auto doc = compile("@article\n# Notes\nFirst[^a].\n\n[^a]: With $x$.");
    doc.blocks[1].appearance.breaks.before = 2;
    const flow::Region frames[] = {{{210, 8, 180, 140}, {}}, {{5, 20, 180, 120}, {}}};
    auto out = flow::paginate(LogicalView(doc), {400, 160}, frames);
    CHECK(out.pages.size() == 2);
    int notes = 0;
    for (const auto& line : out.pages.back()) {
        CHECK(line.x >= 210);
        CHECK(line.y <= 148);
        notes += line.anchor.starts_with("fn:");
    }
    CHECK(notes == 1);
    CHECK(pdf(out).find("/Subtype /Link") != std::string::npos);
}

TEST_CASE("flow: paragraph resumes by source byte across changing measures") {
    using namespace typiset;
    Document doc;
    std::string text;
    for (int i = 0; i < 100; ++i) {
        text += "term" + std::to_string(i) + " ";
    }
    text.pop_back();
    doc.blocks = {{0, text}};
    doc.blocks[0].links = {{0, int(text.size()), "start"}};
    doc.blocks[0].component.anchor = "start";
    const flow::Region frames[] = {{{8, 5, 84, 60}, {}}, {{110, 12, 240, 78}, {}}};
    LogicalView view(doc);
    flow::MeasuredFlow measured(view, {360, 140}, frames);
    auto part = measured.split(0, 0);
    auto wide = measured.split(part.end, 1);
    CHECK(wide.end == measured.split(part.end, 1).end);
    auto layout = measured.paginate();
    std::string actual;
    size_t narrow_max = 0;
    size_t wide_max = 0;
    int anchors = 0;
    for (auto& page : layout.pages) {
        for (auto& line : page) {
            if (!actual.empty()) {
                actual += ' ';
            }
            actual += line.text;
            auto& longest = line.x < 110 ? narrow_max : wide_max;
            longest = std::max(longest, line.text.size());
            anchors += line.anchor == "start";
            CHECK(!line.links.empty());
        }
    }
    CHECK(actual == text);
    CHECK(anchors == 1);
    CHECK(narrow_max > 0);
    CHECK(wide_max > narrow_max * 2);
    CHECK(pdf(layout) == pdf(measured.paginate()));
}

TEST_CASE("flow: inline math and repeated footnote calls survive width changes") {
    using namespace typiset;
    auto doc = compile("@article\n# Notes\nFirst[^a] $x$ followed by a long stretch of words "
                       "that continues from a narrow measure to a wide one with more words "
                       "and $y$ and another call[^a] and a second note[^b].\n\n"
                       "[^a]: First note.\n\n[^b]: Second note.");
    const flow::Region frames[] = {{{5, 5, 100, 105}, {}}, {{120, 12, 230, 125}, {}}};
    auto out = flow::paginate(LogicalView(doc), {360, 150}, frames);
    int notes = 0;
    int calls = 0;
    int math = 0;
    for (auto& page : out.pages) {
        for (auto& line : page) {
            notes += line.anchor.starts_with("fn:");
            for (auto& link : line.links) {
                calls += link.target.starts_with("fn:");
            }
            for (auto& run : line.runs) {
                math += !run.math_source.empty();
            }
        }
    }
    CHECK(notes == 2);
    CHECK(calls == 3);
    CHECK(math == 2);
}

#ifdef TYPISET_TEST_FONT
TEST_CASE("flow: shaped rich text resumes at UTF-8 boundaries") {
    using namespace typiset;
    std::string text;
    for (int i = 0; i < 12; ++i) {
        text += "\u4e00\u4e8c\u4e09\u56db\u4e94\u516d\u4e03\u516b";
    }
    auto doc = compile(text, {.fonts = {.regular = {TYPISET_TEST_FONT}}});
    doc.blocks[0].appearance.color = 0x334455;
    const flow::Region frames[] = {{{0, 0, 40, 39}, {}}, {{55, 5, 80, 39}, {}}};
    auto layout = flow::paginate(LogicalView(doc), {160, 120}, frames, 10);
    std::string joined;
    for (const auto& page : layout.pages) {
        for (const auto& line : page) {
            CHECK(!line.runs.empty());
            CHECK(line.text.size() <= (line.x < 55 ? 12 : 24));
            joined += line.text;
        }
    }
    CHECK(joined == text);
}

#endif

TEST_CASE("flow: a figure is sized for the selected frame on each probe") {
    using namespace typiset;
    Document doc;
    doc.blocks = {{0, "Image", Role::figure}};
    doc.blocks.front().image = {4, 1, "abcdefghijkl"};
    doc.blocks.front().component.width_percent = 100;
    const flow::Region frames[] = {{{0, 0, 80, 110}, {}}, {{100, 0, 200, 110}, {}}};
    flow::MeasuredFlow measured(LogicalView(doc), {320, 120}, frames);
    for (size_t i : {0, 1, 0}) {
        auto part = measured.split(0, i);
        CHECK(part.status == flow::SplitStatus::complete);
        int images = 0;
        for (const auto& line : part.lines) {
            if (!line.image.rgb.empty()) {
                ++images;
                CHECK(line.x == frames[i].bounds.x);
                CHECK(line.draw_width == frames[i].bounds.width);
                CHECK(line.draw_height * 4 == line.draw_width);
            }
        }
        CHECK(images == 1);
        CHECK(measured.split(part.end, i).lines.empty());
    }
}

TEST_CASE("flow: object measurement is local, repeatable and independent of placement") {
    using namespace typiset;
    using namespace typiset::flow;
    Document doc;
    doc.blocks = {{0, "before"},
                  {0, "one two three four five six seven eight nine ten eleven twelve"},
                  {0, "|Item|Value|Unit|", Role::table_head},
                  {0, "|x|y|z|", Role::table_row}};
    LogicalView view(doc);
    LayoutObject paragraph(view, {320, 200}, 1);
    LayoutObject table(view, {320, 200}, 2);
    Constraints narrow{{10, 5, 60, 35}};
    auto probe = paragraph.measure(narrow);
    CHECK(probe.status == SplitStatus::next_region);
    CHECK(probe.next.position().occurrence == 1);
    CHECK(probe.next.position().byte > 0);
    CHECK(table.measure(narrow).status == SplitStatus::no_fit);
    auto first = paragraph.layout(narrow);
    CHECK(first.result.next == probe.next);
    CHECK(first.begin.position().occurrence == 1);
    CHECK(first.bounds.height == probe.height);
    CHECK(first.bounds.height > 0);
    CHECK(first.bounds.height <= narrow.available.height);
    auto shifted = paragraph.layout({{50, 20, 60, 35}});
    CHECK(shifted.result.next == probe.next);
    CHECK(shifted.lines.at(0).x == first.lines.at(0).x + 40);
    CHECK(shifted.lines.at(0).y == first.lines.at(0).y + 15);
    auto miss = paragraph.layout({{0, 0, 70, 1}}, probe.next);
    CHECK(miss.lines.empty());
    CHECK(miss.result.next == probe.next);
    CHECK(miss.bounds.height == 0);
    auto moved = std::move(paragraph);
    CHECK(first.begin == moved.start());
    auto last = moved.layout({{90, 20, 220, 150}}, miss.result.next);
    CHECK(last.result.status == SplitStatus::complete);
    CHECK(last.result.next.position().occurrence == 2);
    CHECK(moved.layout(narrow, last.result.next).lines.empty());
    std::string joined;
    for (const auto* part : {&first, &last}) {
        for (auto& line : part->lines) {
            if (!joined.empty()) {
                joined += ' ';
            }
            joined += line.text;
        }
    }
    CHECK(joined == doc.blocks[1].text);
    bool rejected = false;
    try {
        table.measure(narrow, probe.next);
    } catch (const typiset::Error& error) {
        CHECK(error.code() == typiset::ErrorCode::argument);
        rejected = true;
    }
    CHECK(rejected);
    auto rows = table.layout({{0, 0, 240, 160}});
    CHECK(rows.result.status == SplitStatus::complete);
    CHECK(rows.result.next.position().occurrence == 4);
    CHECK(!rows.lines.empty());
}

TEST_CASE("flow: typed table tokens and legacy slices share one fitting path") {
    using namespace typiset;
    using namespace typiset::flow;
    Document doc;
    doc.blocks = {{0, "|Item|Value|", Role::table_head}};
    for (int i = 0; i < 14; ++i) {
        doc.blocks.push_back({0, "|item" + std::to_string(i) + "|value|", Role::table_row});
    }
    LogicalView view(doc);
    const Region frames[] = {{{0, 0, 120, 90}, {}}, {{130, 0, 180, 120}, {}}};
    LayoutObject table(view, {320, 140}, 0, 12, 120);
    MeasuredFlow legacy(view, {320, 140}, frames);
    BreakToken token;
    size_t cursor = 0;
    for (int i = 0; i < 14; ++i) {
        auto part = table.layout({frames[i % 2].bounds}, token);
        auto slice = legacy.split(cursor, i % 2);
        CHECK(part.result.status == slice.status);
        CHECK(part.lines.size() == slice.lines.size());
        CHECK(part.result.next != token);
        if (part.result.status == SplitStatus::complete) {
            CHECK(part.result.next.position().occurrence == doc.blocks.size());
            return;
        }
        CHECK(part.result.next.subrow() > token.subrow());
        token = part.result.next;
        cursor = slice.end;
    }
    throw std::runtime_error("table did not finish");
}

TEST_CASE("flow: a wide table does not block earlier narrow text or later narrow text") {
    using namespace typiset;
    using namespace typiset::flow;
    Document doc;
    doc.blocks = {{0, "Intro"},
                  {0, "|A|B|C|D|", Role::table_head},
                  {0, "|a|b|c|d|", Role::table_row},
                  {0, "End"}};
    doc.blocks[2].appearance.breaks.after = 3;
    LogicalView view(doc);
    LayoutObject root(view, {300, 160});
    const auto& children = root.tree().children;
    CHECK(children.size() == 3);
    CHECK(children.at(1).first == 1);
    CHECK(children.at(1).limit == 3);
    CHECK(children.at(1).children.size() == 2);
    Constraints narrow{{10, 10, 60, 120}};
    Constraints wide{{85, 10, 200, 120}};
    auto intro = root.layout(narrow);
    CHECK(intro.lines.size() == 1);
    CHECK(intro.lines.at(0).text == "Intro");
    CHECK(intro.result.next.position().occurrence == 1);
    CHECK(root.stats().measurements == 2);
    CHECK(root.stats().rejected == 1);
    auto miss = root.measure(narrow, intro.result.next);
    CHECK(miss.status == SplitStatus::no_fit);
    CHECK(miss.next == intro.result.next);
    CHECK(root.stats().cache_hits == 1);
    auto middle = root.layout(wide, miss.next);
    CHECK(middle.result.status == SplitStatus::next_page);
    CHECK(middle.result.next.position().occurrence == 3);
    CHECK(root.stats().measurements == 3);
    auto last = root.layout(narrow, middle.result.next);
    CHECK(last.result.status == SplitStatus::complete);
    CHECK(last.lines.at(0).text == "End");
    const Region frames[] = {{narrow.available, {}}, {wide.available, {}}};
    auto pages = flow::paginate(view, {300, 160}, frames);
    CHECK(pages.pages.size() == 2);
    CHECK(pages.pages.front().at(0).x == 10);
    CHECK(pages.pages.back().at(0).x == 10);
}

TEST_CASE("flow: frame probes cache only visited objects and preserve tokens after eviction") {
    using namespace typiset;
    using namespace typiset::flow;
    Document doc;
    for (int i = 0; i < 1000; ++i) {
        doc.blocks.push_back({0,
                              "A paragraph with several words that needs multiple lines. More "
                              "words to keep the widest frame busy."});
    }
    LayoutObject root(LogicalView(doc), {400, 160});
    CHECK(root.stats().measurements == 0);
    const Constraints narrow{{0, 0, 84, 36}};
    CHECK(root.measure({{0, 0, 84, 20}}).status == SplitStatus::no_fit);
    auto start = root.measure(narrow);
    CHECK(start.status == SplitStatus::next_region);
    CHECK(root.stats().measurements == 1);
    auto same = root.layout({{60, 20, 84, 36}});
    CHECK(same.result.next == start.next);
    CHECK(root.stats().cache_hits == 2);
    auto second = root.layout(narrow, start.next);
    CHECK(root.stats().measurements == 1);
    for (int width : {100, 120, 140, 160, 180}) {
        root.measure({{0, 0, width, 20}});
    }
    CHECK(root.stats().measurements == 6);
    auto retry = root.layout(narrow, start.next);
    CHECK(root.stats().measurements == 7);
    CHECK(retry.result.next == second.result.next);
    CHECK(retry.lines.at(0).text == second.lines.at(0).text);
}

TEST_CASE("flow: object caching assigns notes once across paragraph boundaries") {
    using namespace typiset;
    auto doc = compile("@article\n# Test\nFirst[^a].\n\nAgain[^a].\n\n[^a]: One note.");
    const flow::Region frames[] = {{{10, 0, 105, 95}, {}}, {{125, 0, 195, 140}, {}}};
    auto out = flow::paginate(LogicalView(doc), {330, 160}, frames);
    int notes = 0;
    int calls = 0;
    for (const auto& page : out.pages) {
        for (const auto& line : page) {
            notes += line.anchor.starts_with("fn:");
            for (const auto& link : line.links) {
                calls += link.target.starts_with("fn:");
            }
        }
    }
    CHECK(notes == 1);
    CHECK(calls == 2);
}

TEST_CASE("flow: one provider schedules both plain and rich stories on changing pages") {
    using namespace typiset;
    for (bool rich : {false, true}) {
        Document doc;
        std::string text;
        for (int i = 0; i < 80; ++i) {
            text += "word" + std::to_string(i) + " ";
        }
        text.pop_back();
        doc.blocks = {{0, text}};
        if (rich) {
            doc.blocks[0].appearance.color = 0x123456;
        }
        std::vector<flow::Position> starts;
        flow::RegionProvider provider{96, [&](size_t page, flow::Position at) {
                                          CHECK(page == starts.size());
                                          if (!starts.empty()) {
                                              CHECK(at.byte > starts.back().byte);
                                          }
                                          starts.push_back(at);
                                          if (page == 0) {
                                              return std::vector<flow::Region>{
                                                  {{10, 10, 80, 52}, {}}};
                                          }
                                          return flow::columns({{20, 0, 300, 96}, {}}, 2, 16);
                                      }};
        auto layout = flow::paginate(LogicalView(doc), {340, 140}, provider);
        CHECK(layout.pages.size() == starts.size());
        CHECK(starts.size() > 1);
        std::string joined;
        for (size_t p = 0; p < layout.pages.size(); ++p) {
            CHECK(layout.pages[p].at(0).x == (p ? 20 : 10));
            for (const auto& line : layout.pages[p]) {
                if (!joined.empty()) {
                    joined += ' ';
                }
                joined += line.text;
            }
        }
        CHECK(joined == text);
    }
}

TEST_CASE("flow: dynamic providers stop after a full page without progress") {
    using namespace typiset;
    int calls = 0;
    flow::RegionProvider provider{100, [&](size_t, flow::Position) {
                                      ++calls;
                                      return std::vector<flow::Region>{{{0, 0, 100, 1}, {}}};
                                  }};
    bool failed = false;
    try {
        flow::paginate(LogicalView(compile("Text")), {200, 160}, provider);
    } catch (const std::runtime_error&) {
        failed = true;
    }
    CHECK(failed);
    CHECK(calls == 1);
}

TEST_CASE("flow: nested containers resume inside a paragraph and return to outer siblings") {
    using namespace typiset;
    using namespace typiset::flow;
    Document doc;
    std::string text;
    for (int i = 0; i < 40; ++i) {
        text += "word" + std::to_string(i) + " ";
    }
    text.pop_back();
    doc.blocks = {{0, "Before"}, {0, "Outer"}, {0, text}, {0, "After"}, {0, "End"}};
    const Container boxes[] = {{1, 4, 12, 8, {{2, 3, 18, 16}}}};
    LayoutObject root(LogicalView(doc), {320, 200}, {}, 12, 100, boxes);
    CHECK(root.tree().children.size() == 3);
    auto& outer = root.tree().children.at(1);
    CHECK(outer.kind == NodeKind::container);
    CHECK(outer.children.at(1).kind == NodeKind::container);
    auto first = root.layout({{10, 0, 150, 100}});
    CHECK(first.lines.at(0).x == 10);
    CHECK(first.lines.at(1).x == 22);
    CHECK(first.lines.at(2).x == 40);
    auto cursor = first.result.next;
    CHECK(cursor.position().occurrence == 2);
    CHECK(cursor.position().byte > 0);
    CHECK(cursor.path().size() == 3);
    CHECK(cursor.path()[0] == 1);
    CHECK(cursor.path()[1] == 1);
    CHECK(cursor.path()[2] == 0);
    auto miss = root.layout({{0, 0, 80, 100}}, cursor);
    CHECK(miss.result.status == SplitStatus::no_fit);
    CHECK(miss.result.next == cursor);
    std::string joined;
    auto add = [&](const auto& part) {
        for (auto& line : part.lines) {
            if (line.text == "After") {
                CHECK(line.x == 17);
            }
            if (line.text == "End") {
                CHECK(line.x == 5);
            }
            if (!joined.empty()) {
                joined += ' ';
            }
            joined += line.text;
        }
    };
    add(first);
    for (int i = 0; i < 20 && cursor.position().occurrence < 5; ++i) {
        auto next = root.layout({{5, 0, 240, 100}}, cursor);
        CHECK(next.result.next != cursor);
        add(next);
        cursor = next.result.next;
    }
    CHECK(cursor.path().empty());
    CHECK(joined == "Before Outer " + text + " After End");
}

TEST_CASE("flow: container ranges reject overlap and split tables") {
    using namespace typiset;
    Document doc;
    doc.blocks = {
        {0, "Before"}, {0, "|X|Y|", Role::table_head}, {0, "|A|B|", Role::table_row}, {0, "End"}};
    LogicalView view(doc);
    auto bad = [&](std::vector<flow::Container> ranges) {
        try {
            flow::LayoutObject root(view, {320, 160}, {}, 12, 120, ranges);
        } catch (const typiset::Error& error) {
            CHECK(error.code() == typiset::ErrorCode::argument);
            return true;
        }
        return false;
    };
    CHECK(bad({{0, 2}}));
    CHECK(bad({{0, 3}, {1, 4}}));
    CHECK(bad({{0, 3, 0, 0, {{1, 4}}}}));
    CHECK(bad({{0, 4, 200, 0, {{1, 3, 100, 20}}}}));
}

TEST_CASE("flow: rich paragraphs wrap around an ellipse and preserve links across bands") {
    using namespace typiset;
    using namespace typiset::flow;
    Document doc;
    std::string text;
    for (int i = 0; i < 70; ++i) {
        text += "word" + std::to_string(i) + " ";
    }
    text.pop_back();
    doc.blocks = {{0, text}};
    doc.blocks[0].links = {{0, int(text.size()), "intro"}};
    doc.blocks[0].component.anchor = "intro";
    const LogicalView view(doc);
    Region frame{{10, 10, 260, 260}, {}};
    frame.exclude_ellipse({10, 46, 126, 130});
    LayoutObject object(view, {280, 280}, {}, 12, 260);
    Constraints area{frame.bounds, true, frame.exclusions};
    auto probe = object.measure(area);
    auto part = object.layout(area);
    CHECK(probe.next == part.result.next);
    CHECK(probe.height == part.result.height);
    CHECK(part.bands.size() >= 3);
    size_t at = 0;
    bool shifted = false;
    for (auto& band : part.bands) {
        auto r = band.bounds;
        CHECK(at == band.first_line);
        shifted |= r.x > 10;
        for (auto obstacle : frame.exclusions) {
            if (obstacle.y >= r.y + r.height || obstacle.y + obstacle.height <= r.y) {
                continue;
            }
            CHECK(r.x >= obstacle.x + obstacle.width);
        }
        for (; at < band.limit; ++at) {
            CHECK(part.lines.at(at).x >= r.x);
            CHECK(!part.lines.at(at).links.empty());
        }
    }
    CHECK(shifted);
    CHECK(at == part.lines.size());
    auto pages = flow::paginate(view, {280, 280}, std::span(&frame, 1));
    MeasuredFlow legacy(view, {280, 280}, std::span(&frame, 1));
    CHECK(pdf(pages) == pdf(legacy.paginate()));
    std::string joined;
    for (auto& page : pages.pages) {
        for (auto& line : page) {
            if (!joined.empty()) {
                joined += ' ';
            }
            joined += line.text;
        }
    }
    CHECK(joined == text);
}

TEST_CASE("flow: rich bands retry tables below obstructions and honor explicit frame breaks") {
    using namespace typiset;
    using namespace typiset::flow;
    Document doc;
    doc.blocks = {{0, "Intro"},
                  {0, "|A|B|C|D|", Role::table_head},
                  {0, "|a|b|c|d|", Role::table_row},
                  {0, "End"}};
    const Rect cuts[] = {{0, 0, 240, 10}, {0, 10, 180, 60}};
    Constraints area{{0, 0, 240, 220}, true, cuts};
    LayoutObject root(LogicalView(doc), {260, 240});
    auto part = root.layout(area);
    CHECK(part.result.status == SplitStatus::complete);
    CHECK(part.bands.size() == 2);
    CHECK(part.lines.at(0).x == 180);
    CHECK(part.bands.at(0).bounds.y == 10);
    CHECK(part.bands.at(1).bounds.y == 70);
    CHECK(part.lines.back().text == "End");
    doc.blocks[1].appearance.breaks.before = 1;
    LayoutObject forced(LogicalView(doc), {260, 240});
    auto first = forced.layout(area);
    CHECK(first.result.status == SplitStatus::next_region);
    CHECK(first.result.forced);
    CHECK(first.lines.size() == 1);
    CHECK(first.result.next.position().occurrence == 1);
    const Rect blocked[] = {{0, 0, 240, 220}};
    auto retry = forced.layout({area.available, true, blocked}, first.result.next);
    CHECK(retry.result.status == SplitStatus::no_fit);
    CHECK(retry.result.next == first.result.next);
    CHECK(retry.bands.empty());
}

TEST_CASE("flow: nested table resumes inside a contour and repeats an inset header") {
    using namespace typiset;
    using namespace typiset::flow;
    Document doc;
    doc.blocks = {{0, "|Item|Value|", Role::table_head}};
    for (int i = 0; i < 12; ++i) {
        doc.blocks.push_back({0, "|row" + std::to_string(i) + "|data|", Role::table_row});
    }
    const Container ranges[] = {{0, 13, 10, 10, {{0, 13, 15, 15}}}};
    LayoutObject root(LogicalView(doc), {320, 180}, {}, 12, 140, ranges);
    const Rect cuts[] = {{0, 0, 80, 70}};
    auto first = root.layout({{0, 0, 300, 140}, true, cuts});
    CHECK(first.bands.size() == 2);
    CHECK(first.result.next.subrow() > 1);
    CHECK(first.result.next.path().size() == 3);
    int headers = 0;
    for (const auto& band : first.bands) {
        for (auto i = band.first_line; i < band.limit; ++i) {
            auto& line = first.lines[i];
            CHECK(line.x >= band.bounds.x + 25);
            headers += line.text == "Item";
        }
    }
    CHECK(headers == 2);
    auto next = root.layout({{0, 0, 220, 140}}, first.result.next);
    CHECK(next.result.next != first.result.next);
    CHECK(!next.lines.empty());
}

TEST_CASE("flow: tall figures reserve the union of exclusions over several bands") {
    using namespace typiset;
    using namespace typiset::flow;
    Document doc;
    doc.blocks = {{0, "Figure", Role::figure}};
    doc.blocks.front().image = {2, 1, "abcdef"};
    LayoutObject object(LogicalView(doc), {300, 240});
    const Rect obstacles[] = {
        {0, 0, 40, 54}, {250, 54, 50, 54}, {0, 108, 70, 54}, {0, 162, 300, 78}};
    auto part = object.layout({{0, 0, 300, 240}, true, obstacles});
    CHECK(part.result.status == SplitStatus::complete);
    CHECK(part.bands.size() == 1);
    const auto& image = part.lines.at(0);
    CHECK(image.x == 70);
    CHECK(image.draw_width == 180);
    CHECK(image.draw_height == 90);
    CHECK(part.result.height <= 162);
}

TEST_CASE("flow: nested notes and their divider follow the inset inside a clipped region") {
    using namespace typiset;
    using namespace typiset::flow;
    auto doc = compile("@article\n# Notes\nExample $x$[^a].\n\n[^a]: A note.");
    const Container range[] = {{1, 2, 10, 5, {{1, 2, 20, 5}}}};
    LayoutObject root(LogicalView(doc), {300, 220}, 1, 12, 200, range);
    Region region{{0, 0, 300, 200}, {}};
    const Point polygon[] = {{60, 0}, {300, 0}, {300, 200}, {60, 200}};
    region.clip_polygon(polygon);
    auto part = root.layout({region.bounds, true, region.exclusions});
    CHECK(part.result.status == SplitStatus::complete);
    int notes = 0;
    int dividers = 0;
    int math = 0;
    for (const auto& line : part.lines) {
        CHECK(line.x >= 90);
        notes += line.anchor.starts_with("fn:");
        dividers += line.size == 1;
        for (auto& run : line.runs) {
            math += !run.math_source.empty();
        }
    }
    CHECK(notes == 1);
    CHECK(dividers == 1);
    CHECK(math == 1);
}

TEST_CASE("flow: rich stories resolve forward anchors at the end of a source block") {
    using namespace typiset;
    using namespace typiset::flow;
    Document main;
    Document margin;
    main.blocks = {{0, "Intro"},
                   {0, "|A|B|", Role::table_head},
                   {0, "|x|y|", Role::table_row},
                   {0, "Continued text that occupies several lines in the main story."}};
    margin.blocks = {{0, "Aside"}};
    Story stories[] = {{LogicalView(margin),
                        {{{200, 5, 90, 140}, {}}},
                        12,
                        Anchor{1, 2, AnchorEdge::last_bottom, 5}},
                       {LogicalView(main), {{{5, 5, 165, 140}, {}}}}};
    auto out = compose({300, 160}, stories);
    int end = 0;
    int start = 0;
    for (size_t p = 0; p < out.fragments.size(); ++p) {
        CHECK(out.fragments[p].size() == out.layout.pages[p].size());
        for (auto& f : out.fragments[p]) {
            if (f.story == 1 && f.occurrence == 2) {
                end = f.bottom;
            }
            if (f.story == 0) {
                start = f.top;
            }
        }
    }
    CHECK(end > 0);
    CHECK(start == end + 5);
    stories[1].start = Anchor{0, 0};
    bool failed = false;
    try {
        compose({300, 160}, stories);
    } catch (const typiset::Error& error) {
        CHECK(error.code() == typiset::ErrorCode::argument);
        failed = true;
    }
    CHECK(failed);
}

TEST_CASE("flow: two articles retain separate math, note destinations and source maps") {
    using namespace typiset;
    auto doc = compile("@article\n# Title\nSee $x$[^a].\n\n[^a]: Note.");
    flow::Story stories[] = {{LogicalView(doc), {{{5, 5, 170, 160}, {}}}},
                             {LogicalView(doc), {{{190, 5, 170, 160}, {}}}}};
    auto out = flow::compose({370, 180}, stories);
    std::vector<std::string> anchors;
    int math = 0;
    int calls = 0;
    for (size_t p = 0; p < out.layout.pages.size(); ++p) {
        CHECK(out.fragments[p].size() == out.layout.pages[p].size());
        for (size_t i = 0; i < out.layout.pages[p].size(); ++i) {
            auto& line = out.layout.pages[p][i];
            auto& origin = out.fragments[p][i];
            if (line.anchor.starts_with("fn:")) {
                anchors.push_back(line.anchor);
                CHECK(origin.auxiliary);
            }
            for (auto& run : line.runs) {
                math += !run.math_source.empty();
            }
            for (auto& link : line.links) {
                calls += link.target.starts_with("fn:");
            }
        }
    }
    CHECK(anchors.size() == 2);
    CHECK(anchors.at(0) != anchors.at(1));
    CHECK(calls == 2);
    CHECK(math == 2);
    CHECK(pdf(out.layout).find("/Subtype /Link") != std::string::npos);
}

TEST_CASE("flow: sync barriers align unequal stories and carry both starts across a page") {
    using namespace typiset;
    using namespace typiset::flow;
    Document a;
    Document b;
    a.blocks = {{0, "a"}, {0, "b"}, {0, "c"}};
    b.blocks = {{0, "one two three four five six seven eight nine ten"}, {0, "two"}, {0, "three"}};
    b.blocks[1].appearance.color = 0x112233;
    Story stories[] = {{LogicalView(a), {{{5, 5, 90, 56}, {}}}},
                       {LogicalView(b), {{{110, 12, 100, 96}, {}}}}};
    const SyncPoint points[] = {{{{0, 1}, {1, 1}}}, {{{0, 2}, {1, 2}}}};
    auto out = compose({220, 140}, stories, points);
    size_t matched = 0;
    for (size_t p = 0; p < out.fragments.size(); ++p) {
        for (const auto& left : out.fragments[p]) {
            if (left.story || left.occurrence == 0) {
                continue;
            }
            CHECK(p >= 1);
            for (const auto& right : out.fragments[p]) {
                if (right.story && right.occurrence == left.occurrence && right.top == left.top) {
                    ++matched;
                }
            }
        }
    }
    CHECK(matched == 2);
    stories[0].regions[0].bounds = {0, 0, 90, 20};
    stories[1].regions[0].bounds = {110, 40, 100, 96};
    bool failed = false;
    try {
        compose({220, 140}, stories, points);
    } catch (const std::runtime_error&) {
        failed = true;
    }
    CHECK(failed);
}

TEST_CASE("flow: revise reuses clean frames and invalidates overflow dependencies") {
    using namespace typiset;
    using namespace typiset::flow;
    Document doc;
    for (int i = 0; i < 30; ++i) {
        doc.blocks.push_back({0, "Line " + std::to_string(i)});
        doc.blocks.back().appearance.breaks.before = i ? 2 : 0;
    }
    const Target target{260, 180};
    const RegionProvider pages{120, [](size_t, Position) {
                                   return std::vector<Region>{{{10, 10, 230, 120}, {}}};
                               }};
    LayoutObject root(LogicalView(doc), target, {}, 12, 120);
    auto stale = root.start();
    CHECK(root.reflow(pages).pages.size() == 30);
    CHECK(root.stats().computed_frames == 30);
    doc.blocks[10].text = "Changed";
    root.revise(LogicalView(doc));
    CHECK(root.stats().transferred_groups == 29);
    auto updated = root.reflow(pages);
    CHECK(updated.pages.at(10).at(0).text == "Changed");
    CHECK(root.stats().measurements == 1);
    CHECK(root.stats().computed_frames == 2);
    CHECK(root.stats().reused_frames == 28);
    CHECK(pdf(updated) == pdf(flow::paginate(LogicalView(doc), target, pages)));
    bool invalid = false;
    try {
        root.measure({{0, 0, 200, 100}}, stale);
    } catch (const typiset::Error& error) {
        CHECK(error.code() == typiset::ErrorCode::argument);
        invalid = true;
    }
    CHECK(invalid);
    doc.blocks[10].appearance.breaks.before = 0;
    root.revise(LogicalView(doc));
    auto combined = root.reflow(pages);
    CHECK(combined.pages.size() == 29);
    CHECK(combined.pages.at(9).size() == 2);
    CHECK(pdf(combined) == pdf(flow::paginate(LogicalView(doc), target, pages)));
    doc.blocks.insert(doc.blocks.begin() + 4, Block{0, "Inserted"});
    root.revise(LogicalView(doc));
    CHECK(pdf(root.reflow(pages)) == pdf(flow::paginate(LogicalView(doc), target, pages)));
    doc.blocks.resize(3);
    root.revise(LogicalView(doc));
    CHECK(pdf(root.reflow(pages)) == pdf(flow::paginate(LogicalView(doc), target, pages)));
}

TEST_CASE("flow: reflow follows changed note definitions and region geometry") {
    using namespace typiset;
    using namespace typiset::flow;
    const Target target{300, 200};
    int offset = 10;
    RegionProvider frames{150, [&](size_t, Position) {
                              return std::vector<Region>{{{offset, 10, 240, 150}, {}}};
                          }};
    auto doc = compile("@article\n# Test\nFirst[^a].\n\nSecond.\n\n[^a]: Before.");
    LayoutObject root(LogicalView(doc), target, {}, 12, 150);
    auto before = root.reflow(frames);
    auto old = pdf(before);
    auto revised = compile("@article\n# Test\nFirst[^a].\n\nSecond.\n\n[^a]: Changed note.");
    root.revise(LogicalView(revised));
    auto changed = pdf(root.reflow(frames));
    CHECK(changed != old);
    CHECK(changed == pdf(flow::paginate(LogicalView(revised), target, frames)));
    CHECK(root.stats().transferred_groups > 0);
    CHECK(root.stats().measurements == 1);
    CHECK(pdf(root.reflow(frames)) == changed);
    CHECK(root.stats().computed_frames == 0);
    offset = 30;
    CHECK(pdf(root.reflow(frames)) == pdf(flow::paginate(LogicalView(revised), target, frames)));
    CHECK(root.stats().computed_frames > 0);
}

TEST_CASE("flow: incremental variable-width pagination agrees with a cold layout") {
    using namespace typiset;
    using namespace typiset::flow;
    Document doc;
    for (int i = 0; i < 35; ++i) {
        doc.blocks.push_back({0,
                              "Paragraph number " + std::to_string(i) +
                                  " with enough text to wrap into multiple lines."});
    }
    const Target target{340, 200};
    const RegionProvider pages{155, [](size_t, Position) {
                                   return std::vector<Region>{
                                       {{10, 5, 120, 135}, {}},
                                       {{150, 10, 170, 155}, {{150, 10, 30, 50}}}};
                               }};
    LayoutObject root(LogicalView(doc), target, {}, 12, 155);
    root.reflow(pages);
    for (size_t i : {20, 2, 33, 0, 10}) {
        doc.blocks[i].text += " A longer sentence added in a revision.";
        doc.blocks[i].appearance.color = 0x114477;
        root.revise(LogicalView(doc));
        auto result = root.reflow(pages);
        CHECK(root.stats().transferred_groups > 0);
        CHECK(pdf(result) ==
              pdf(LayoutObject(LogicalView(doc), target, {}, 12, 155).paginate(pages)));
    }
}

TEST_CASE("flow: invalid story constraints fail before layout") {
    using namespace typiset;
    using namespace typiset::flow;
    Document doc;
    doc.blocks = {{0, "a"}, {0, "b"}};
    Story stories[] = {{LogicalView(doc), {{{5, 5, 90, 90}, {}}}},
                       {LogicalView(doc), {{{110, 5, 90, 90}, {}}}}};
    auto rejects = [&](std::span<const SyncPoint> points) {
        try {
            compose({220, 140}, stories, points);
        } catch (const typiset::Error& error) {
            CHECK(error.code() == typiset::ErrorCode::argument);
            return true;
        }
        return false;
    };
    const SyncPoint crossed[] = {{{{0, 0}, {1, 1}}}, {{{0, 1}, {1, 0}}}};
    const SyncPoint repeated[] = {{{{0, 0}, {0, 1}}}};
    CHECK(rejects(crossed));
    CHECK(rejects(repeated));
    stories[0].start = Anchor{1, 0, AnchorEdge::first_top, -1};
    CHECK(rejects({}));
}

TEST_CASE("pagination: distribute spare height within paragraph gap bounds") {
    using namespace typiset;
    auto doc = compile("One\n\nTwo\n\nThree\n\nFour\n\nFive");
    for (int height : {125, 132}) {
        Target target{240, height};
        doc.profiles = {{target, 20, 1, 10}};
        for (auto& block : doc.blocks) {
            block.appearance.paragraph.line_height = 20;
            block.appearance.paragraph.margin_top = 5;
        }
        const auto result = layout(doc, target);
        REQUIRE(result.pages.size() == 2);
        const auto& page = result.pages.front();
        REQUIRE(page.size() == 4); // Three body lines and the folio.
        CHECK(page[1].y - page[0].y == 30);
        CHECK(page[2].y - page[1].y == 30);
        const auto& last = result.pages.back();
        CHECK(last.at(1).y - last.at(0).y == 25);
    }
}

TEST_CASE("pagination: plain text distributes fractional shares without losing points") {
    using namespace typiset;
    auto doc = compile("One\n\nTwo\n\nThree\n\nFour\n\nFive");
    doc.profiles = {{{240, 120}, 20, 1, 10}};
    const auto result = layout(doc, {240, 120});
    const auto& page = result.pages.front();
    REQUIRE(page.size() == 4);
    CHECK(page.back().y - page.front().y == 67);
}

TEST_CASE("pagination: CSS paragraph gap bounds respond to media after serialization") {
    using namespace typiset;
    Stylesheet sheet;
    for (int width : {240, 241, 242}) {
        sheet.pages.push_back({{width, 125}, 20, 1, 10});
    }
    sheet.css = R"(p {line-height:20pt; margin-top:5pt; min-margin-top:5pt; max-margin-top:7pt;}
                   @media(max-width:240pt) {p {min-margin-top:0;}}
                   @media(min-width:242pt) {p {min-margin-top:8pt; max-margin-top:8pt;}})";
    auto doc = decode(encode(compile("One\n\nTwo\n\nThree\n\nFour\n\nFive", {.styles = sheet})));
    const auto compact = layout(doc, {240, 125});
    const auto normal = layout(doc, {241, 125});
    const auto fixed = layout(doc, {242, 125});
    CHECK(compact.pages.front().at(3).text == "Four");
    CHECK(normal.pages.back().front().text == "Four");
    for (const auto* result : {&compact, &normal, &fixed}) {
        const auto& page = result->pages.front();
        int gap = result == &compact ? 0 : result == &normal ? 7 : 8;
        CHECK(page.at(1).y - page.at(0).y == 20 + gap);
        CHECK(page.at(2).y - page.at(1).y == 20 + gap);
    }
}

TEST_CASE("pagination: bottom and top margin bounds collapse independently") {
    using namespace typiset;
    Stylesheet sheet;
    for (int width : {240, 241}) {
        sheet.pages.push_back({{width, 125}, 20, 1, 10});
    }
    sheet.css = R"(p {line-height:20pt; margin-top:5pt; margin-bottom:4pt;
                       min-margin-top:2pt; max-margin-top:6pt;
                       min-margin-bottom:3pt; max-margin-bottom:9pt;}
                   @media(max-width:240pt) {p {min-margin-bottom:7pt; max-margin-bottom:7pt;}})";
    auto doc = decode(encode(compile("One\n\nTwo\n\nThree\n\nFour\n\nFive", {.styles = sheet})));
    for (int width : {240, 241}) {
        auto result = layout(doc, {width, 125});
        const auto& first = result.pages.front();
        const auto& last = result.pages.back();
        CHECK(first.at(1).y - first.at(0).y == (width == 240 ? 27 : 29));
        CHECK(last.at(1).y - last.at(0).y == (width == 240 ? 27 : 25));
    }
}
